/** HAL-07 diagnostics: validated input and retained asynchronous capture. */
#include <stdio.h>
#include "bench.h"
#include "bench_number.h"
#include "board.h"
#include "hal_analog.h"
#include "hal_platform_services.h"
#include "hal_pwm_capture.h"

ErrorCode bench_pwm(int argc,char **argv)
{
    uint32_t row,hz,duty,real=0;
    if(argc!=4 || bench_number(argv[1],BOARD_ROW_COUNT-1,&row) ||
       bench_number(argv[2],UINT32_MAX,&hz) || !hz ||
       bench_number(argv[3],1000,&duty))return HAL_INVALID_PARAM;
    ErrorCode err=hal_pwm_start((PinRef){0,(uint8_t)row},hz,(uint16_t)duty,&real);
    if(err==ERR_OK)printf("%lu Hz\n",(unsigned long)real);
    return err;
}
ErrorCode bench_pwm_stop(int argc,char **argv)
{
    uint32_t row;
    if(argc!=2 || bench_number(argv[1],BOARD_ROW_COUNT-1,&row))return HAL_INVALID_PARAM;
    return hal_pwm_stop((PinRef){0,(uint8_t)row});
}

static Edge edges[1024];
static HalQueue *capture_queue;
static uint8_t capture_pending;
static uint16_t capture_serial;
/* A diagnostic deadline does not release the HAL's borrowed buffer. */
static ErrorCode capture_collect(uint32_t wait,uint16_t *length)
{
    HalCompletion c;ErrorCode err=hal_queue_receive(capture_queue,&c,wait);
    if(err!=ERR_OK)return err;
    if(!capture_pending || c.operation_id!=capture_serial)return HAL_IO;
    capture_pending=0;
    if(c.length>1024)return HAL_IO;
    *length=c.length;return c.status;
}
ErrorCode bench_capture(int argc,char **argv)
{
    uint32_t row,ms;uint16_t length=0;
    if(argc!=3 || bench_number(argv[1],BOARD_ROW_COUNT-1,&row) ||
       bench_number(argv[2],UINT32_MAX/1000u,&ms) || !ms)return HAL_INVALID_PARAM;
    if(!capture_queue) {
        ErrorCode err=hal_queue_create(2,sizeof(HalCompletion),&capture_queue);
        if(err!=ERR_OK)return err;
    }
    if(capture_pending) {
        ErrorCode err=capture_collect(0,&length);
        if(capture_pending)return err==HAL_TIMEOUT?HAL_BUSY:err;
        /* A retired previous result is not the result of this new command. */
    }
    ++capture_serial;if(!capture_serial || capture_serial==HAL_OPERATION_TIMER)capture_serial=1;
    ErrorCode err=hal_capture_edges((RowId)row,ms*1000u,edges,1024,
                                    (Completion){capture_queue,capture_serial});
    if(err!=ERR_OK)return err;
    capture_pending=1;
    uint64_t deadline=hal_time_us()+(uint64_t)ms*1000u+1000000u;
    while(capture_pending) {
        uint64_t now=hal_time_us();if(now>=deadline)return IO_TIMEOUT;
        uint32_t wait=(uint32_t)(deadline-now>100000?100000:deadline-now);
        err=capture_collect(wait,&length);
        if(err!=ERR_OK && err!=HAL_TIMEOUT)return err;
        if(!capture_pending) {
            if(err==ERR_OK)printf("%u edges\n",length);
            return err;
        }
    }
    return HAL_IO;
}
ErrorCode bench_ref(int argc,char **argv)
{
    uint32_t mv;
    if(argc!=2 || bench_number(argv[1],3300,&mv))return HAL_INVALID_PARAM;
    return hal_analog_write(SIGNAL_GEN_PWM,(uint16_t)mv);
}
