/** Actual target LED state machine; controlled task/SDK effects, not RTOS proof. */
#include <setjmp.h>
#include <string.h>
#include "unity.h"
#include "hal_led_strip.h"
#include "hal_platform_services.h"
#include "error_codes.h"
#ifndef LED_HAL_SOURCE
#define LED_HAL_SOURCE "../../platform/esp32s3/hal_led_strip_esp32s3.c"
#endif
#include LED_HAL_SOURCE
static int channel_token,bytes_token,copy_token,task_token,queue_token;
static TaskFunction_t task;
static jmp_buf scheduler;
static unsigned budget,wakes,resume_task,task_calls,channel_calls,bytes_calls,copy_calls,enable_calls,disable_calls,delete_calls,encoder_deletes,tx_calls,wait_calls,notice_attempts,notices,inflight;
static uint8_t task_fail,preempt,reenter,queue_full,disable_fail,delete_fail,encoder_delete_fail,sdk_reenter;
static unsigned fail_setup,fail_tx,partial_wait;
static esp_err_t wait_error;
static uint64_t now;
static uint8_t colors[16][3],snapshot[48];
static const uint8_t *payload;
static HalCompletion observed;
static ErrorCode reentrant_result;
static rmt_tx_event_callbacks_t callbacks;
static void run_driver(unsigned rounds);
void setUp(void)
{
#if LED_HAL_LEGACY
 led_busy=false;pending_transactions=0;
#else
 atomic_store(&led_state,LED_IDLE);led_worker=NULL;enabled=ready=0;drain_deadline=0;
#endif
 led_channel=bytes_encoder=copy_encoder=NULL;led_done=(Completion){0};memset(grb,0,sizeof grb);
 task=NULL;budget=wakes=resume_task=task_calls=channel_calls=bytes_calls=copy_calls=enable_calls=disable_calls=delete_calls=encoder_deletes=tx_calls=wait_calls=notice_attempts=notices=inflight=0;
 task_fail=preempt=reenter=queue_full=disable_fail=delete_fail=encoder_delete_fail=sdk_reenter=0;fail_setup=fail_tx=partial_wait=0;wait_error=ESP_OK;now=0;payload=NULL;memset(&callbacks,0,sizeof callbacks);
 for(unsigned i=0;i<16;++i){colors[i][0]=(uint8_t)(i+1);colors[i][1]=(uint8_t)(i+33);colors[i][2]=(uint8_t)(i+65);}
}
void tearDown(void){}
uint64_t hal_time_us(void){return now;}
BaseType_t xTaskCreatePinnedToCore(TaskFunction_t fn,const char *name,uint32_t stack,void *arg,UBaseType_t priority,TaskHandle_t *out,BaseType_t core)
{
 TEST_ASSERT_EQUAL_STRING("hal_led",name);TEST_ASSERT_EQUAL(3072,stack);TEST_ASSERT_NULL(arg);TEST_ASSERT_EQUAL(3,priority);TEST_ASSERT_EQUAL(0,core);++task_calls;
 if(task_fail)return 0;task=fn;
 if(reenter)reentrant_result=hal_led_strip_write(colors,(Completion){(HalQueue *)&queue_token,99});
 if(preempt)run_driver(1);
 *out=&task_token;return pdPASS;
}
void xTaskNotifyGive(TaskHandle_t handle){TEST_ASSERT_EQUAL_PTR(&task_token,handle);++wakes;}
uint32_t ulTaskNotifyTake(BaseType_t clear,TickType_t timeout)
{TEST_ASSERT_EQUAL(pdTRUE,clear);TEST_ASSERT_EQUAL(portMAX_DELAY,timeout);if(wakes){wakes=0;return 1;}if(resume_task){resume_task=0;return 1;}longjmp(scheduler,1);}
void vTaskDelay(TickType_t ticks)
{TEST_ASSERT_EQUAL(1,ticks);now+=1000;if(budget&&!--budget){resume_task=1;longjmp(scheduler,1);}}
static void run_driver(unsigned rounds)
{
#if LED_HAL_LEGACY
 (void)rounds;while(inflight){--inflight;if(callbacks.on_trans_done)callbacks.on_trans_done(&channel_token,NULL,NULL);}
#else
 TEST_ASSERT_NOT_NULL(task);budget=rounds;if(!setjmp(scheduler))task(NULL);
#endif
}
esp_err_t rmt_new_tx_channel(const rmt_tx_channel_config_t *c,rmt_channel_handle_t *out)
{++channel_calls;TEST_ASSERT_EQUAL(48,c->gpio_num);TEST_ASSERT_EQUAL(10000000,c->resolution_hz);TEST_ASSERT_EQUAL(64,c->mem_block_symbols);TEST_ASSERT_EQUAL(4,c->trans_queue_depth);if(fail_setup==1)return ESP_FAIL;*out=&channel_token;return ESP_OK;}
esp_err_t rmt_new_bytes_encoder(const rmt_bytes_encoder_config_t *c,rmt_encoder_handle_t *out)
{++bytes_calls;TEST_ASSERT_EQUAL(4,c->bit0.duration0);TEST_ASSERT_EQUAL(8,c->bit0.duration1);TEST_ASSERT_EQUAL(8,c->bit1.duration0);TEST_ASSERT_EQUAL(4,c->bit1.duration1);TEST_ASSERT_EQUAL(1,c->flags.msb_first);if(fail_setup==2)return ESP_FAIL;*out=&bytes_token;return ESP_OK;}
esp_err_t rmt_new_copy_encoder(const rmt_copy_encoder_config_t *c,rmt_encoder_handle_t *out)
{(void)c;++copy_calls;if(fail_setup==3)return ESP_FAIL;*out=&copy_token;return ESP_OK;}
esp_err_t rmt_enable(rmt_channel_handle_t c){TEST_ASSERT_EQUAL_PTR(&channel_token,c);++enable_calls;return fail_setup==4?ESP_FAIL:ESP_OK;}
esp_err_t rmt_disable(rmt_channel_handle_t c){TEST_ASSERT_EQUAL_PTR(&channel_token,c);++disable_calls;if(disable_fail)return ESP_FAIL;inflight=0;return ESP_OK;}
esp_err_t rmt_del_channel(rmt_channel_handle_t c){TEST_ASSERT_EQUAL_PTR(&channel_token,c);++delete_calls;if(delete_fail)return ESP_FAIL;TEST_ASSERT_EQUAL(0,inflight);return ESP_OK;}
esp_err_t rmt_del_encoder(rmt_encoder_handle_t e){TEST_ASSERT_TRUE(e==&bytes_token||e==&copy_token);++encoder_deletes;return encoder_delete_fail?ESP_FAIL:ESP_OK;}
esp_err_t rmt_tx_register_event_callbacks(rmt_channel_handle_t c,const rmt_tx_event_callbacks_t *cb,void *arg)
{(void)c;(void)arg;callbacks=*cb;return ESP_OK;}
esp_err_t rmt_transmit(rmt_channel_handle_t c,rmt_encoder_handle_t encoder,const void *data,size_t size,const rmt_transmit_config_t *config)
{
 TEST_ASSERT_EQUAL_PTR(&channel_token,c);TEST_ASSERT_EQUAL(0,config->loop_count);
#if !LED_HAL_LEGACY
 TEST_ASSERT_EQUAL(1,config->flags.queue_nonblocking);
#endif
 ++tx_calls;
 if(sdk_reenter)reentrant_result=hal_led_strip_write(colors,(Completion){(HalQueue *)&queue_token,98});
 if(encoder==&bytes_token){TEST_ASSERT_EQUAL(48,size);payload=data;memcpy(snapshot,data,48);}
 else {TEST_ASSERT_EQUAL_PTR(&copy_token,encoder);TEST_ASSERT_EQUAL(4,size);const rmt_symbol_word_t *r=data;TEST_ASSERT_EQUAL(0,r->level0|r->level1);TEST_ASSERT_EQUAL(1500,r->duration0);TEST_ASSERT_EQUAL(1500,r->duration1);}
 if(fail_tx==tx_calls)return ESP_FAIL;++inflight;return ESP_OK;
}
esp_err_t rmt_tx_wait_all_done(rmt_channel_handle_t c,int ms)
{
 TEST_ASSERT_EQUAL_PTR(&channel_token,c);TEST_ASSERT_EQUAL(10,ms);++wait_calls;
 if(payload)TEST_ASSERT_EQUAL_MEMORY(snapshot,payload,48);
 if(partial_wait){--partial_wait;if(inflight)--inflight;now+=10000;return ESP_ERR_TIMEOUT;}
 if(wait_error==ESP_ERR_TIMEOUT)now+=10000;
 if(wait_error==ESP_OK)inflight=0;
 return wait_error;
}
ErrorCode hal_queue_send(HalQueue *q,const void *item)
{TEST_ASSERT_EQUAL_PTR(&queue_token,q);++notice_attempts;if(queue_full)return HAL_BUSY;observed=*(const HalCompletion *)item;++notices;return ERR_OK;}
static ErrorCode submit(uint16_t id){return hal_led_strip_write(colors,(Completion){(HalQueue *)&queue_token,id});}
static void test_full_notice_queue_keeps_snapshot_and_refuses_new_work(void)
{
 queue_full=1;TEST_ASSERT_EQUAL(ERR_OK,submit(41));run_driver(8);TEST_ASSERT_EQUAL(0,notices);TEST_ASSERT_GREATER_THAN(0,notice_attempts);TEST_ASSERT_EQUAL(HAL_BUSY,submit(42));TEST_ASSERT_EQUAL(2,tx_calls);queue_full=0;run_driver(8);TEST_ASSERT_EQUAL(1,notices);TEST_ASSERT_EQUAL(41,observed.operation_id);TEST_ASSERT_EQUAL(ERR_OK,observed.status);TEST_ASSERT_EQUAL(0,observed.length);run_driver(1);TEST_ASSERT_EQUAL(1,notices);
}
static void test_task_failure_retry_preemption_and_reentrant_admission(void)
{
 TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,hal_led_strip_write(NULL,(Completion){0}));task_fail=1;TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY,submit(1));TEST_ASSERT_EQUAL(0,channel_calls);task_fail=0;preempt=reenter=1;TEST_ASSERT_EQUAL(ERR_OK,submit(2));TEST_ASSERT_EQUAL(HAL_BUSY,reentrant_result);TEST_ASSERT_EQUAL(0,tx_calls);run_driver(8);TEST_ASSERT_EQUAL(1,notices);TEST_ASSERT_EQUAL(2,observed.operation_id);TEST_ASSERT_EQUAL(2,task_calls);
}
static void test_private_grb_snapshot_reuse_and_null_notice(void)
{
 TEST_ASSERT_EQUAL(ERR_OK,submit(3));sdk_reenter=1;memset(colors,0,sizeof colors);run_driver(8);TEST_ASSERT_EQUAL(HAL_BUSY,reentrant_result);for(unsigned i=0;i<16;++i){TEST_ASSERT_EQUAL(i+33,snapshot[3*i]);TEST_ASSERT_EQUAL(i+1,snapshot[3*i+1]);TEST_ASSERT_EQUAL(i+65,snapshot[3*i+2]);}TEST_ASSERT_EQUAL(ERR_OK,submit(4));run_driver(8);TEST_ASSERT_EQUAL(1,channel_calls);TEST_ASSERT_EQUAL(1,task_calls);TEST_ASSERT_EQUAL(2,notices);TEST_ASSERT_EQUAL(ERR_OK,hal_led_strip_write(colors,(Completion){0}));run_driver(8);TEST_ASSERT_EQUAL(2,notices);TEST_ASSERT_EQUAL(6,tx_calls);
}
static void test_each_partial_start_failure_cleans_and_retries(void)
{
 for(unsigned stage=1;stage<=4;++stage){fail_setup=stage;TEST_ASSERT_EQUAL(ERR_OK,submit((uint16_t)(10+stage)));run_driver(12);TEST_ASSERT_EQUAL(stage,notices);TEST_ASSERT_EQUAL(HAL_IO,observed.status);TEST_ASSERT_EQUAL(0,inflight);TEST_ASSERT_NULL(led_channel);TEST_ASSERT_NULL(bytes_encoder);TEST_ASSERT_NULL(copy_encoder);}
 fail_setup=0;TEST_ASSERT_EQUAL(ERR_OK,submit(19));run_driver(8);TEST_ASSERT_EQUAL(ERR_OK,observed.status);TEST_ASSERT_EQUAL(5,notices);TEST_ASSERT_EQUAL(1,task_calls);
}
static void test_failed_data_or_reset_never_replays_prefix_and_drains_before_notice(void)
{
 fail_tx=1;TEST_ASSERT_EQUAL(ERR_OK,submit(21));run_driver(8);TEST_ASSERT_EQUAL(HAL_IO,observed.status);TEST_ASSERT_EQUAL(1,tx_calls);TEST_ASSERT_EQUAL(0,wait_calls);
 fail_tx=3;TEST_ASSERT_EQUAL(ERR_OK,submit(22));run_driver(1);TEST_ASSERT_EQUAL(1,inflight);TEST_ASSERT_EQUAL(1,notices);partial_wait=1;run_driver(1);TEST_ASSERT_EQUAL(1,notices);TEST_ASSERT_EQUAL(HAL_BUSY,submit(23));run_driver(8);TEST_ASSERT_EQUAL(2,notices);TEST_ASSERT_EQUAL(22,observed.operation_id);TEST_ASSERT_EQUAL(HAL_IO,observed.status);TEST_ASSERT_EQUAL(3,tx_calls);fail_tx=0;TEST_ASSERT_EQUAL(ERR_OK,submit(24));run_driver(8);TEST_ASSERT_EQUAL(ERR_OK,observed.status);
}
static void test_wait_timeout_aborts_only_after_guard_and_retains_failed_cleanup(void)
{
 wait_error=ESP_ERR_TIMEOUT;disable_fail=1;TEST_ASSERT_EQUAL(ERR_OK,submit(31));run_driver(5);TEST_ASSERT_EQUAL(0,disable_calls);TEST_ASSERT_EQUAL(0,notices);TEST_ASSERT_EQUAL(HAL_BUSY,submit(32));run_driver(5);TEST_ASSERT_GREATER_THAN(0,disable_calls);TEST_ASSERT_EQUAL(0,notices);TEST_ASSERT_EQUAL_MEMORY(snapshot,payload,48);disable_fail=0;run_driver(8);TEST_ASSERT_EQUAL(1,notices);TEST_ASSERT_EQUAL(HAL_TIMEOUT,observed.status);TEST_ASSERT_EQUAL(2,tx_calls);TEST_ASSERT_EQUAL(0,inflight);wait_error=ESP_OK;TEST_ASSERT_EQUAL(ERR_OK,submit(33));run_driver(8);TEST_ASSERT_EQUAL(ERR_OK,observed.status);
}
static void test_non_timeout_wait_error_and_cleanup_failures_keep_resources(void)
{
 wait_error=ESP_FAIL;delete_fail=1;TEST_ASSERT_EQUAL(ERR_OK,submit(35));run_driver(5);TEST_ASSERT_EQUAL(0,notices);TEST_ASSERT_NOT_NULL(led_channel);TEST_ASSERT_EQUAL(1,disable_calls);TEST_ASSERT_EQUAL(HAL_BUSY,submit(36));delete_fail=0;encoder_delete_fail=1;run_driver(2);TEST_ASSERT_NULL(led_channel);TEST_ASSERT_NOT_NULL(bytes_encoder);TEST_ASSERT_EQUAL(1,disable_calls);TEST_ASSERT_EQUAL(0,notices);encoder_delete_fail=0;run_driver(8);TEST_ASSERT_EQUAL(1,notices);TEST_ASSERT_EQUAL(35,observed.operation_id);TEST_ASSERT_EQUAL(HAL_IO,observed.status);TEST_ASSERT_EQUAL(0,inflight);
}
int main(int argc,char **argv)
{(void)argv;UNITY_BEGIN();if(argc>1){RUN_TEST(test_full_notice_queue_keeps_snapshot_and_refuses_new_work);return UNITY_END();}RUN_TEST(test_full_notice_queue_keeps_snapshot_and_refuses_new_work);RUN_TEST(test_task_failure_retry_preemption_and_reentrant_admission);RUN_TEST(test_private_grb_snapshot_reuse_and_null_notice);RUN_TEST(test_each_partial_start_failure_cleans_and_retries);RUN_TEST(test_failed_data_or_reset_never_replays_prefix_and_drains_before_notice);RUN_TEST(test_wait_timeout_aborts_only_after_guard_and_retains_failed_cleanup);RUN_TEST(test_non_timeout_wait_error_and_cleanup_failures_keep_resources);return UNITY_END();}
