/** SYS-01: independent canonical matrix, deferred boot and safe-mode latch. */
#include <string.h>
#include "unity.h"
#include "test_support.h"
#include "mode_manager.h"
#include "../../app/mode_manager/mode_manager_private.h"
#include "program_manager.h"
#include "flow_channel.h"
#include "message_codec.h"
#include "settings.h"
#include "led_manager.h"
#include "internal_bus.h"
#include "diagnostics.h"
#include "system_tables.h"
#include "sim_control.h"
#include "hal_radio.h"
#include "error_codes.h"
#include "health_supervisor.h"
static ProgramExecution execution;
static ProgramStartGuard guard;
static uint8_t (*run_guard)(void);
static ErrorCode boot_result,led_result;
static unsigned boot_calls;
static BoardMode shown;
ErrorCode mode_manager_hardware_init(void) {return ERR_OK;}
ErrorCode mode_manager_hardware_check(uint8_t *failed) {*failed=0;return ERR_OK;}
ErrorCode program_manager_execution(ProgramExecution *snapshot) {*snapshot=execution;return ERR_OK;}
uint8_t program_manager_reconfiguring(void) {return 0;}
ErrorCode program_manager_update_begin(void){return PRG_STATE_NOT_ALLOWED;}
ErrorCode program_manager_update_poll(void){return PRG_STATE_NOT_ALLOWED;}
ErrorCode program_manager_update_end(void){return PRG_STATE_NOT_ALLOWED;}
ErrorCode program_manager_boot(void) {++boot_calls;return boot_result;}
ErrorCode program_manager_boot_stopped(void) {return boot_result;}
ErrorCode program_manager_boot_stopped_poll(void) {return boot_result;}
void program_manager_set_start_guard(ProgramStartGuard callback) {guard=callback;}
void scheduler_set_run_guard(uint8_t (*callback)(void)) {run_guard=callback;}
ErrorCode led_manager_show_mode(BoardMode mode,uint8_t percent) {(void)percent;shown=mode;return led_result;}
static BoardMode mode(void) {BoardMode value;TEST_ASSERT_EQUAL(ERR_OK,mode_manager_current(&value));return value;}
void setUp(void)
{
    test_reset_all();diagnostics_init(0);internal_bus_init();memset(&execution,0,sizeof execution);
    boot_result=led_result=ERR_OK;boot_calls=0;shown=BOARD_MODE_BOOT;guard=NULL;
    TEST_ASSERT_EQUAL(ERR_OK,flow_channel_init(NULL));
    TEST_ASSERT_EQUAL(ERR_OK,mode_manager_init());
}
void tearDown(void) {}
static void snapshot_for(BoardMode target)
{
    execution.loaded=target==BOARD_MODE_NORMAL || target==BOARD_MODE_STANDBY;
    execution.executing=target==BOARD_MODE_NORMAL;execution.busy=0;
}
static void reach(BoardMode source)
{
    if(source==BOARD_MODE_BOOT)return;
    if(source==BOARD_MODE_STANDBY) {
        snapshot_for(BOARD_MODE_NORMAL);TEST_ASSERT_EQUAL(ERR_OK,mode_manager_request(BOARD_MODE_NORMAL));
    } else if(source==BOARD_MODE_UPDATING) {
        snapshot_for(BOARD_MODE_IDLE);TEST_ASSERT_EQUAL(ERR_OK,mode_manager_request(BOARD_MODE_IDLE));
    }
    snapshot_for(source);TEST_ASSERT_EQUAL(ERR_OK,mode_manager_request(source));
}
static void test_all_canonical_transitions_and_self_loops(void)
{
    /* rows BOOT IDLE NORMAL STANDBY SAFE RECOVERY UPDATING, same for columns */
    const char *permitted[]={"0110110","0010001","1101101","0110000","0101000","0000000","1000000"};
    for(unsigned from=0;from<7;++from)for(unsigned to=0;to<7;++to) {
        setUp();reach((BoardMode)from);snapshot_for((BoardMode)to);
        ErrorCode expected=permitted[from][to]=='1'?ERR_OK:PRG_STATE_NOT_ALLOWED;
        TEST_ASSERT_EQUAL(expected,mode_manager_request((BoardMode)to));
        TEST_ASSERT_EQUAL(expected==ERR_OK?to:from,mode());
    }
}
static void test_empty_boot_publishes_idle_and_logs_transition(void)
{
    TEST_ASSERT_FALSE(run_guard());TEST_ASSERT_EQUAL(ERR_OK,mode_manager_boot());TEST_ASSERT_EQUAL(1,boot_calls);TEST_ASSERT_EQUAL(BOARD_MODE_IDLE,mode());TEST_ASSERT_EQUAL(BOARD_MODE_IDLE,shown);
    uint8_t bytes[8],len;uint64_t when;Quality quality;
    TEST_ASSERT_EQUAL(ERR_OK,internal_bus_read(TOPIC_BOARD_MODE,bytes,&len,&when,&quality));TEST_ASSERT_EQUAL(4,len);TEST_ASSERT_EQUAL(BOARD_MODE_IDLE,bytes[0]);
    LogRecord log[4];uint16_t count;uint32_t next;diagnostics_read(0,log,4,&count,&next);
    TEST_ASSERT_EQUAL(1,count);TEST_ASSERT_EQUAL(LOG_MSG_MODE_CHANGED,log[0].message_id);TEST_ASSERT_EQUAL(BOARD_MODE_BOOT,log[0].arg0);TEST_ASSERT_EQUAL(BOARD_MODE_IDLE,log[0].arg1);
}
static void test_queued_boot_is_not_a_running_program(void)
{
    execution.busy=1;execution.state=PACKAGE_VERIFYING;
    TEST_ASSERT_EQUAL(ERR_OK,mode_manager_boot());TEST_ASSERT_EQUAL(BOARD_MODE_BOOT,mode());
    mode_manager_round();TEST_ASSERT_EQUAL(BOARD_MODE_BOOT,mode());
    execution.busy=0;execution.loaded=execution.executing=1;execution.state=PACKAGE_ACTIVE;mode_manager_round();TEST_ASSERT_EQUAL(BOARD_MODE_NORMAL,mode());TEST_ASSERT_TRUE(run_guard());
}
static void test_safe_flag_consumed_and_cannot_exit_by_polling(void)
{
    uint8_t safe=1;TEST_ASSERT_EQUAL(ERR_OK,settings_write(SETTING_NEXT_BOOT_SAFE,&safe,1,LOG_SOURCE_SYSTEM));
    TEST_ASSERT_EQUAL(ERR_OK,mode_manager_boot());TEST_ASSERT_EQUAL(0,boot_calls);TEST_ASSERT_EQUAL(BOARD_MODE_SAFE,mode());TEST_ASSERT_EQUAL(PRG_STATE_NOT_ALLOWED,guard());
    uint16_t n;settings_read(SETTING_NEXT_BOOT_SAFE,&safe,1,&n);TEST_ASSERT_EQUAL(0,safe);
    mode_manager_round();TEST_ASSERT_EQUAL(BOARD_MODE_SAFE,mode());
    execution.delete_epoch=1;mode_manager_round();TEST_ASSERT_EQUAL(BOARD_MODE_IDLE,mode());TEST_ASSERT_EQUAL(ERR_OK,guard());
}
static void test_failed_flag_clear_stays_safe(void)
{
    uint8_t safe=1;settings_write(SETTING_NEXT_BOOT_SAFE,&safe,1,LOG_SOURCE_SYSTEM);sim_storage_fail_next(0,0,1);
    TEST_ASSERT_EQUAL(ERR_OK,mode_manager_boot());TEST_ASSERT_EQUAL(BOARD_MODE_SAFE,mode());TEST_ASSERT_EQUAL(0,boot_calls);
    uint16_t size;settings_read(SETTING_NEXT_BOOT_SAFE,&safe,1,&size);TEST_ASSERT_EQUAL(1,safe);
}
static void test_cannot_relabel_running_program_as_safe_or_updating(void)
{
    reach(BOARD_MODE_NORMAL);TEST_ASSERT_EQUAL(HAL_BUSY,mode_manager_request(BOARD_MODE_SAFE));
    TEST_ASSERT_EQUAL(HAL_BUSY,mode_manager_request(BOARD_MODE_UPDATING));TEST_ASSERT_EQUAL(BOARD_MODE_NORMAL,mode());
    execution.executing=0;execution.loaded=0;TEST_ASSERT_EQUAL(ERR_OK,mode_manager_request(BOARD_MODE_SAFE));
}
static void test_led_failure_does_not_commit_transition_and_periodic_mode_is_fresh(void)
{
    led_result=HAL_IO;TEST_ASSERT_EQUAL(HAL_IO,mode_manager_request(BOARD_MODE_IDLE));TEST_ASSERT_EQUAL(BOARD_MODE_BOOT,mode());
    led_result=ERR_OK;TEST_ASSERT_EQUAL(ERR_OK,mode_manager_boot_local());TEST_ASSERT_EQUAL(0,boot_calls);
    sim_advance_us(1000000);mode_manager_round();uint8_t bytes[8],len;uint64_t when;Quality quality;
    internal_bus_read(TOPIC_BOARD_MODE,bytes,&len,&when,&quality);TEST_ASSERT_EQUAL(hal_time_us(),when);TEST_ASSERT_EQUAL(QUALITY_GOOD,quality);
}
static void test_running_trial_enters_normal_before_commit(void)
{
    TEST_ASSERT_EQUAL(ERR_OK,mode_manager_boot_local());execution.loaded=execution.executing=execution.busy=1;execution.state=PACKAGE_TRIAL;
    TEST_ASSERT_EQUAL(ERR_OK,mode_manager_round());TEST_ASSERT_EQUAL(BOARD_MODE_NORMAL,mode());TEST_ASSERT_TRUE(run_guard());
}
static uint8_t persisted_crashes(void)
{
    uint8_t value;uint16_t size;TEST_ASSERT_EQUAL(ERR_OK,settings_read(SETTING_CRASH_COUNT,&value,1,&size));return value;
}
static void test_crashes_clear_only_after_sixty_continuous_normal_seconds(void)
{
    uint8_t count=2;settings_write(SETTING_CRASH_COUNT,&count,1,LOG_SOURCE_SYSTEM);
    TEST_ASSERT_EQUAL(ERR_OK,mode_manager_boot_local());snapshot_for(BOARD_MODE_NORMAL);
    TEST_ASSERT_EQUAL(ERR_OK,mode_manager_request(BOARD_MODE_NORMAL));
    sim_advance_us(59000000);mode_manager_round();TEST_ASSERT_EQUAL(2,persisted_crashes());
    execution.executing=0;mode_manager_round();TEST_ASSERT_EQUAL(BOARD_MODE_STANDBY,mode());
    sim_advance_us(10000000);mode_manager_round();TEST_ASSERT_EQUAL(2,persisted_crashes());
    execution.executing=1;mode_manager_round();TEST_ASSERT_EQUAL(BOARD_MODE_NORMAL,mode());
    sim_advance_us(59999999);mode_manager_round();TEST_ASSERT_EQUAL(2,persisted_crashes());
    sim_advance_us(1);mode_manager_round();TEST_ASSERT_EQUAL(0,persisted_crashes());
}
static void test_failed_increment_stays_safe_and_failed_clear_retries(void)
{
    sim_set_reset_reason(RESET_CRASH);sim_storage_fail_next(0,0,1);
    TEST_ASSERT_EQUAL(ERR_OK,mode_manager_boot());TEST_ASSERT_EQUAL(BOARD_MODE_SAFE,mode());TEST_ASSERT_EQUAL(0,boot_calls);
    setUp();uint8_t count=2;settings_write(SETTING_CRASH_COUNT,&count,1,LOG_SOURCE_SYSTEM);
    mode_manager_boot_local();snapshot_for(BOARD_MODE_NORMAL);mode_manager_request(BOARD_MODE_NORMAL);
    sim_advance_us(60000000);sim_storage_fail_next(0,0,1);
    TEST_ASSERT_EQUAL(HAL_IO,mode_manager_round());TEST_ASSERT_EQUAL(2,persisted_crashes());
    sim_advance_us(999999);mode_manager_round();TEST_ASSERT_EQUAL(2,persisted_crashes());
    sim_advance_us(1);mode_manager_round();TEST_ASSERT_EQUAL(0,persisted_crashes());
}
static void test_delete_cannot_auto_exit_repeated_crash_safe_mode(void)
{
    uint8_t count=3;settings_write(SETTING_CRASH_COUNT,&count,1,LOG_SOURCE_SYSTEM);
    TEST_ASSERT_EQUAL(ERR_OK,mode_manager_boot());TEST_ASSERT_EQUAL(BOARD_MODE_SAFE,mode());
    execution.delete_epoch=1;execution.state=PACKAGE_EMPTY;mode_manager_round();
    TEST_ASSERT_EQUAL(BOARD_MODE_SAFE,mode());TEST_ASSERT_EQUAL(3,persisted_crashes());
}
static sbb_Frame radio_request_frame,radio_reply_frame;
static void exchange_mode_frame(void)
{
    uint8_t raw[600],wire[600];uint16_t size,framed;
    TEST_ASSERT_EQUAL(ERR_OK,message_codec_encode(&radio_request_frame,raw,sizeof raw,&size));
    TEST_ASSERT_EQUAL(ERR_OK,message_codec_frame(raw,size,wire,sizeof wire,&framed));
    for(unsigned at=0;at<framed;){UsbEvent e={.kind=USB_DATA};unsigned n=framed-at;if(n>sizeof e.data)n=sizeof e.data;
        e.len=(uint8_t)n;memcpy(e.data,wire+at,n);TEST_ASSERT_EQUAL(ERR_OK,flow_channel_on_usb(&e));at+=n;}
    TEST_ASSERT_EQUAL(ERR_OK,flow_channel_round());unsigned total=sim_usb_take(wire,sizeof wire),at=0;
    while(at<total){unsigned end=at;while(end<total&&wire[end])end++;
        TEST_ASSERT_LESS_THAN(total,end);TEST_ASSERT_EQUAL(ERR_OK,message_codec_unframe(wire+at,(uint16_t)(end-at),raw,sizeof raw,&size));
        TEST_ASSERT_EQUAL(ERR_OK,message_codec_decode(raw,size,&radio_reply_frame));at=end+1;
        if(radio_reply_frame.request_id==radio_request_frame.request_id)return;
    }
    TEST_FAIL_MESSAGE("No matching mode-guarded radio reply");
}
static void test_recovery_allows_radio_status_stop_revoke_but_no_enable_or_pair(void)
{
    reach(BOARD_MODE_RECOVERY);memset(&radio_request_frame,0,sizeof radio_request_frame);
    radio_request_frame.request_id=1;radio_request_frame.which_body=sbb_Frame_hello_tag;radio_request_frame.body.hello.protocol_version=1;exchange_mode_frame();
    const sbb_RadioControl_Action actions[]={sbb_RadioControl_Action_STATUS,sbb_RadioControl_Action_STOP,sbb_RadioControl_Action_REVOKE,
        sbb_RadioControl_Action_WIFI_START,sbb_RadioControl_Action_BLE_START,sbb_RadioControl_Action_PAIR};
    for(unsigned i=0;i<sizeof actions/sizeof actions[0];i++){
        memset(&radio_request_frame,0,sizeof radio_request_frame);radio_request_frame.request_id=i+2;
        radio_request_frame.which_body=sbb_Frame_radio_control_tag;radio_request_frame.body.radio_control.action=actions[i];
        if(actions[i]==sbb_RadioControl_Action_WIFI_START){strcpy(radio_request_frame.body.radio_control.ssid,"test");strcpy(radio_request_frame.body.radio_control.password,"temporary-test-code");radio_request_frame.body.radio_control.port=3333;}
        exchange_mode_frame();
        if(i<3){TEST_ASSERT_EQUAL(sbb_Frame_radio_control_tag,radio_reply_frame.which_body);TEST_ASSERT_EQUAL(ERR_OK,radio_reply_frame.body.radio_control.error);}
        else {TEST_ASSERT_EQUAL(sbb_Frame_result_tag,radio_reply_frame.which_body);TEST_ASSERT_EQUAL(PRG_STATE_NOT_ALLOWED,radio_reply_frame.body.result.error);}
        uint8_t on;TEST_ASSERT_EQUAL(ERR_OK,hal_radio_status(&on));TEST_ASSERT_FALSE(on);
    }
}

static unsigned guarded_dispatches;
static void must_remain_blocked(FlowChannel channel,const sbb_Frame *request)
{(void)channel;(void)request;++guarded_dispatches;}
static void test_health_stop_still_blocks_start_execution_and_unsafe_flow_requests(void)
{
    TEST_ASSERT_EQUAL(ERR_OK,health_supervisor_init());reach(BOARD_MODE_NORMAL);
    TEST_ASSERT_EQUAL(ERR_OK,guard());TEST_ASSERT_TRUE(run_guard());
    const uint16_t tags[]={sbb_Frame_start_tag,sbb_Frame_firmware_begin_tag,sbb_Frame_set_rows_tag};
    for(unsigned i=0;i<3;++i)TEST_ASSERT_EQUAL(ERR_OK,flow_channel_register(tags[i],must_remain_blocked));
    guarded_dispatches=0;memset(&radio_request_frame,0,sizeof radio_request_frame);
    radio_request_frame.request_id=1;radio_request_frame.which_body=sbb_Frame_hello_tag;radio_request_frame.body.hello.protocol_version=1;exchange_mode_frame();
    TEST_ASSERT_EQUAL(SYS_WATCHDOG,health_supervisor_force_restart(SYS_WATCHDOG,PART_RUNTIME));
    TEST_ASSERT_TRUE(health_supervisor_is_stopping());TEST_ASSERT_EQUAL(PRG_STATE_NOT_ALLOWED,guard());TEST_ASSERT_FALSE(run_guard());
    for(unsigned i=0;i<3;++i){
        memset(&radio_request_frame,0,sizeof radio_request_frame);radio_request_frame.request_id=i+2;radio_request_frame.which_body=tags[i];exchange_mode_frame();
        TEST_ASSERT_EQUAL(sbb_Frame_result_tag,radio_reply_frame.which_body);TEST_ASSERT_EQUAL(PRG_STATE_NOT_ALLOWED,radio_reply_frame.body.result.error);
    }
    TEST_ASSERT_EQUAL(0,guarded_dispatches);
}
int main(void)
{
    UNITY_BEGIN();RUN_TEST(test_health_stop_still_blocks_start_execution_and_unsafe_flow_requests);RUN_TEST(test_recovery_allows_radio_status_stop_revoke_but_no_enable_or_pair);RUN_TEST(test_delete_cannot_auto_exit_repeated_crash_safe_mode);RUN_TEST(test_crashes_clear_only_after_sixty_continuous_normal_seconds);
    RUN_TEST(test_failed_increment_stays_safe_and_failed_clear_retries);RUN_TEST(test_running_trial_enters_normal_before_commit);RUN_TEST(test_all_canonical_transitions_and_self_loops);RUN_TEST(test_empty_boot_publishes_idle_and_logs_transition);
    RUN_TEST(test_queued_boot_is_not_a_running_program);RUN_TEST(test_safe_flag_consumed_and_cannot_exit_by_polling);
    RUN_TEST(test_failed_flag_clear_stays_safe);RUN_TEST(test_cannot_relabel_running_program_as_safe_or_updating);
    RUN_TEST(test_led_failure_does_not_commit_transition_and_periodic_mode_is_fresh);return UNITY_END();
}
