/** SYS-02: native startup workers, no Runtime, real Comm/Safety/System threads. */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "entry.h"
#include "mode_manager.h"
#include "message_codec.h"
#include "sim_control.h"
#include "error_codes.h"
static sbb_Frame tx,rx;
static uint8_t bytes[8192];static unsigned size;static uint32_t ids,wanted;
static void delay_us(unsigned us) {struct timespec t={0,(long)us*1000};nanosleep(&t,NULL);}
static int exchange(unsigned tag)
{
    uint8_t raw[600],wire[600];uint16_t len,n;tx.request_id=wanted=++ids;
    if(message_codec_encode(&tx,raw,sizeof raw,&len) || message_codec_frame(raw,len,wire,sizeof wire,&n))return 0;
    sim_usb_inject(wire,n);uint64_t deadline=hal_time_us()+1000000;
    while(hal_time_us()<deadline) {
        size+=sim_usb_take(bytes+size,sizeof bytes-size);unsigned at=0;
        while(at<size) {
            unsigned end=at;while(end<size && bytes[end])++end;if(end==size)break;
            if(message_codec_unframe(bytes+at,(uint16_t)(end-at),raw,sizeof raw,&len) || message_codec_decode(raw,len,&rx))return 0;
            at=end+1;
            if(rx.request_id==wanted) {memmove(bytes,bytes+at,size-at);size-=at;return rx.which_body==tag;}
        }
        memmove(bytes,bytes+at,size-at);size-=at;delay_us(100);
    }
    return 0;
}
static int fail(int stage)
{
    fprintf(stderr,"startup recovery stage %d: wanted=%u tag=%u\n",stage,wanted,rx.which_body);sim_reset();return stage;
}
int main(void)
{
    sim_reset();uint8_t power[16]={0},expanders[2][8]={{0}};
    power[4]=0x0a;power[5]=0x50;power[8]=6;power[9]=0x40;
    sim_add_i2c_word_device(BUS_I2C_INTERNAL,0x40,power,sizeof power);
    sim_add_i2c_device(BUS_I2C_INTERNAL,0x20,expanders[0],8);sim_add_i2c_device(BUS_I2C_INTERNAL,0x21,expanders[1],8);
    /* 0x22 is intentionally absent. */
    firmware_start();BoardMode mode;
    if(mode_manager_current(&mode)!=ERR_OK || mode!=BOARD_MODE_RECOVERY)return fail(1);
    if(sim_context_created(CONTEXT_RUNTIME) || sim_context_created(CONTEXT_CAN) || !sim_context_created(CONTEXT_SAFETY) || !sim_context_created(CONTEXT_COMM) || !sim_context_created(CONTEXT_SYSTEM))return fail(2);
    tx.which_body=sbb_Frame_hello_tag;tx.body.hello.protocol_version=1;if(!exchange(sbb_Frame_info_tag))return fail(3);
    memset(&tx,0,sizeof tx);tx.which_body=sbb_Frame_status_tag;if(!exchange(sbb_Frame_status_tag) || rx.body.status.board_mode!=BOARD_MODE_RECOVERY)return fail(4);
    memset(&tx,0,sizeof tx);tx.which_body=sbb_Frame_capture_tag;if(!exchange(sbb_Frame_result_tag) || rx.body.result.error!=PRG_STATE_NOT_ALLOWED)return fail(5);
    delay_us(100000);uint8_t colors[16][3];sim_get_leds(colors);
    for(unsigned row=0;row<16;++row)if(!colors[row][0] || colors[row][1] || colors[row][2])return fail(6);
    if(sim_get_signal(SIGNAL_VPORT_EN))return fail(7);
    sim_reset();puts("Threaded recovery keeps USB/Safety/LEDs active with no Runtime/CAN");return 0;
}
