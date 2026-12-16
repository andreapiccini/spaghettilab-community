/** Actual target queue/timer code; SDK effects modeled, no RTOS timing proof. */
#include "services_sdk.h"
#include "unity.h"
#include "hal_platform_services.h"
#include "error_codes.h"
static unsigned created,started,deleted,sent;static int create_error,start_error;
static TickType_t waited;static esp_timer_create_args_t args;static HalCompletion tick;
void setUp(void){created=started=deleted=sent=0;create_error=start_error=ESP_OK;waited=0;}
void tearDown(void){}
int esp_timer_create(const esp_timer_create_args_t *in,esp_timer_handle_t *out)
{++created;if(create_error)return create_error;args=*in;*out=(void *)5;return ESP_OK;}
int esp_timer_start_periodic(esp_timer_handle_t h,uint64_t period)
{TEST_ASSERT_EQUAL_PTR((void *)5,h);TEST_ASSERT_EQUAL(1000,period);++started;return start_error;}
int esp_timer_delete(esp_timer_handle_t h){TEST_ASSERT_EQUAL_PTR((void *)5,h);++deleted;return ESP_OK;}
int64_t esp_timer_get_time(void){return 0;}
BaseType_t xQueueSend(QueueHandle_t q,const void *p,TickType_t wait)
{TEST_ASSERT_EQUAL_PTR((void *)6,q);TEST_ASSERT_EQUAL(0,wait);tick=*(const HalCompletion *)p;++sent;return pdTRUE;}
BaseType_t xQueueReceive(QueueHandle_t q,void *p,TickType_t wait)
{(void)q;(void)p;waited=wait;return pdFALSE;}
static void test_create_failure_owns_no_handle(void)
{create_error=ESP_FAIL;TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY,hal_timer_start(1000,(HalQueue *)6));TEST_ASSERT_EQUAL(0,started);TEST_ASSERT_EQUAL(0,deleted);}
static void test_failed_start_deletes_only_fresh_handle(void)
{start_error=ESP_FAIL;TEST_ASSERT_EQUAL(HAL_IO,hal_timer_start(1000,(HalQueue *)6));TEST_ASSERT_EQUAL(1,created);TEST_ASSERT_EQUAL(1,started);TEST_ASSERT_EQUAL(1,deleted);}
static void test_success_keeps_timer_and_publishes_actual_completion(void)
{TEST_ASSERT_EQUAL(ERR_OK,hal_timer_start(1000,(HalQueue *)6));TEST_ASSERT_EQUAL(0,deleted);args.callback(args.arg);TEST_ASSERT_EQUAL(1,sent);TEST_ASSERT_EQUAL(HAL_OPERATION_TIMER,tick.operation_id);TEST_ASSERT_EQUAL(ERR_OK,tick.status);}
static void test_full_u32_timeout_rounds_up_without_overflow(void)
{HalCompletion c;TEST_ASSERT_EQUAL(HAL_TIMEOUT,hal_queue_receive((HalQueue *)6,&c,UINT32_MAX));TEST_ASSERT_EQUAL(4294968,waited);TEST_ASSERT_EQUAL(HAL_TIMEOUT,hal_queue_receive((HalQueue *)6,&c,1));TEST_ASSERT_EQUAL(1,waited);TEST_ASSERT_EQUAL(HAL_TIMEOUT,hal_queue_receive((HalQueue *)6,&c,0));TEST_ASSERT_EQUAL(0,waited);}
int main(void)
{UNITY_BEGIN();RUN_TEST(test_create_failure_owns_no_handle);RUN_TEST(test_failed_start_deletes_only_fresh_handle);RUN_TEST(test_success_keeps_timer_and_publishes_actual_completion);RUN_TEST(test_full_u32_timeout_rounds_up_without_overflow);return UNITY_END();}
