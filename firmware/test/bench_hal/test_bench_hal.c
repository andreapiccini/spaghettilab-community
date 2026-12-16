/** Exercise actual bench allocation/completion ownership before physical tests. */
#include <stdlib.h>
#include "unity.h"
#include "bench.h"
#include "hal_analog.h"
#include "hal_pin.h"
#include "hal_pulse.h"
#include "hal_platform_services.h"
#include "error_codes.h"
static unsigned allocations,frees,live,queue_creates,receives,rx_calls;
static ErrorCode admission,terminal,rx_admission,rx_terminal;static uint8_t allocation_fail,queue_fail,receiving;static uint16_t *stream_buffer;
static uint32_t stream_count,reported;static uint8_t pending,oversized;
static uint16_t pulse_length;
static int queue_token;
void setUp(void)
{allocations=frees=live=receives=rx_calls=0;admission=terminal=rx_admission=rx_terminal=ERR_OK;allocation_fail=queue_fail=receiving=0;stream_buffer=NULL;pending=oversized=0;reported=0;pulse_length=1;}
void tearDown(void){TEST_ASSERT_EQUAL(0,live);}
ErrorCode hal_big_alloc(uint32_t size,void **out)
{if(allocation_fail)return SYS_OUT_OF_MEMORY;*out=calloc(1,size);if(!*out)return SYS_OUT_OF_MEMORY;++allocations;++live;return ERR_OK;}
ErrorCode hal_big_free(void *p)
{TEST_ASSERT_NOT_NULL(p);TEST_ASSERT_FALSE(pending);free(p);++frees;--live;return ERR_OK;}
ErrorCode hal_queue_create(uint16_t n,uint16_t size,HalQueue **q)
{(void)n;TEST_ASSERT_EQUAL(sizeof(HalCompletion),size);++queue_creates;if(queue_fail)return SYS_OUT_OF_MEMORY;*q=(HalQueue *)&queue_token;return ERR_OK;}
ErrorCode hal_queue_receive(HalQueue *q,void *out,uint32_t wait)
{TEST_ASSERT_EQUAL_PTR(&queue_token,q);(void)wait;++receives;TEST_ASSERT_TRUE(pending);pending=0;
 if(stream_buffer){if(terminal==ERR_OK)for(uint32_t i=0;i<stream_count;++i)stream_buffer[i]=1650;
 *(HalCompletion *)out=(HalCompletion){1,terminal,oversized?stream_count+1:stream_count};}
 else *(HalCompletion *)out=(HalCompletion){receiving?2:1,receiving?rx_terminal:terminal,pulse_length};return ERR_OK;}
ErrorCode hal_analog_stream(RowId row,uint32_t hz,uint16_t *buffer,uint32_t n,Completion done)
{TEST_ASSERT_EQUAL(1,row);TEST_ASSERT_EQUAL(10000,hz);TEST_ASSERT_NOT_NULL(done.queue);stream_buffer=buffer;stream_count=n;reported=n;if(admission==ERR_OK)pending=1;return admission;}
ErrorCode hal_analog_read(RowId row,uint16_t *mv){(void)row;*mv=1650;return ERR_OK;}
ErrorCode hal_analog_write(SignalId s,uint16_t mv){(void)s;(void)mv;return ERR_OK;}
ErrorCode hal_pin_mode(RowId row,PinMode mode){(void)row;(void)mode;return ERR_OK;}
ErrorCode hal_pin_read(RowId row,uint8_t *level){(void)row;*level=0;return ERR_OK;}
ErrorCode hal_pin_write(RowId row,uint8_t level){(void)row;(void)level;return ERR_OK;}
ErrorCode hal_pulse_send(RowId row,const uint32_t *items,uint16_t n,Completion done)
{(void)row;(void)items;(void)n;(void)done;if(admission==ERR_OK)pending=1;return admission;}
ErrorCode hal_pulse_receive(RowId row,uint32_t *items,uint16_t n,uint32_t idle,uint32_t timeout,Completion done)
{(void)row;(void)items;(void)n;(void)idle;(void)timeout;(void)done;++rx_calls;receiving=1;if(rx_admission==ERR_OK)pending=1;return rx_admission;}
static ErrorCode stream(void)
{char *args[]={"stream","1","10000","10000"};return bench_stream(4,args);}
static void test_stream_setup_failure_does_not_acquire_buffer(void)
{queue_fail=1;TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY,stream());TEST_ASSERT_EQUAL(0,allocations);queue_fail=0;allocation_fail=1;TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY,stream());TEST_ASSERT_EQUAL(0,allocations);TEST_ASSERT_EQUAL(0,receives);}
static void test_repeated_stream_releases_only_after_completion(void)
{unsigned queues_before=queue_creates;for(unsigned i=0;i<3;++i){TEST_ASSERT_EQUAL(ERR_OK,stream());TEST_ASSERT_EQUAL(10000,reported);TEST_ASSERT_EQUAL(i+1,allocations);TEST_ASSERT_EQUAL(allocations,frees);TEST_ASSERT_EQUAL(0,live);}TEST_ASSERT_LESS_OR_EQUAL(1,queue_creates-queues_before);}
static void test_stream_start_failure_and_terminal_failure_release_buffer(void)
{admission=HAL_BUSY;TEST_ASSERT_EQUAL(HAL_BUSY,stream());TEST_ASSERT_EQUAL(0,receives);TEST_ASSERT_EQUAL(1,frees);admission=ERR_OK;terminal=HAL_IO;TEST_ASSERT_EQUAL(HAL_IO,stream());TEST_ASSERT_EQUAL(2,frees);}
static void test_stream_rejects_impossible_completion_length(void)
{oversized=1;TEST_ASSERT_EQUAL(HAL_IO,stream());TEST_ASSERT_EQUAL(1,frees);}
static void test_onewire_does_not_read_failed_or_oversized_completion(void)
{char *args[]={"onewire_reset","0"};admission=HAL_BUSY;TEST_ASSERT_EQUAL(HAL_BUSY,bench_onewire_reset(2,args));TEST_ASSERT_EQUAL(0,receives);TEST_ASSERT_EQUAL(0,rx_calls);admission=ERR_OK;terminal=HAL_IO;TEST_ASSERT_EQUAL(HAL_IO,bench_onewire_reset(2,args));TEST_ASSERT_EQUAL(0,rx_calls);terminal=ERR_OK;pulse_length=65;TEST_ASSERT_EQUAL(HAL_IO,bench_onewire_reset(2,args));TEST_ASSERT_EQUAL(1,rx_calls);}
static void test_onewire_receive_failures_and_exact_capacity(void)
{char *args[]={"onewire_reset","0"};rx_admission=HAL_BUSY;TEST_ASSERT_EQUAL(HAL_BUSY,bench_onewire_reset(2,args));TEST_ASSERT_EQUAL(1,rx_calls);receiving=0;rx_admission=ERR_OK;rx_terminal=HAL_TIMEOUT;TEST_ASSERT_EQUAL(HAL_TIMEOUT,bench_onewire_reset(2,args));receiving=0;rx_terminal=ERR_OK;pulse_length=64;TEST_ASSERT_EQUAL(ERR_OK,bench_onewire_reset(2,args));TEST_ASSERT_EQUAL(3,rx_calls);}
int main(void)
{UNITY_BEGIN();RUN_TEST(test_stream_setup_failure_does_not_acquire_buffer);RUN_TEST(test_repeated_stream_releases_only_after_completion);RUN_TEST(test_stream_start_failure_and_terminal_failure_release_buffer);RUN_TEST(test_stream_rejects_impossible_completion_length);RUN_TEST(test_onewire_does_not_read_failed_or_oversized_completion);RUN_TEST(test_onewire_receive_failures_and_exact_capacity);return UNITY_END();}
