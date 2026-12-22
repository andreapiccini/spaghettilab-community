/** DBG-04: exact conditions, eight handles, isolated pauses and real capture. */
#include <math.h>
#include <string.h>
#include "unity.h"
#include "test_support.h"
#include "entry.h"
#include "meter.h"
#include "row_manager.h"
#include "flow_channel.h"
#include "message_codec.h"
#include "internal_bus.h"
#include "interpreter_private.h"
#include "scheduler.h"
#include "diagnostics.h"
#include "system_tables.h"
#include "sim_control.h"
#include "error_codes.h"
#include "debug_points_sbp.h"
#include "../../app/debug_control/debug_private.h"
static sbb_Frame tx,rx,decoded;static uint32_t ids,wanted;static uint8_t answered;
static uint8_t wire[8192],power[16];static unsigned used,stops;
static uint32_t capture_request,capture_watch,capture_generation,blocks,total,trigger,capture_id;
static uint8_t complete;static ErrorCode capture_error;static uint16_t samples[262144];
static void pump(void)
{
    for(unsigned n=0;n<8;n++)sim_step(CONTEXT_COMM);
    used+=sim_usb_take(wire+used,sizeof wire-used);unsigned at=0;
    while(at<used) {
        unsigned end=at;while(end<used&&wire[end])end++;if(end==used)break;
        uint8_t raw[600];uint16_t size;
        TEST_ASSERT_EQUAL(ERR_OK,message_codec_unframe(wire+at,end-at,raw,sizeof raw,&size));
        TEST_ASSERT_EQUAL(ERR_OK,message_codec_decode(raw,size,&decoded));at=end+1;
        if(wanted&&decoded.request_id==wanted){rx=decoded;answered=1;}
        if(decoded.which_body==sbb_Frame_stopped_at_tag){TEST_ASSERT_EQUAL(3,decoded.body.stopped_at.reason);stops++;}
        if(decoded.which_body==sbb_Frame_result_tag&&decoded.request_id==capture_request&&decoded.body.result.watchpoint==capture_watch) {
            capture_error=(ErrorCode)decoded.body.result.error;capture_generation=decoded.body.result.watch_generation;
        }
        if(decoded.which_body==sbb_Frame_samples_tag&&decoded.request_id==capture_request&&decoded.body.samples.watchpoint==capture_watch) {
            const sbb_Samples *s=&decoded.body.samples;
            TEST_ASSERT_EQUAL(blocks,s->index);TEST_ASSERT_EQUAL(capture_generation,s->watch_generation);
            if(!blocks){capture_id=s->capture_id;trigger=s->trigger_sample;}
            TEST_ASSERT_EQUAL(capture_id,s->capture_id);TEST_ASSERT_EQUAL(trigger,s->trigger_sample);
            TEST_ASSERT_LESS_OR_EQUAL(512,s->data.size);TEST_ASSERT_EQUAL(0,s->data.size%2);
            for(unsigned i=0;i<s->data.size;i+=2)samples[total++]=s->data.bytes[i]|((uint16_t)s->data.bytes[i+1]<<8);
            complete=s->last;blocks++;
        }
    }
    memmove(wire,wire+at,used-at);used-=at;
}
static void drive(unsigned us)
{
    for(unsigned elapsed=0;elapsed<us;elapsed+=100) {
        sim_advance_us(100);
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
        /* Drive the actual registered worker: otherwise its watchdog correctly
         * stops this synthetic board during the three-second disconnect test. */
        sim_step(CONTEXT_SERVICE);
#endif
        sim_step(CONTEXT_SAFETY);sim_step(CONTEXT_RUNTIME);sim_step(CONTEXT_SYSTEM);sim_step(CONTEXT_CAN);pump();
    }
}
static void send_only(void)
{
    uint8_t raw[600],packet[600];uint16_t size,n;tx.request_id=wanted=++ids;answered=0;
    TEST_ASSERT_EQUAL(ERR_OK,message_codec_encode(&tx,raw,sizeof raw,&size));
    TEST_ASSERT_EQUAL(ERR_OK,message_codec_frame(raw,size,packet,sizeof packet,&n));sim_usb_inject(packet,n);
}
static void request(void) {send_only();for(unsigned i=0;i<100&&!answered;i++)drive(100);TEST_ASSERT_TRUE(answered);}
static ErrorCode watch(uint32_t network,unsigned compare,float value,unsigned action,const sbb_Capture *capture)
{
    memset(&tx,0,sizeof tx);tx.which_body=sbb_Frame_watchpoint_tag;
    tx.body.watchpoint=(sbb_Watchpoint){.network=network,.compare=compare,.value=value,.action=action};
    if(capture){tx.body.watchpoint.has_capture=1;tx.body.watchpoint.capture=*capture;}
    request();TEST_ASSERT_EQUAL(sbb_Frame_result_tag,rx.which_body);return rx.body.result.error;
}
static void remove_point(unsigned id)
{
    memset(&tx,0,sizeof tx);tx.which_body=sbb_Frame_remove_breakpoint_tag;tx.body.remove_breakpoint.id=id;request();TEST_ASSERT_TRUE(rx.body.result.ok);
}
static void real(float value) {TEST_ASSERT_EQUAL(ERR_OK,internal_bus_publish(0x200,OWNER_FLOW,(uint8_t *)&value,4));}
static unsigned count_log(uint16_t message,unsigned id,int32_t *argument)
{
    LogRecord records[128];uint16_t n;uint32_t next;unsigned count=0;
    diagnostics_read(0,records,128,&n,&next);
    for(unsigned i=0;i<n;i++)if(records[i].source==LOG_SOURCE_DEBUG_CONTROL&&records[i].message_id==message&&records[i].arg0==(int32_t)id) {
        count++;if(argument)*argument=records[i].arg1;
    }
    return count;
}
static void reset_capture(uint32_t request_id,uint32_t watch_id)
{capture_request=request_id;capture_watch=watch_id;capture_generation=blocks=total=trigger=capture_id=complete=0;capture_error=0xffff;}
void setUp(void)
{
    test_reset_all();used=ids=wanted=stops=0;answered=0;reset_capture(0,0);
    memset(power,0,sizeof power);power[4]=0x0a;power[5]=0x50;power[8]=6;power[9]=0x40;
    sim_add_i2c_word_device(BUS_I2C_INTERNAL,0x40,power,sizeof power);sim_add_backbone_expanders();firmware_start();
    memset(&tx,0,sizeof tx);tx.which_body=sbb_Frame_hello_tag;tx.body.hello.protocol_version=1;request();drive(150000);
    TEST_ASSERT_EQUAL(ERR_OK,row_manager_configure_row(2,ROW_MODE_INPUT,OWNER_FLOW,0));drive(20000);
    TEST_ASSERT_EQUAL(ERR_OK,internal_bus_declare(0x200,TOPIC_KIND_VALUE,TOPIC_FORMAT_REAL,UNIT_DEGC,OWNER_FLOW,0,0,NULL));
}
void tearDown(void) {meter_capture_cancel();drive(1000);}
static void test_validation_capacity_unique_ids_and_reuse(void)
{
    TEST_ASSERT_EQUAL(BUS_UNKNOWN_TOPIC,watch(0x9999,1,30,1,NULL));TEST_ASSERT_EQUAL(BUS_UNKNOWN_TOPIC,watch(65536,1,30,1,NULL));
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE,watch(0x200,4,30,1,NULL));TEST_ASSERT_EQUAL(SYS_INVALID_VALUE,watch(0x200,1,30,3,NULL));
    TEST_ASSERT_EQUAL(BUS_INVALID_FILTER,watch(0x200,1,NAN,1,NULL));TEST_ASSERT_EQUAL(SYS_INVALID_VALUE,watch(0x200,1,30,2,NULL));
    for(unsigned id=16;id<24;id++){TEST_ASSERT_EQUAL(ERR_OK,watch(0x200,1,30,1,NULL));TEST_ASSERT_EQUAL(id,rx.body.result.position);TEST_ASSERT_EQUAL(id,rx.body.result.watchpoint);TEST_ASSERT_NOT_EQUAL(0,rx.body.result.watch_generation);}
    TEST_ASSERT_EQUAL(DBG_TOO_MANY,watch(0x200,1,30,1,NULL));remove_point(18);
    TEST_ASSERT_EQUAL(ERR_OK,watch(0x200,1,30,1,NULL));TEST_ASSERT_EQUAL(18,rx.body.result.position);
}
static void test_numeric_and_raw_change_comparisons(void)
{
    TEST_ASSERT_EQUAL(ERR_OK,watch(0x200,1,30,1,NULL));real(25);drive(1000);TEST_ASSERT_EQUAL(0,count_log(LOG_MSG_WATCHPOINT_HIT,16,NULL));
    real(31);real(32);real(29);drive(1000);TEST_ASSERT_EQUAL(2,count_log(LOG_MSG_WATCHPOINT_HIT,16,NULL));remove_point(16);
    TEST_ASSERT_EQUAL(ERR_OK,watch(0x200,0,0,1,NULL));real(29);real(30);real(30);drive(1000);TEST_ASSERT_EQUAL(3,count_log(LOG_MSG_WATCHPOINT_HIT,16,NULL));
    remove_point(16);TEST_ASSERT_EQUAL(ERR_OK,internal_bus_declare(0x201,TOPIC_KIND_EVENT,TOPIC_FORMAT_BYTES,UNIT_NONE,OWNER_FLOW,0,0,NULL));
    TEST_ASSERT_EQUAL(BUS_INVALID_FILTER,watch(0x201,1,1,1,NULL));TEST_ASSERT_EQUAL(ERR_OK,watch(0x201,0,0,1,NULL));
    uint8_t value[2]={1,2};internal_bus_publish(0x201,OWNER_FLOW,value,1);internal_bus_publish(0x201,OWNER_FLOW,value,1);internal_bus_publish(0x201,OWNER_FLOW,value,2);drive(1000);
    TEST_ASSERT_EQUAL(5,count_log(LOG_MSG_WATCHPOINT_HIT,16,NULL));
    remove_point(16);internal_bus_declare(0x202,TOPIC_KIND_VALUE,TOPIC_FORMAT_INT,UNIT_NONE,OWNER_FLOW,0,0,NULL);
    TEST_ASSERT_EQUAL(ERR_OK,watch(0x202,1,16777216.0f,1,NULL));int32_t precise=16777217;internal_bus_publish(0x202,OWNER_FLOW,(uint8_t *)&precise,4);drive(1000);
    TEST_ASSERT_EQUAL(6,count_log(LOG_MSG_WATCHPOINT_HIT,16,NULL));
}
static uint8_t do_not_run(void) {return 0;}
static ErrorCode scheduler_reply;static void reply(uint32_t token,ErrorCode error) {(void)token;scheduler_reply=error;}
static void test_pause_all_is_deferred_and_independent_of_global_pause(void)
{
    interpreter_load(debug_points_sbp,sizeof debug_points_sbp);scheduler_set_run_guard(do_not_run);drive(1000);
    TEST_ASSERT_EQUAL(ERR_OK,watch(0x200,1,30,0,NULL));real(31);
    TEST_ASSERT_EQUAL(0,contexts[0].debug_flags);TEST_ASSERT_EQUAL(0,contexts[1].debug_flags);
    drive(1000);TEST_ASSERT_TRUE(contexts[0].debug_flags&1);TEST_ASSERT_TRUE(contexts[1].debug_flags&1);TEST_ASSERT_EQUAL(2,stops);
    scheduler_command(CMD_RESUME_ALL,0,reply);scheduler_round();TEST_ASSERT_EQUAL(PRG_STATE_NOT_ALLOWED,scheduler_reply);
    remove_point(16);sim_usb_connect(0);drive(1000);TEST_ASSERT_EQUAL(0,contexts[0].debug_flags);TEST_ASSERT_EQUAL(0,contexts[1].debug_flags);
}
static void test_signal_31_starts_an_unsolicited_analog_capture_with_saved_parameters(void)
{
    const sbb_Capture capture={.rows=4,.analog=1,.rate_hz=1000,.duration_ms=10};
    TEST_ASSERT_EQUAL(ERR_OK,watch(0x200,1,30,2,&capture));uint32_t generation=rx.body.result.watch_generation;reset_capture(0,16);
    sim_set_row_mv(2,1200);real(25);drive(2000);TEST_ASSERT_EQUAL(0xffff,capture_error);
    real(31);sim_step(CONTEXT_RUNTIME);pump();drive(5000);sim_set_row_mv(2,2400);drive(15000);
    TEST_ASSERT_EQUAL(ERR_OK,capture_error);TEST_ASSERT_EQUAL(generation,capture_generation);TEST_ASSERT_TRUE(complete);TEST_ASSERT_EQUAL(10,total);
    for(unsigned i=0;i<total;i++)TEST_ASSERT_EQUAL(i<5?1200:2400,samples[i]);
    TEST_ASSERT_EQUAL(ERR_OK,meter_quiescent());
}
static void test_capture_preserves_rising_trigger_pretrigger_and_separate_row(void)
{
    row_manager_configure_row(3,ROW_MODE_INPUT,OWNER_FLOW,0);drive(20000);sim_set_row_level(2,1);
    const sbb_Capture capture={.rows=4,.rate_hz=1000000,.duration_ms=10,.trigger_row=3,.trigger_kind=1,.pre_percent=20};
    TEST_ASSERT_EQUAL(ERR_OK,watch(0x200,1,30,2,&capture));reset_capture(0,16);real(31);drive(5000);TEST_ASSERT_FALSE(complete);
    sim_set_row_level(3,1);drive(25000);TEST_ASSERT_TRUE(complete);TEST_ASSERT_EQUAL(10000,total);TEST_ASSERT_EQUAL(2000,trigger);
    for(unsigned i=0;i<total;i++)TEST_ASSERT_EQUAL(4,samples[i]);
}
static void test_removal_cancels_only_its_own_capture_and_old_generation_cannot_cancel_new(void)
{
    const sbb_Capture capture={.rows=4,.rate_hz=1000,.duration_ms=10,.trigger_row=2,.trigger_kind=1,.pre_percent=20};
    memset(&tx,0,sizeof tx);tx.which_body=sbb_Frame_capture_tag;tx.body.capture=capture;send_only();uint32_t manual=wanted;reset_capture(manual,0);drive(1000);TEST_ASSERT_EQUAL(ERR_OK,capture_error);
    TEST_ASSERT_EQUAL(ERR_OK,watch(0x200,1,30,2,&capture));remove_point(16);drive(1000);TEST_ASSERT_EQUAL(HAL_BUSY,meter_quiescent());
    sim_set_row_level(2,1);drive(20000);TEST_ASSERT_TRUE(complete);drive(1000);sim_set_row_level(2,0);
    TEST_ASSERT_EQUAL(ERR_OK,watch(0x200,1,30,2,&capture));uint32_t old=rx.body.result.watch_generation;reset_capture(0,16);real(31);drive(2000);TEST_ASSERT_EQUAL(ERR_OK,capture_error);
    remove_point(16);drive(1000);TEST_ASSERT_EQUAL(ERR_OK,meter_quiescent());TEST_ASSERT_EQUAL(IO_TIMEOUT,capture_error);
    TEST_ASSERT_EQUAL(ERR_OK,watch(0x200,1,30,2,&capture));uint32_t current=rx.body.result.watch_generation;TEST_ASSERT_NOT_EQUAL(old,current);
    reset_capture(0,16);real(31);drive(2000);meter_capture_cancel_watch(16,old);drive(1000);TEST_ASSERT_EQUAL(HAL_BUSY,meter_quiescent());
    sim_set_row_level(2,1);drive(20000);TEST_ASSERT_TRUE(complete);TEST_ASSERT_EQUAL(current,capture_generation);
}
static void test_overflow_is_reported_and_pause_survives_scheduler_pressure(void)
{
    TEST_ASSERT_EQUAL(ERR_OK,watch(0x200,1,30,1,NULL));for(unsigned i=0;i<100;i++)real(31);
    TEST_ASSERT_EQUAL(0,count_log(LOG_MSG_WATCHPOINT_HIT,16,NULL));drive(2000);
    int32_t lost;TEST_ASSERT_EQUAL(32,count_log(LOG_MSG_WATCHPOINT_HIT,16,NULL));TEST_ASSERT_EQUAL(1,count_log(LOG_MSG_WATCHPOINT_LOST,16,&lost));TEST_ASSERT_EQUAL(68,lost);
    remove_point(16);interpreter_load(debug_points_sbp,sizeof debug_points_sbp);scheduler_set_run_guard(do_not_run);drive(1000);
    TEST_ASSERT_EQUAL(ERR_OK,watch(0x200,1,30,0,NULL));const RuntimeCommand wake={.kind=CMD_DEBUG};for(unsigned i=0;i<16;i++)scheduler_post_command(&wake);
    real(31);drive(1000);TEST_ASSERT_TRUE(contexts[0].debug_flags&1);TEST_ASSERT_TRUE(contexts[1].debug_flags&1);
}
static void test_old_program_and_disconnected_events_do_not_fire(void)
{
    TEST_ASSERT_EQUAL(ERR_OK,watch(0x200,1,30,1,NULL));uint32_t old=rx.body.result.watch_generation;real(31);
    internal_bus_remove_user_topics();internal_bus_declare(0x200,TOPIC_KIND_VALUE,TOPIC_FORMAT_REAL,UNIT_DEGC,OWNER_FLOW,0,0,NULL);drive(1000);
    TEST_ASSERT_EQUAL(0,count_log(LOG_MSG_WATCHPOINT_HIT,16,NULL));TEST_ASSERT_EQUAL(ERR_OK,watch(0x200,1,30,1,NULL));TEST_ASSERT_NOT_EQUAL(old,rx.body.result.watch_generation);
    real(31);sim_usb_connect(0);pump();drive(1000);TEST_ASSERT_EQUAL(0,count_log(LOG_MSG_WATCHPOINT_HIT,16,NULL));
}
/* DBG-05: logical timeout cleans subscriptions and an armed owned capture. */
static void test_timeout_cancels_owned_capture_and_releases_all_watch_ids(void)
{
    const sbb_Capture capture={.rows=4,.rate_hz=1000,.duration_ms=10,.trigger_row=2,.trigger_kind=1,.pre_percent=20};
    TEST_ASSERT_EQUAL(ERR_OK,watch(0x200,1,30,2,&capture));uint32_t old_generation=rx.body.result.watch_generation;
    for(unsigned i=1;i<8;i++)TEST_ASSERT_EQUAL(ERR_OK,watch(0x200,1,30,1,NULL));
    reset_capture(0,16);real(31);drive(1000);TEST_ASSERT_FALSE(complete);TEST_ASSERT_NOT_EQUAL(ERR_OK,meter_quiescent());
    drive(3001000);uint8_t linked;flow_channel_linked(&linked);TEST_ASSERT_FALSE(linked);
    TEST_ASSERT_FALSE(complete);TEST_ASSERT_EQUAL(ERR_OK,meter_quiescent());
    memset(&tx,0,sizeof tx);tx.which_body=sbb_Frame_hello_tag;tx.body.hello.protocol_version=1;request();drive(1000);
    for(unsigned i=0;i<8;i++) {
        TEST_ASSERT_EQUAL(ERR_OK,watch(0x200,1,30,1,NULL));TEST_ASSERT_EQUAL(16+i,rx.body.result.position);
        TEST_ASSERT_GREATER_THAN(old_generation,rx.body.result.watch_generation);
    }
}
#if defined(SBB_EXPERIMENT_R2_EVENT_SERVICES_A) && SBB_EXPERIMENT_R2_EVENT_SERVICES_A
static void test_last_remove_releases_stale_hits_before_new_watch_activation(void)
{
    const sbb_Watchpoint point={.network=0x200,.compare=1,.value=30,.action=1};
    uint32_t id,old_token,new_token;
    TEST_ASSERT_EQUAL(ERR_OK,debug_watch_add(&point,flow_channel_epoch(),internal_bus_program_epoch(),interpreter_program_epoch(),&id,&old_token));
    for(unsigned i=0;i<32;++i)real(31); /* Fill hit queue without a Runtime round. */
    TEST_ASSERT_EQUAL(ERR_OK,debug_watch_remove(id));
    TEST_ASSERT_EQUAL(ERR_OK,debug_watch_add(&point,flow_channel_epoch(),internal_bus_program_epoch(),interpreter_program_epoch(),&id,&new_token));
    TEST_ASSERT_NOT_EQUAL(old_token,new_token);real(31);debug_watch_round();
    TEST_ASSERT_EQUAL(1,count_log(LOG_MSG_WATCHPOINT_HIT,id,NULL));
    TEST_ASSERT_EQUAL(ERR_OK,debug_watch_remove(id));real(31);debug_watch_round();
    TEST_ASSERT_EQUAL(1,count_log(LOG_MSG_WATCHPOINT_HIT,id,NULL));
}
#endif
int main(void)
{
    UNITY_BEGIN();
#if defined(SBB_EXPERIMENT_R2_EVENT_SERVICES_A) && SBB_EXPERIMENT_R2_EVENT_SERVICES_A
    RUN_TEST(test_last_remove_releases_stale_hits_before_new_watch_activation);
#endif
RUN_TEST(test_timeout_cancels_owned_capture_and_releases_all_watch_ids);RUN_TEST(test_validation_capacity_unique_ids_and_reuse);RUN_TEST(test_numeric_and_raw_change_comparisons);
    RUN_TEST(test_pause_all_is_deferred_and_independent_of_global_pause);RUN_TEST(test_signal_31_starts_an_unsolicited_analog_capture_with_saved_parameters);
    RUN_TEST(test_capture_preserves_rising_trigger_pretrigger_and_separate_row);RUN_TEST(test_removal_cancels_only_its_own_capture_and_old_generation_cannot_cancel_new);
    RUN_TEST(test_overflow_is_reported_and_pause_survives_scheduler_pressure);RUN_TEST(test_old_program_and_disconnected_events_do_not_fire);return UNITY_END();
}
