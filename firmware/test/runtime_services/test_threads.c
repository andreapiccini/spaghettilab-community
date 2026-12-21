#define _POSIX_C_SOURCE 200809L
#include <time.h>
#include "unity.h"
#include "test_support.h"
#include "runtime_services.h"
#include "health_supervisor.h"
#include "error_codes.h"
#include "sim_control.h"
static HalQueue *runtime;
void setUp(void){test_reset_all();TEST_ASSERT_EQUAL(ERR_OK,hal_queue_create(32,sizeof(HalCompletion),&runtime));TEST_ASSERT_EQUAL(ERR_OK,hal_runtime_bind(runtime));TEST_ASSERT_EQUAL(ERR_OK,runtime_services_init(runtime));}
void tearDown(void){sim_reset();}
static void test_real_worker_cancellation_and_buffer_reuse_are_correlated(void)
{
 TEST_ASSERT_EQUAL(ERR_OK,health_supervisor_service_register());TEST_ASSERT_EQUAL(ERR_OK,hal_context_create(runtime_services_round,CONTEXT_SERVICE,GROUP_SYSTEM,2,8192));
 RuntimeStatusInput in={.count=32,.alive_mask=UINT32_MAX};unsigned submitted=0;uint32_t last=0;uint64_t end=hal_time_us()+6000000;
 while((submitted<2000||!runtime_services_worker_idle())&&hal_time_us()<end) {
  if(submitted<2000){in.turn_max[31]=100+submitted;ErrorCode err=runtime_services_status_submit(&in);TEST_ASSERT_TRUE(err==ERR_OK||err==HAL_BUSY);if(err==ERR_OK){++submitted;if(submitted%127==0)runtime_services_invalidate();}}
  RuntimeStatusOutput out;if(runtime_services_status_take(&out)){TEST_ASSERT_EQUAL(runtime_services_generation(),out.epoch);TEST_ASSERT_GREATER_THAN(last,out.sequence);TEST_ASSERT_EQUAL(99+out.sequence,out.slowest);last=out.sequence;}
  HalCompletion c;while(hal_runtime_receive(runtime,&c,0)==ERR_OK){}
  struct timespec nap={0,100000};nanosleep(&nap,NULL);
 }
 TEST_ASSERT_EQUAL(2000,submitted);TEST_ASSERT_TRUE(runtime_services_worker_idle());TEST_ASSERT_EQUAL(2000,last);
}
static void test_deadline_notification_wakes_wait_without_an_enqueued_event(void)
{
 TEST_ASSERT_EQUAL(ERR_OK,health_supervisor_service_register());TEST_ASSERT_EQUAL(ERR_OK,hal_context_create(runtime_services_round,CONTEXT_SERVICE,GROUP_SYSTEM,2,8192));
 HalCompletion startup;TEST_ASSERT_EQUAL(ERR_OK,hal_runtime_receive(runtime,&startup,200000));TEST_ASSERT_EQUAL(HAL_OPERATION_WAKE,startup.operation_id);TEST_ASSERT_TRUE(runtime_services_worker_ready());
 TEST_ASSERT_EQUAL(ERR_OK,hal_deadline_init(runtime));TEST_ASSERT_EQUAL(ERR_OK,hal_deadline_arm(hal_time_us()+20000));HalCompletion c;
 TEST_ASSERT_EQUAL(HAL_EMPTY,hal_runtime_receive(runtime,&c,200000));TEST_ASSERT_TRUE(hal_deadline_pending());hal_deadline_cancel();
 TEST_ASSERT_EQUAL(HAL_TIMEOUT,hal_queue_receive(runtime,&c,0));
}
int main(void){UNITY_BEGIN();RUN_TEST(test_real_worker_cancellation_and_buffer_reuse_are_correlated);RUN_TEST(test_deadline_notification_wakes_wait_without_an_enqueued_event);return UNITY_END();}
