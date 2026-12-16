/** Actual target worker and shared ownership engine, modeled RTOS/SDK only. */
#include <setjmp.h>
#include "unity.h"
#include "../../platform/esp32s3/hal_boot_finalize_esp32s3.c"
static TaskFunction_t task;
static int handle;
static jmp_buf scheduler;
static unsigned created,wakes,kv_calls,boot_calls,order,preempt;
static ErrorCode kv_error,boot_error,reentry;
static uint8_t fail_create,record[48],persisted[48];
static uint32_t token;
void setUp(void)
{
 atomic_store(&finalize_state,FINAL_IDLE);atomic_store(&finalize_token,0);finalize_sequence=0;
 memset(&finalize_job,0,sizeof finalize_job);finalize_worker=NULL;task=NULL;
 created=wakes=kv_calls=boot_calls=order=preempt=0;fail_create=0;
 kv_error=boot_error=reentry=ERR_OK;memset(record,0x53,sizeof record);memset(persisted,0,sizeof persisted);
}
void tearDown(void){}
static void run_worker(void){if(!setjmp(scheduler))task(NULL);}
BaseType_t xTaskCreatePinnedToCore(TaskFunction_t f,const char *name,uint32_t stack,void *arg,UBaseType_t priority,TaskHandle_t *out,BaseType_t core)
{
 TEST_ASSERT_EQUAL_STRING("hal_fw",name);TEST_ASSERT_EQUAL(4096,stack);TEST_ASSERT_NULL(arg);
 TEST_ASSERT_EQUAL(3,priority);TEST_ASSERT_EQUAL(0,core);++created;
 if(fail_create)return 0;task=f;if(preempt)run_worker();*out=&handle;return pdPASS;
}
void xTaskNotifyGive(TaskHandle_t h){TEST_ASSERT_EQUAL_PTR(&handle,h);++wakes;}
uint32_t ulTaskNotifyTake(BaseType_t clear,TickType_t timeout)
{TEST_ASSERT_EQUAL(pdTRUE,clear);TEST_ASSERT_EQUAL(portMAX_DELAY,timeout);if(wakes){--wakes;return 1;}longjmp(scheduler,1);}
ErrorCode hal_kv_set(uint16_t key,const uint8_t *bytes,uint16_t length)
{
 TEST_ASSERT_EQUAL(0x53,key);TEST_ASSERT_EQUAL(48,length);TEST_ASSERT_EQUAL(0,order++);
 ++kv_calls;memcpy(persisted,bytes,length);reentry=hal_boot_slot(0,1);return kv_error;
}
ErrorCode storage_boot_select_private(uint8_t slot,uint8_t trial)
{TEST_ASSERT_EQUAL(1,slot);TEST_ASSERT_EQUAL(1,trial);TEST_ASSERT_EQUAL(1,order++);++boot_calls;return boot_error;}
static void start(void){TEST_ASSERT_EQUAL(ERR_OK,hal_boot_finalize_start(1,1,0x53,record,48,&token));}
static void test_owned_copy_pending_stale_and_single_consumption(void)
{
 start();uint32_t saved=token;memset(record,0,48);ErrorCode result=SYS_OUT_OF_MEMORY;
 TEST_ASSERT_EQUAL(0,kv_calls);TEST_ASSERT_EQUAL(HAL_BUSY,hal_boot_finalize_poll(token,&result));
 TEST_ASSERT_EQUAL(HAL_UNKNOWN_ID,hal_boot_finalize_poll(token+1,&result));
 TEST_ASSERT_EQUAL(HAL_BUSY,hal_boot_finalize_start(1,1,0x53,record,48,&token));TEST_ASSERT_EQUAL(saved,token);
 TEST_ASSERT_EQUAL(HAL_BUSY,hal_boot_slot(1,1));run_worker();
 TEST_ASSERT_EQUAL(1,kv_calls);TEST_ASSERT_EQUAL(1,boot_calls);TEST_ASSERT_EQUAL(HAL_BUSY,reentry);
 for(unsigned i=0;i<48;i++)TEST_ASSERT_EQUAL(0x53,persisted[i]);
 TEST_ASSERT_EQUAL(HAL_UNKNOWN_ID,hal_boot_finalize_poll(token+1,&result));
 TEST_ASSERT_EQUAL(HAL_BUSY,hal_boot_slot(1,1));
 TEST_ASSERT_EQUAL(ERR_OK,hal_boot_finalize_poll(token,&result));TEST_ASSERT_EQUAL(ERR_OK,result);
 TEST_ASSERT_EQUAL(HAL_UNKNOWN_ID,hal_boot_finalize_poll(token,&result));
}
static void test_worker_creation_failure_has_no_effect_and_can_retry(void)
{
 fail_create=1;token=77;TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY,hal_boot_finalize_start(1,1,0x53,record,48,&token));
 TEST_ASSERT_EQUAL(77,token);TEST_ASSERT_EQUAL(0,kv_calls);TEST_ASSERT_EQUAL(0,boot_calls);
 fail_create=0;start();run_worker();ErrorCode result;TEST_ASSERT_EQUAL(ERR_OK,hal_boot_finalize_poll(token,&result));TEST_ASSERT_EQUAL(ERR_OK,result);
}
static void test_kv_failure_never_selects(void)
{kv_error=HAL_IO;start();run_worker();ErrorCode result;TEST_ASSERT_EQUAL(ERR_OK,hal_boot_finalize_poll(token,&result));TEST_ASSERT_EQUAL(HAL_IO,result);TEST_ASSERT_EQUAL(0,boot_calls);}
static void test_sdk_failure_is_terminal_and_worker_reused(void)
{
 boot_error=HAL_IO;start();uint32_t old=token;run_worker();ErrorCode result;
 TEST_ASSERT_EQUAL(ERR_OK,hal_boot_finalize_poll(token,&result));TEST_ASSERT_EQUAL(HAL_IO,result);
 boot_error=ERR_OK;order=0;start();TEST_ASSERT_NOT_EQUAL(old,token);TEST_ASSERT_EQUAL(1,created);
 TEST_ASSERT_EQUAL(HAL_UNKNOWN_ID,hal_boot_finalize_poll(old,&result));run_worker();
 TEST_ASSERT_EQUAL(ERR_OK,hal_boot_finalize_poll(token,&result));TEST_ASSERT_EQUAL(ERR_OK,result);
}
static void test_creation_preemption_waits_for_complete_descriptor(void)
{preempt=1;start();TEST_ASSERT_EQUAL(0,kv_calls);run_worker();ErrorCode result;TEST_ASSERT_EQUAL(ERR_OK,hal_boot_finalize_poll(token,&result));TEST_ASSERT_EQUAL(ERR_OK,result);}
static void test_invalid_arguments_never_create_worker(void)
{
 TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,hal_boot_finalize_start(2,1,0x53,record,48,&token));
 TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,hal_boot_finalize_start(1,1,0x53,record,49,&token));
 TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,hal_boot_finalize_start(1,1,0x53,NULL,48,&token));
 TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,hal_boot_finalize_start(1,1,0x53,record,48,NULL));
 TEST_ASSERT_EQUAL(HAL_NOT_SUPPORTED,hal_boot_finalize_start(1,1,0x70,record,48,&token));TEST_ASSERT_EQUAL(0,created);
}
int main(void)
{UNITY_BEGIN();RUN_TEST(test_owned_copy_pending_stale_and_single_consumption);RUN_TEST(test_worker_creation_failure_has_no_effect_and_can_retry);RUN_TEST(test_kv_failure_never_selects);RUN_TEST(test_sdk_failure_is_terminal_and_worker_reused);RUN_TEST(test_creation_preemption_waits_for_complete_descriptor);RUN_TEST(test_invalid_arguments_never_create_worker);return UNITY_END();}
