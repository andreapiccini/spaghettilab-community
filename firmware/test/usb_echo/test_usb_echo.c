/** Actual diagnostic state machine with HAL-boundary effects; no USB physical claim. */
#include <string.h>
#include "unity.h"
#include "usb_echo.h"
#include "hal_comm.h"
#include "hal_platform_services.h"
#include "error_codes.h"
static UsbEvent events[16];static unsigned count,taken,unregistered,sent_calls;
static uint8_t output[10240];static unsigned output_len;
static uint16_t limit;static uint64_t now;
static ErrorCode send_error,receive_error,register_error,create_error;
static uint8_t invalid_accept;static int token;
void setUp(void)
{count=taken=unregistered=sent_calls=output_len=0;limit=17;now=0;send_error=receive_error=register_error=create_error=ERR_OK;invalid_accept=0;}
void tearDown(void){count=taken=0;(void)usb_echo_round();}
ErrorCode hal_queue_create(uint16_t n,uint16_t size,HalQueue **q)
{TEST_ASSERT_EQUAL(16,n);TEST_ASSERT_EQUAL(sizeof(UsbEvent),size);if(create_error)return create_error;*q=(HalQueue *)&token;return ERR_OK;}
ErrorCode hal_usb_set_receiver(HalQueue *q)
{if(!q){++unregistered;return ERR_OK;}TEST_ASSERT_EQUAL_PTR(&token,q);return register_error;}
ErrorCode hal_queue_receive(HalQueue *q,void *out,uint32_t wait)
{TEST_ASSERT_EQUAL_PTR(&token,q);TEST_ASSERT_EQUAL(0,wait);if(receive_error)return receive_error;if(taken==count)return HAL_TIMEOUT;*(UsbEvent *)out=events[taken++];return ERR_OK;}
ErrorCode hal_usb_send(const uint8_t *bytes,uint16_t len,uint16_t *accepted)
{++sent_calls;if(send_error)return send_error;if(invalid_accept){*accepted=len+1;return ERR_OK;}*accepted=len<limit?len:limit;TEST_ASSERT_LESS_OR_EQUAL(sizeof output,output_len+*accepted);memcpy(output+output_len,bytes,*accepted);output_len+=*accepted;return ERR_OK;}
uint64_t hal_time_us(void){return now;}
static void event(uint8_t kind,const uint8_t *data,unsigned len)
{TEST_ASSERT_LESS_THAN(16,count);events[count]=(UsbEvent){.kind=kind,.len=(uint8_t)len};if(data)memcpy(events[count].data,data,len<=64?len:64);++count;}
static void stop(void)
{count=taken=0;event(USB_DISCONNECTED,NULL,0);TEST_ASSERT_EQUAL(HAL_IO,usb_echo_round());}
static void test_setup_errors_can_be_retried(void)
{create_error=SYS_OUT_OF_MEMORY;TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY,usb_echo_start());create_error=ERR_OK;register_error=HAL_IO;TEST_ASSERT_EQUAL(HAL_IO,usb_echo_start());register_error=ERR_OK;TEST_ASSERT_EQUAL(ERR_OK,usb_echo_start());TEST_ASSERT_EQUAL(HAL_BUSY,usb_echo_start());stop();}
static void test_ten_kib_exact_with_partial_and_zero_writes(void)
{uint8_t input[10240];for(unsigned i=0;i<sizeof input;++i)input[i]=(uint8_t)(i*31);TEST_ASSERT_EQUAL(ERR_OK,usb_echo_start());event(USB_CONNECTED,NULL,0);TEST_ASSERT_EQUAL(ERR_OK,usb_echo_round());
 for(unsigned at=0;at<sizeof input;at+=256){count=taken=0;for(unsigned n=0;n<4;++n)event(USB_DATA,input+at+n*64,64);limit=0;TEST_ASSERT_EQUAL(ERR_OK,usb_echo_round());TEST_ASSERT_EQUAL(at,output_len);limit=17;for(unsigned n=0;n<16;++n)TEST_ASSERT_EQUAL(ERR_OK,usb_echo_round());TEST_ASSERT_EQUAL(at+256,output_len);}
 TEST_ASSERT_EQUAL_MEMORY(input,output,sizeof input);stop();}
static void test_disconnect_retires_pending_bytes_without_replay(void)
{uint8_t data[64]={1};TEST_ASSERT_EQUAL(ERR_OK,usb_echo_start());event(USB_DATA,data,64);limit=3;TEST_ASSERT_EQUAL(ERR_OK,usb_echo_round());TEST_ASSERT_EQUAL(3,output_len);count=taken=0;event(USB_DISCONNECTED,NULL,0);event(USB_CONNECTED,NULL,0);TEST_ASSERT_EQUAL(HAL_IO,usb_echo_round());TEST_ASSERT_EQUAL(HAL_IO,usb_echo_round());TEST_ASSERT_EQUAL(3,output_len);TEST_ASSERT_EQUAL(1,unregistered);}
static void test_overflow_and_bad_lengths_retire_before_send(void)
{uint8_t data[64]={0};TEST_ASSERT_EQUAL(ERR_OK,usb_echo_start());for(unsigned n=0;n<5;++n)event(USB_DATA,data,64);TEST_ASSERT_EQUAL(HAL_QUEUE_FULL,usb_echo_round());TEST_ASSERT_EQUAL(0,sent_calls);count=taken=0;TEST_ASSERT_EQUAL(ERR_OK,usb_echo_start());event(USB_DATA,data,65);TEST_ASSERT_EQUAL(HAL_IO,usb_echo_round());}
static void test_stall_and_send_errors_retire(void)
{uint8_t data[4]={1};TEST_ASSERT_EQUAL(ERR_OK,usb_echo_start());event(USB_DATA,data,4);limit=0;TEST_ASSERT_EQUAL(ERR_OK,usb_echo_round());now=2000000;TEST_ASSERT_EQUAL(HAL_TIMEOUT,usb_echo_round());count=taken=0;TEST_ASSERT_EQUAL(ERR_OK,usb_echo_start());event(USB_DATA,data,4);send_error=HAL_IO;TEST_ASSERT_EQUAL(HAL_IO,usb_echo_round());}
static void test_queue_errors_and_invalid_driver_acceptance_retire(void)
{uint8_t data[4]={1};TEST_ASSERT_EQUAL(ERR_OK,usb_echo_start());receive_error=HAL_IO;TEST_ASSERT_EQUAL(HAL_IO,usb_echo_round());receive_error=ERR_OK;TEST_ASSERT_EQUAL(ERR_OK,usb_echo_start());event(USB_DATA,data,4);invalid_accept=1;TEST_ASSERT_EQUAL(HAL_IO,usb_echo_round());TEST_ASSERT_EQUAL(0,output_len);}
int main(void)
{UNITY_BEGIN();RUN_TEST(test_setup_errors_can_be_retried);RUN_TEST(test_ten_kib_exact_with_partial_and_zero_writes);RUN_TEST(test_disconnect_retires_pending_bytes_without_replay);RUN_TEST(test_overflow_and_bad_lengths_retire_before_send);RUN_TEST(test_stall_and_send_errors_retire);RUN_TEST(test_queue_errors_and_invalid_driver_acceptance_retire);return UNITY_END();}
