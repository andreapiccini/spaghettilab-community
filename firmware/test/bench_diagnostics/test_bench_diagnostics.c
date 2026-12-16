/** Actual diagnostic command bodies; deterministic HAL boundary, not hardware. */
#include <string.h>
#include "unity.h"
#include "bench.h"
#include "hal_pwm_capture.h"
#include "hal_analog.h"
#include "hal_system.h"
#include "hal_led_strip.h"
#include "hal_platform_services.h"
#include "error_codes.h"
static int cap_token,irq_token;
static uint64_t now;
static ErrorCode create_error,admission,terminal,receive_error,notify_error,register_error,take_error,lost_error;
static unsigned created,pwm_calls,stop_calls,ref_calls,capture_calls,register_calls,detach_calls,takes;
static uint32_t last_window,last_hz;static uint16_t last_duty,last_mv,reported;
static uint8_t last_row,deliver,wrong_id,owned,flood;
static Edge *borrowed;static Completion capture_done;static HalQueue *notify;
void setUp(void)
{
 now=0;create_error=admission=terminal=receive_error=notify_error=register_error=lost_error=ERR_OK;take_error=HAL_EMPTY;
 pwm_calls=stop_calls=ref_calls=capture_calls=register_calls=detach_calls=takes=0;deliver=1;wrong_id=flood=0;reported=200;notify=NULL;
 TEST_ASSERT_FALSE(owned);
}
void tearDown(void){TEST_ASSERT_FALSE(owned);}
uint64_t hal_time_us(void){return now;}
ErrorCode hal_queue_create(uint16_t count,uint16_t size,HalQueue **q)
{TEST_ASSERT_EQUAL(sizeof(HalCompletion),size);if(create_error)return create_error;++created;*q=(HalQueue *)(count==2?&cap_token:&irq_token);return ERR_OK;}
ErrorCode hal_queue_receive(HalQueue *q,void *out,uint32_t wait)
{
 if(receive_error)return receive_error;
 if(q==(HalQueue *)&cap_token) {
  if(owned&&deliver){*(HalCompletion *)out=(HalCompletion){(uint16_t)(capture_done.operation_id+(wrong_id?1:0)),terminal,reported};if(!wrong_id){owned=0;borrowed[0]=(Edge){17,1};}return ERR_OK;}
 } else {TEST_ASSERT_EQUAL_PTR(&irq_token,q);if(flood){now+=10000000;return HAL_TIMEOUT;}}
 now+=wait;return HAL_TIMEOUT;
}
ErrorCode hal_pwm_start(PinRef pin,uint32_t hz,uint16_t duty,uint32_t *real)
{++pwm_calls;TEST_ASSERT_EQUAL(0,pin.is_signal);last_row=pin.id;last_hz=hz;last_duty=duty;*real=hz;return admission;}
ErrorCode hal_pwm_stop(PinRef pin){++stop_calls;last_row=pin.id;return admission;}
ErrorCode hal_analog_write(SignalId signal,uint16_t mv)
{TEST_ASSERT_EQUAL(SIGNAL_GEN_PWM,signal);++ref_calls;last_mv=mv;return admission;}
ErrorCode hal_capture_edges(RowId row,uint32_t window,Edge *buffer,uint16_t max,Completion done)
{TEST_ASSERT_FALSE(owned);++capture_calls;last_row=row;last_window=window;TEST_ASSERT_EQUAL(1024,max);if(admission==ERR_OK){owned=1;borrowed=buffer;capture_done=done;}return admission;}
ErrorCode hal_irq_set_notify(HalQueue *q)
{if(q){if(notify_error)return notify_error;notify=q;}else {++detach_calls;notify=NULL;}return ERR_OK;}
ErrorCode hal_interrupt_register(PinRef pin,EdgeKind edge,uint16_t network)
{++register_calls;TEST_ASSERT_EQUAL(0,pin.is_signal);TEST_ASSERT_EQUAL(EDGE_BOTH,edge);TEST_ASSERT_EQUAL(0x10+pin.id,network);last_row=pin.id;return register_error;}
ErrorCode hal_irq_take(IrqEvent *e)
{++takes;if(flood){*e=(IrqEvent){.network=0x12,.value=1,.timestamp_us=now};return ERR_OK;}return take_error;}
ErrorCode hal_irq_lost(uint32_t *lost){*lost=3;return lost_error;}
void esp32s3_irq_stats(uint32_t *events,uint32_t *max_us){*events=1000;*max_us=4;}
ErrorCode hal_led_strip_write(const uint8_t colors[16][3],Completion done){(void)colors;(void)done;return HAL_IO;}
ErrorCode hal_cpu_load(uint8_t *load){*load=0;return ERR_OK;}
static ErrorCode capture(char *row,char *ms){char *a[]={"capture",row,ms};return bench_capture(3,a);}
static ErrorCode irq(char *row){char *a[]={"irq",row};return bench_irq(2,a);}
static void test_invalid_numbers_never_reach_hardware(void)
{
 char *a[]={"pwm","256","1000","500"};TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,bench_pwm(4,a));a[1]="0";a[3]="65536";TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,bench_pwm(4,a));a[3]="500x";TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,bench_pwm(4,a));a[3]="500";a[2]="4294967296";TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,bench_pwm(4,a));a[2]="0";TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,bench_pwm(4,a));
 char *b[]={"ref","65536"};TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,bench_ref(2,b));b[1]="-1";TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,bench_ref(2,b));b[1]=" 1";TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,bench_ref(2,b));
 TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,capture("256","10"));TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,capture("0","4294968"));TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,capture("0","0"));TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,irq("256"));TEST_ASSERT_EQUAL(0,pwm_calls+ref_calls+capture_calls+register_calls);TEST_ASSERT_EQUAL(0,created);
}
static void test_pwm_reference_boundaries_and_errors(void)
{
 char *a[]={"pwm","15","1000000","1000"};TEST_ASSERT_EQUAL(ERR_OK,bench_pwm(4,a));TEST_ASSERT_EQUAL(15,last_row);TEST_ASSERT_EQUAL(1000000,last_hz);TEST_ASSERT_EQUAL(1000,last_duty);admission=HAL_IO;TEST_ASSERT_EQUAL(HAL_IO,bench_pwm(4,a));char *b[]={"pwm_stop","15"};TEST_ASSERT_EQUAL(HAL_IO,bench_pwm_stop(2,b));b[1]="16";TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,bench_pwm_stop(2,b));TEST_ASSERT_EQUAL(1,stop_calls);char *c[]={"ref","3300"};TEST_ASSERT_EQUAL(HAL_IO,bench_ref(2,c));TEST_ASSERT_EQUAL(3300,last_mv);TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,bench_pwm(3,a));
}
static void test_capture_setup_admission_and_full_window(void)
{
 create_error=SYS_OUT_OF_MEMORY;TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY,capture("0","10"));create_error=ERR_OK;admission=HAL_BUSY;TEST_ASSERT_EQUAL(HAL_BUSY,capture("0","10"));admission=ERR_OK;TEST_ASSERT_EQUAL(ERR_OK,capture("15","4294967"));TEST_ASSERT_EQUAL(4294967000u,last_window);TEST_ASSERT_EQUAL(15,last_row);TEST_ASSERT_EQUAL(1,created);
}
static void test_capture_terminal_errors_and_length(void)
{
 terminal=HAL_TIMEOUT;TEST_ASSERT_EQUAL(HAL_TIMEOUT,capture("1","10"));terminal=ERR_OK;reported=1025;TEST_ASSERT_EQUAL(HAL_IO,capture("1","10"));reported=1024;TEST_ASSERT_EQUAL(ERR_OK,capture("1","10"));
}
static void test_capture_timeout_retains_buffer_until_late_notice(void)
{
 deliver=0;TEST_ASSERT_EQUAL(IO_TIMEOUT,capture("1","10"));TEST_ASSERT_EQUAL(1010000,now);TEST_ASSERT_TRUE(owned);Edge *old=borrowed;TEST_ASSERT_EQUAL(HAL_BUSY,capture("2","10"));TEST_ASSERT_EQUAL(1,capture_calls);old[1]=(Edge){44,1};deliver=1;TEST_ASSERT_EQUAL(ERR_OK,capture("2","10"));TEST_ASSERT_EQUAL_PTR(old,borrowed);TEST_ASSERT_EQUAL(44,old[1].time_us);TEST_ASSERT_EQUAL(2,capture_calls);
}
static void test_capture_queue_and_unrelated_notice_do_not_release_owner(void)
{
 receive_error=HAL_IO;TEST_ASSERT_EQUAL(HAL_IO,capture("1","10"));TEST_ASSERT_TRUE(owned);receive_error=ERR_OK;wrong_id=1;TEST_ASSERT_EQUAL(HAL_IO,capture("1","10"));TEST_ASSERT_EQUAL(1,capture_calls);TEST_ASSERT_TRUE(owned);wrong_id=0;TEST_ASSERT_EQUAL(ERR_OK,capture("1","10"));TEST_ASSERT_EQUAL(2,capture_calls);
}
static void test_irq_setup_failures_and_detach_on_registration_failure(void)
{
 create_error=HAL_IO;TEST_ASSERT_EQUAL(HAL_IO,irq("2"));create_error=SYS_OUT_OF_MEMORY;TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY,irq("2"));create_error=ERR_OK;notify_error=HAL_IO;TEST_ASSERT_EQUAL(HAL_IO,irq("2"));TEST_ASSERT_EQUAL(0,register_calls);notify_error=ERR_OK;register_error=HAL_BUSY;TEST_ASSERT_EQUAL(HAL_BUSY,irq("2"));TEST_ASSERT_NULL(notify);TEST_ASSERT_EQUAL(1,detach_calls);
}
static void test_irq_normal_errors_and_bounded_ring_drain(void)
{
 TEST_ASSERT_EQUAL(ERR_OK,irq("2"));TEST_ASSERT_EQUAL(10000000,now);TEST_ASSERT_NULL(notify);receive_error=HAL_IO;TEST_ASSERT_EQUAL(HAL_IO,irq("2"));TEST_ASSERT_NULL(notify);receive_error=ERR_OK;take_error=HAL_IO;TEST_ASSERT_EQUAL(HAL_IO,irq("2"));TEST_ASSERT_NULL(notify);take_error=HAL_EMPTY;now=0;takes=0;flood=1;TEST_ASSERT_EQUAL(ERR_OK,irq("2"));TEST_ASSERT_EQUAL(64,takes);TEST_ASSERT_NULL(notify);
}
static void test_irq_statistics_error_is_not_reported_as_success(void)
{char *a[]={"irq_stats"};lost_error=HAL_IO;TEST_ASSERT_EQUAL(HAL_IO,bench_irq_stats(1,a));lost_error=ERR_OK;TEST_ASSERT_EQUAL(ERR_OK,bench_irq_stats(1,a));}
int main(int argc,char **argv)
{(void)argv;UNITY_BEGIN();if(argc>1){RUN_TEST(test_invalid_numbers_never_reach_hardware);RUN_TEST(test_irq_statistics_error_is_not_reported_as_success);return UNITY_END();}RUN_TEST(test_invalid_numbers_never_reach_hardware);RUN_TEST(test_pwm_reference_boundaries_and_errors);RUN_TEST(test_capture_setup_admission_and_full_window);RUN_TEST(test_capture_terminal_errors_and_length);RUN_TEST(test_capture_timeout_retains_buffer_until_late_notice);RUN_TEST(test_capture_queue_and_unrelated_notice_do_not_release_owner);RUN_TEST(test_irq_setup_failures_and_detach_on_registration_failure);RUN_TEST(test_irq_normal_errors_and_bounded_ring_drain);RUN_TEST(test_irq_statistics_error_is_not_reported_as_success);return UNITY_END();}
