/** Full cooperative firmware + actual platform TCP pump. Test-only process;
 * pairing is provisioned through physical USB Flow, not a second dispatcher.
 * SIM ticks are paced1ms; this proves network/protocol, not real-time timing.
 */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <poll.h>
#include <unistd.h>
#include "entry.h"
#include "hal_storage.h"
#include "flow_channel.h"
#include "message_codec.h"
#include "sim_control.h"
#include "radio_socket.h"
#include "error_codes.h"
static sbb_Frame tx,rx;
static uint8_t input[8192];static unsigned size,at;
static RadioSocket network;
static void tick(void)
{
    sim_advance_us(1000);
    for(unsigned n=0;n<4;n++){sim_step(CONTEXT_SAFETY);sim_step(CONTEXT_RUNTIME);}
    sim_step(CONTEXT_CAN);sim_step(CONTEXT_COMM);sim_step(CONTEXT_SYSTEM);
}
static int usb(void)
{
    uint8_t raw[600],wire[600];uint16_t n,m;
    if(message_codec_encode(&tx,raw,sizeof raw,&n)!=ERR_OK||message_codec_frame(raw,n,wire,sizeof wire,&m)!=ERR_OK)return 0;
    sim_usb_inject(wire,m);
    for(unsigned i=0;i<32;i++){
        sim_step(CONTEXT_COMM);size+=sim_usb_take(input+size,(uint16_t)(sizeof input-size));
        while(at<size){
            unsigned end=at;while(end<size&&input[end])end++;
            if(end==size)break;
            if(end>at&&message_codec_unframe(input+at,(uint16_t)(end-at),raw,sizeof raw,&n)==ERR_OK&&message_codec_decode(raw,n,&rx)==ERR_OK){
                at=end+1;if(rx.request_id==tx.request_id)return 1;
            }else at=end+1;
        }
    }
    return 0;
}
int main(int argc,char **argv)
{
    sim_reset();sim_set_unique_id(0x12345678);
    uint8_t regs[16]={0};regs[4]=0x0a;regs[5]=0x50;regs[8]=6;regs[9]=0x40;
    if(sim_add_i2c_word_device(BUS_I2C_INTERNAL,0x40,regs,sizeof regs)!=ERR_OK)return 1;
    sim_add_backbone_expanders();firmware_start();for(unsigned i=0;i<100;i++)tick();
    tx.request_id=1;tx.which_body=sbb_Frame_hello_tag;tx.body.hello.protocol_version=1;
    if(!usb()||rx.which_body!=sbb_Frame_info_tag)return 2;
    uint64_t uid=rx.body.info.unique_id;
    memset(&tx,0,sizeof tx);tx.request_id=2;tx.which_body=sbb_Frame_radio_control_tag;
    tx.body.radio_control.action=sbb_RadioControl_Action_WIFI_START;
    strcpy(tx.body.radio_control.ssid,"loopback-fixture");strcpy(tx.body.radio_control.password,"temporary-test-code");tx.body.radio_control.port=3333;
    if(!usb()||rx.which_body!=sbb_Frame_radio_control_tag||rx.body.radio_control.error)return 3;
    memset(&tx.body.radio_control,0,sizeof tx.body.radio_control);tx.request_id=3;tx.body.radio_control.action=sbb_RadioControl_Action_PAIR;
    if(!usb()||rx.which_body!=sbb_Frame_radio_control_tag||rx.body.radio_control.error||rx.body.radio_control.pairing_code.size!=16)return 4;
    uint8_t code[16];memcpy(code,rx.body.radio_control.pairing_code.bytes,sizeof code);
    uint32_t operation=sim_radio_operation(RADIO_WIFI);
    if(radio_core_wait(RADIO_WIFI,operation)!=ERR_OK)return 5;
    radio_socket_init(&network);if(radio_socket_start(&network,operation,0,1)!=ERR_OK)return 6;
    if(argc<2||strcmp(argv[1],"usb-owned")){sim_usb_connect(0);sim_step(CONTEXT_COMM);}
    if(argc>1&&!strcmp(argv[1],"erase-fail"))sim_radio_secret_fail_next(0,0,1);
    printf("READY %u %016llx ",network.port,(unsigned long long)uid);
    for(unsigned i=0;i<sizeof code;i++)printf("%02x",code[i]);putchar('\n');fflush(stdout);
    for(unsigned turns=0;turns<30000&&!sim_restart_requested();turns++){
        struct pollfd control={.fd=STDIN_FILENO,.events=POLLIN};
        if(poll(&control,1,0)>0&&(control.revents&(POLLIN|POLLHUP))){
            char line[64];if(!fgets(line,sizeof line,stdin)||!strcmp(line,"QUIT\n"))break;
            if(!strcmp(line,"CUT\n")){
                RadioStatus status;if(hal_radio_link_status(RADIO_WIFI,&status)==ERR_OK&&status.connected)(void)hal_radio_disconnect(RADIO_WIFI,status.generation);
            }
        }
        (void)radio_socket_pump(&network);tick();(void)radio_socket_pump(&network);
        const struct timespec delay={.tv_nsec=1000000};nanosleep(&delay,NULL);
    }
    uint8_t restarted=sim_restart_requested();radio_socket_close(&network);
    if(restarted)sim_restart();
    uint8_t slot=0,trial=0,failed=0;(void)hal_boot_info(&slot,&trial,&failed);
    printf("DONE %u BOOT %u %u\n",restarted,slot,trial);fflush(stdout);sim_reset();return 0;
}
