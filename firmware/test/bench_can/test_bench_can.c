#define _POSIX_C_SOURCE 200809L
#include <unistd.h>
#include <stdio.h>
/** Actual bench commands; deterministic HAL/RTOS boundary, not physical CAN. */
#include <setjmp.h>
#include <string.h>
#include "unity.h"
#include "freertos/task.h"
#include "bench.h"
#include "hal_comm.h"
#include "hal_platform_services.h"
#include "error_codes.h"
static unsigned created,tasks,admitted,results,queued_frames,received;
static uint8_t create_fail,task_fail,queue_full,tx_stuck,verify_sequence;
static uint64_t latency,admit_time;
static uint64_t now,deadline;static uint32_t current_token;
static ErrorCode completion,receiver_result,admission_error;static TaskFunction_t reader;
static CanState controller_state;static jmp_buf escaped;static int queue_token;
void setUp(void)
{admitted=results=0;create_fail=task_fail=queue_full=tx_stuck=0;now=0;completion=receiver_result=admission_error=ERR_OK;latency=0;verify_sequence=0;controller_state=CAN_ACTIVE;}
void tearDown(void){}
ErrorCode hal_queue_create(uint16_t count,uint16_t size,HalQueue **q)
{TEST_ASSERT_EQUAL(64,count);TEST_ASSERT_EQUAL(sizeof(CanFrame),size);if(create_fail)return SYS_OUT_OF_MEMORY;++created;*q=(HalQueue *)&queue_token;return ERR_OK;}
BaseType_t xTaskCreatePinnedToCore(TaskFunction_t fn,const char *name,uint32_t stack,void *arg,UBaseType_t priority,TaskHandle_t *out,BaseType_t core)
{TEST_ASSERT_EQUAL_STRING("can_count",name);TEST_ASSERT_EQUAL(3072,stack);TEST_ASSERT_EQUAL(2,priority);TEST_ASSERT_EQUAL(0,core);(void)arg;(void)out;++tasks;if(task_fail)return 0;reader=fn;return pdPASS;}
void vTaskDelay(TickType_t ticks){now+=(uint64_t)ticks*1000;}
void vTaskDelete(TaskHandle_t h){(void)h;longjmp(escaped,1);}
ErrorCode hal_can_set_receiver(HalQueue *q)
{if(q)TEST_ASSERT_EQUAL_PTR(&queue_token,q);return receiver_result;}
ErrorCode hal_queue_receive(HalQueue *q,void *out,uint32_t wait)
{TEST_ASSERT_EQUAL_PTR(&queue_token,q);TEST_ASSERT_EQUAL(100000,wait);if(queued_frames){--queued_frames;++received;memset(out,0,sizeof(CanFrame));return ERR_OK;}longjmp(escaped,1);}
uint64_t hal_time_us(void){return now;}
ErrorCode hal_can_send_until(uint32_t id,const uint8_t *data,uint8_t len,uint64_t end,uint32_t token)
{TEST_ASSERT_EQUAL(0x123,id);TEST_ASSERT_EQUAL(4,len);TEST_ASSERT_NOT_NULL(data);TEST_ASSERT_NOT_EQUAL(0,token);if(queue_full)return HAL_QUEUE_FULL;if(admission_error)return admission_error;TEST_ASSERT_EQUAL(0,current_token);
 if(verify_sequence){uint32_t value=(uint32_t)data[0]|(uint32_t)data[1]<<8|(uint32_t)data[2]<<16|(uint32_t)data[3]<<24;TEST_ASSERT_EQUAL(admitted,value);}
 current_token=token;admit_time=now;deadline=end;++admitted;return ERR_OK;}
ErrorCode hal_can_tx_result(uint32_t token,uint64_t *at,ErrorCode *result)
{TEST_ASSERT_EQUAL(current_token,token);++results;if(tx_stuck)return HAL_BUSY;
 if(now>=deadline){*at=0;*result=IO_TIMEOUT;current_token=0;return ERR_OK;}
 if(now-admit_time<latency)return HAL_BUSY;
 *at=completion==ERR_OK?now+1:0;*result=completion;current_token=0;return ERR_OK;}
ErrorCode hal_can_state(CanState *state){*state=controller_state;return ERR_OK;}
static void run_reader(void){TEST_ASSERT_NOT_NULL(reader);if(!setjmp(escaped))reader(NULL);}
static ErrorCode send(char *n){char *args[]={"can_send",n};return bench_can_send(2,args);}
static void assert_count(const char *expected)
{FILE *capture=tmpfile();TEST_ASSERT_NOT_NULL(capture);int saved=dup(STDOUT_FILENO);TEST_ASSERT_GREATER_OR_EQUAL(0,saved);fflush(stdout);int redirected=dup2(fileno(capture),STDOUT_FILENO);ErrorCode err=bench_can_count(0,NULL);fflush(stdout);int restored=dup2(saved,STDOUT_FILENO);close(saved);rewind(capture);char text[64]={0};size_t read=fread(text,1,sizeof text-1,capture);fclose(capture);TEST_ASSERT_GREATER_OR_EQUAL(0,redirected);TEST_ASSERT_GREATER_OR_EQUAL(0,restored);TEST_ASSERT_EQUAL(ERR_OK,err);TEST_ASSERT_GREATER_THAN(0,read);TEST_ASSERT_EQUAL_STRING(expected,text);}
static void test_invalid_counts_do_not_initialize(void)
{TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,send("0"));TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,send("-1"));TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,send("1000bad"));TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,send("4294967296"));TEST_ASSERT_EQUAL(0,created);}
static void test_queue_and_task_failures_retry_and_start_asynchronously(void)
{create_fail=1;TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY,bench_can_init());create_fail=0;task_fail=1;TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY,bench_can_init());TEST_ASSERT_EQUAL(1,created);task_fail=0;TEST_ASSERT_EQUAL(HAL_BUSY,bench_can_init());TEST_ASSERT_EQUAL(HAL_BUSY,bench_can_init());TEST_ASSERT_EQUAL(2,tasks);queued_frames=1000;run_reader();TEST_ASSERT_EQUAL(1000,received);TEST_ASSERT_EQUAL(ERR_OK,bench_can_init());assert_count("1000 frames\n");TEST_ASSERT_EQUAL(1,created);}
static void test_all_thousand_frames_wait_for_completion(void)
{verify_sequence=1;TEST_ASSERT_EQUAL(ERR_OK,send("1000"));TEST_ASSERT_EQUAL(1000,admitted);TEST_ASSERT_EQUAL(1000,results);TEST_ASSERT_EQUAL(0,current_token);TEST_ASSERT_LESS_OR_EQUAL(200000,deadline-now);}
static void test_full_queue_returns_at_deadline_without_admission(void)
{queue_full=1;TEST_ASSERT_EQUAL(IO_TIMEOUT,send("1"));TEST_ASSERT_EQUAL(200000,now);TEST_ASSERT_EQUAL(0,admitted);TEST_ASSERT_EQUAL(0,current_token);}
static void test_timed_out_inflight_token_is_not_reused(void)
{tx_stuck=1;TEST_ASSERT_EQUAL(IO_TIMEOUT,send("1"));TEST_ASSERT_EQUAL(1,admitted);TEST_ASSERT_EQUAL(200000,now);TEST_ASSERT_EQUAL(HAL_BUSY,send("1"));TEST_ASSERT_EQUAL(1,admitted);tx_stuck=0;TEST_ASSERT_EQUAL(ERR_OK,send("1"));TEST_ASSERT_EQUAL(2,admitted);TEST_ASSERT_EQUAL(0,current_token);}
static void test_bus_failure_propagates_and_state_remains_available(void)
{admission_error=HAL_IO;TEST_ASSERT_EQUAL(HAL_IO,send("1"));TEST_ASSERT_EQUAL(0,admitted);admission_error=ERR_OK;completion=HAL_IO;TEST_ASSERT_EQUAL(HAL_IO,send("1"));TEST_ASSERT_EQUAL(0,current_token);controller_state=CAN_BUS_OFF;TEST_ASSERT_EQUAL(ERR_OK,bench_can_state(0,NULL));controller_state=(CanState)99;TEST_ASSERT_EQUAL(HAL_IO,bench_can_state(0,NULL));}
static void test_whole_command_budget_bounds_many_slow_completions(void)
{latency=70000;TEST_ASSERT_EQUAL(IO_TIMEOUT,send("1000"));TEST_ASSERT_EQUAL(5000000,now);TEST_ASSERT_EQUAL(72,admitted);TEST_ASSERT_EQUAL(0,current_token);}
static void test_worker_failure_is_sticky_and_does_not_block_console(void)
{receiver_result=HAL_IO;TEST_ASSERT_EQUAL(HAL_BUSY,bench_can_init());run_reader();TEST_ASSERT_EQUAL(HAL_IO,bench_can_init());TEST_ASSERT_EQUAL(HAL_IO,bench_can_count(0,NULL));TEST_ASSERT_EQUAL(HAL_IO,bench_can_state(0,NULL));TEST_ASSERT_EQUAL(1,tasks);TEST_ASSERT_EQUAL(1,created);}
int main(int argc,char **argv)
{UNITY_BEGIN();if(argc==2&&!strcmp(argv[1],"--receiver-error")){RUN_TEST(test_worker_failure_is_sticky_and_does_not_block_console);}else{RUN_TEST(test_invalid_counts_do_not_initialize);RUN_TEST(test_queue_and_task_failures_retry_and_start_asynchronously);RUN_TEST(test_all_thousand_frames_wait_for_completion);RUN_TEST(test_full_queue_returns_at_deadline_without_admission);RUN_TEST(test_timed_out_inflight_token_is_not_reused);RUN_TEST(test_bus_failure_propagates_and_state_remains_available);RUN_TEST(test_whole_command_budget_bounds_many_slow_completions);}return UNITY_END();}
