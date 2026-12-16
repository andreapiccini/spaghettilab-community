/** FW-02: actual reset/trial/rollback, startup readiness and Flow outcomes. */
#include <string.h>
#include <stdio.h>
#include "unity.h"
#include "test_support.h"
#include "entry.h"
#include "firmware_update.h"
#include "flow_channel.h"
#include "hal_storage.h"
#include "hal_system.h"
#include "hal_platform_services.h"
#include "internal_bus.h"
#include "mode_manager.h"
#include "sim_control.h"
#include "message_codec.h"
#include "error_codes.h"
#include "diagnostics.h"
static uint8_t power_regs[16],input[8192];static unsigned input_len,request_id,successes,failures,infos;
static void info(uint8_t wanted_slot,uint8_t wanted_trial,uint8_t wanted_failed)
{
    uint8_t slot,trial,failed;TEST_ASSERT_EQUAL(ERR_OK,hal_boot_info(&slot,&trial,&failed));
    TEST_ASSERT_EQUAL(wanted_slot,slot);TEST_ASSERT_EQUAL(wanted_trial,trial);TEST_ASSERT_EQUAL(wanted_failed,failed);
}
static void start(void)
{
    memset(power_regs,0,sizeof power_regs);power_regs[4]=0x0a;power_regs[5]=0x50;power_regs[8]=6;power_regs[9]=0x40;
    TEST_ASSERT_EQUAL(ERR_OK,sim_add_i2c_word_device(BUS_I2C_INTERNAL,0x40,power_regs,sizeof power_regs));
    sim_add_backbone_expanders();firmware_start();
}
static void read_output(void)
{
    input_len+=sim_usb_take(input+input_len,sizeof input-input_len);unsigned at=0;
    while(at<input_len) {
        unsigned end=at;while(end<input_len&&input[end])end++;
        if(end==input_len)break;
        if(end>at) {
            uint8_t raw[600];uint16_t size;sbb_Frame reply;
            TEST_ASSERT_EQUAL(ERR_OK,message_codec_unframe(input+at,end-at,raw,sizeof raw,&size));
            TEST_ASSERT_EQUAL(ERR_OK,message_codec_decode(raw,size,&reply));
            if(reply.which_body==sbb_Frame_info_tag)infos++;
            if(!reply.request_id&&reply.which_body==sbb_Frame_result_tag){TEST_ASSERT_TRUE(reply.body.result.ok);successes++;}
            if(!reply.request_id&&reply.which_body==sbb_Frame_error_tag){TEST_ASSERT_EQUAL(FW_BOOT_FAILED,reply.body.error.code);failures++;}
        }
        at=end+1;
    }
    memmove(input,input+at,input_len-at);input_len-=at;
}
static void pump(void){for(unsigned n=0;n<12;n++)sim_step(CONTEXT_COMM);read_output();}
static void send(uint16_t kind)
{
    sbb_Frame request=sbb_Frame_init_zero;request.which_body=kind;request.request_id=++request_id;
    if(kind==sbb_Frame_hello_tag)request.body.hello.protocol_version=1;
    uint8_t raw[600],wire[620];uint16_t size,framed;
    TEST_ASSERT_EQUAL(ERR_OK,message_codec_encode(&request,raw,sizeof raw,&size));
    TEST_ASSERT_EQUAL(ERR_OK,message_codec_frame(raw,size,wire,sizeof wire,&framed));
    /* A fresh logical client has no partial decoder prefix from its old
     * session. Flow supplies a delimiter when it cancels partial TX. */
    if(kind==sbb_Frame_hello_tag)input_len=0;
    sim_usb_inject(wire,framed);pump();
}
static void drive(unsigned us)
{
    for(unsigned t=0;t<us;t+=1000) {
        sim_advance_us(1000);for(unsigned n=0;n<4;n++){sim_step(CONTEXT_SAFETY);sim_step(CONTEXT_RUNTIME);}
        sim_step(CONTEXT_CAN);sim_step(CONTEXT_SYSTEM);pump();
    }
}
static void select_and_boot_trial(void)
{
    TEST_ASSERT_EQUAL(ERR_OK,hal_boot_slot(1,1));info(0,0,0);sim_restart();info(1,1,0);
}
void setUp(void)
{test_reset_all();input_len=request_id=successes=failures=infos=0;}
void tearDown(void){}
static void test_zero_trial_hint_does_not_confirm_a_new_image(void)
{
    TEST_ASSERT_EQUAL(ERR_OK,hal_boot_slot(1,0));info(0,0,0);
    sim_restart();info(1,1,0);sim_restart();info(0,0,1);
}
static void test_switch_back_to_previously_confirmed_image_still_requires_confirmation(void)
{
    select_and_boot_trial();TEST_ASSERT_EQUAL(ERR_OK,hal_boot_confirm());info(1,0,0);
    TEST_ASSERT_EQUAL(ERR_OK,hal_boot_slot(0,0));info(1,0,0);
    sim_restart();info(0,1,0);sim_restart();info(1,0,1);
}
static void test_trial_is_not_failed_until_its_second_unconfirmed_reset(void)
{
    select_and_boot_trial();sim_restart();info(0,0,1);sim_restart();info(0,0,1);
}
static void test_complete_startup_confirms_without_usb_then_reports_once(void)
{
    select_and_boot_trial();start();info(1,1,0);
    drive(100000);info(1,0,0);TEST_ASSERT_EQUAL(0,successes);
    send(sbb_Frame_hello_tag);TEST_ASSERT_EQUAL(1,infos);TEST_ASSERT_EQUAL(1,successes);TEST_ASSERT_EQUAL(0,failures);
    send(sbb_Frame_hello_tag);TEST_ASSERT_EQUAL(2,infos);TEST_ASSERT_EQUAL(1,successes);
    sim_restart();input_len=0;start();drive(100000);info(1,0,0);
    send(sbb_Frame_hello_tag);TEST_ASSERT_EQUAL(1,successes);TEST_ASSERT_EQUAL(0,failures);
}
static void test_stalled_trial_deadline_requests_restart_and_rollback_reports_failure(void)
{
    select_and_boot_trial();TEST_ASSERT_EQUAL(ERR_OK,hal_boot_guard_start(30000));
    sim_advance_us(29999999);TEST_ASSERT_FALSE(sim_restart_requested());
    TEST_ASSERT_EQUAL(ERR_OK,hal_boot_guard_start(30000)); /* must not extend */
    sim_advance_us(1);TEST_ASSERT_TRUE(sim_restart_requested());info(1,1,0);
    sim_restart();info(0,0,1);start();drive(100000);
    TEST_ASSERT_EQUAL(0,failures);send(sbb_Frame_hello_tag);
    TEST_ASSERT_EQUAL(1,failures);TEST_ASSERT_EQUAL(0,successes);
    send(sbb_Frame_hello_tag);TEST_ASSERT_EQUAL(1,failures);
}
static void test_confirmation_requires_startup_ready_and_rejects_late_trial(void)
{
    select_and_boot_trial();TEST_ASSERT_EQUAL(ERR_OK,diagnostics_init(0));
    TEST_ASSERT_EQUAL(ERR_OK,internal_bus_init());TEST_ASSERT_EQUAL(ERR_OK,flow_channel_init(NULL));
    TEST_ASSERT_EQUAL(ERR_OK,firmware_update_init());
    TEST_ASSERT_EQUAL(HAL_BUSY,firmware_update_confirm());info(1,1,0);
    sim_advance_us(30000001);firmware_update_startup_ready();
    TEST_ASSERT_EQUAL(FW_BOOT_FAILED,firmware_update_confirm());info(1,1,0);
    sim_restart();info(0,0,1);
}
static void test_confirmation_before_deadline_cancels_independent_guard(void)
{
    select_and_boot_trial();TEST_ASSERT_EQUAL(ERR_OK,health_supervisor_init());
    TEST_ASSERT_EQUAL(ERR_OK,diagnostics_init(0));
    TEST_ASSERT_EQUAL(ERR_OK,internal_bus_init());TEST_ASSERT_EQUAL(ERR_OK,flow_channel_init(NULL));
    TEST_ASSERT_EQUAL(ERR_OK,firmware_update_init());firmware_update_startup_ready();
    TEST_ASSERT_EQUAL(ERR_OK,hal_boot_guard_start(30000));
    sim_advance_us(29999999);
    for(unsigned part=0;part<PART_COUNT;part++)firmware_update_part_ready((PartId)part);
    TEST_ASSERT_EQUAL(ERR_OK,health_supervisor_round());
    TEST_ASSERT_EQUAL(ERR_OK,firmware_update_confirm());info(1,0,0);
    sim_advance_us(1000000);TEST_ASSERT_FALSE(sim_restart_requested());sim_restart();info(1,0,0);
}
static void test_created_but_unrun_context_cannot_confirm_trial(void)
{
    select_and_boot_trial();start();
    sim_context_pause(CONTEXT_CAN,1);drive(200000);info(1,1,0);
    sim_context_pause(CONTEXT_CAN,0);drive(100000);info(1,0,0);
}
static void test_failed_hardware_startup_cannot_confirm_trial(void)
{
    select_and_boot_trial();sim_override_gate_readback(2,GATES_VCC,1);start();drive(100000);
    BoardMode mode;TEST_ASSERT_EQUAL(ERR_OK,mode_manager_current(&mode));TEST_ASSERT_EQUAL(BOARD_MODE_RECOVERY,mode);
    info(1,1,0);sim_advance_us(30000000);TEST_ASSERT_TRUE(sim_restart_requested());
    sim_restart();info(0,0,1);
}
static void test_notice_survives_blocked_usb_eviction_and_session_loss(void)
{
    select_and_boot_trial();start();drive(100000);info(1,0,0);
    sim_usb_set_send_limit(0);send(sbb_Frame_hello_tag);
    for(unsigned n=0;n<96;n++)send(sbb_Frame_ping_tag);
    TEST_ASSERT_EQUAL(0,successes);
    uint8_t pending_notice,delivered_notice;
    TEST_ASSERT_EQUAL(ERR_OK,flow_channel_boot_notice_state(flow_channel_epoch(),&pending_notice,&delivered_notice));
    TEST_ASSERT_FALSE(pending_notice);TEST_ASSERT_FALSE(delivered_notice); /* higher-priority replies evicted it */
    sim_usb_connect(0);pump();
    sim_usb_connect(1);pump();send(sbb_Frame_hello_tag);
    sim_usb_set_send_limit(1);drive(100000);TEST_ASSERT_EQUAL(1,successes);
    send(sbb_Frame_hello_tag);drive(100000);TEST_ASSERT_EQUAL(1,successes);TEST_ASSERT_EQUAL(0,failures);
}
static void test_delivered_notice_is_not_repeated_by_immediate_new_hello(void)
{
    select_and_boot_trial();start();drive(100000);sim_usb_set_send_limit(0);send(sbb_Frame_hello_tag);
    sim_usb_set_send_limit(65535);TEST_ASSERT_EQUAL(ERR_OK,flow_channel_round());
    /* Reset before the producer's next round observes delivery. */
    send(sbb_Frame_hello_tag);TEST_ASSERT_EQUAL(1,successes);
}
static void test_normal_boot_does_not_arm_trial_guard_or_emit_outcome(void)
{
    TEST_ASSERT_EQUAL(ERR_OK,hal_boot_guard_start(30000));sim_advance_us(31000000);
    TEST_ASSERT_FALSE(sim_restart_requested());sim_restart();start();drive(100000);send(sbb_Frame_hello_tag);
    TEST_ASSERT_EQUAL(0,successes);TEST_ASSERT_EQUAL(0,failures);info(0,0,0);
}
int main(void)
{
    setvbuf(stdout,NULL,_IONBF,0);
    UNITY_BEGIN();RUN_TEST(test_zero_trial_hint_does_not_confirm_a_new_image);RUN_TEST(test_switch_back_to_previously_confirmed_image_still_requires_confirmation);RUN_TEST(test_trial_is_not_failed_until_its_second_unconfirmed_reset);
    RUN_TEST(test_complete_startup_confirms_without_usb_then_reports_once);
    RUN_TEST(test_stalled_trial_deadline_requests_restart_and_rollback_reports_failure);
    RUN_TEST(test_confirmation_requires_startup_ready_and_rejects_late_trial);
    RUN_TEST(test_confirmation_before_deadline_cancels_independent_guard);
    RUN_TEST(test_created_but_unrun_context_cannot_confirm_trial);
    RUN_TEST(test_failed_hardware_startup_cannot_confirm_trial);
    RUN_TEST(test_notice_survives_blocked_usb_eviction_and_session_loss);
    RUN_TEST(test_delivered_notice_is_not_repeated_by_immediate_new_hello);
    RUN_TEST(test_normal_boot_does_not_arm_trial_guard_or_emit_outcome);return UNITY_END();
}
