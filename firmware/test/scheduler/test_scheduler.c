/** Acceptance and boundary tests. Backlog: SCH-01..04. */
#include <string.h>
#include "unity.h"
#include "test_support.h"
#include "scheduler.h"
#include "diagnostics.h"
#include "error_codes.h"
#include "hal_platform_services.h"
#include "internal_bus.h"
#include "interpreter.h"
#include "sim_control.h"
#include "system_tables.h"
#include "scheduler_cases_sbp.h"
#include "services_sbp.h"
#include "vm_acceptance_sbp.h"

static ErrorCode reply_status;
static uint32_t reply_token;
void setUp(void)
{
    test_reset_all();
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_init(0));
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_init());
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_init());
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_init(NULL));
    reply_status = 0xffff;
}
void tearDown(void) {}
static ProtothreadContext *context(uint8_t pt)
{
    ProtothreadContext *ctx = NULL;
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_context(pt, &ctx));
    return ctx;
}
static void cases(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_load(scheduler_cases_sbp, sizeof scheduler_cases_sbp));
}
static void reply(uint32_t token, ErrorCode status)
{
    reply_status = status;
    reply_token = token;
}
static void command(SchedulerCommand c)
{
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_command(c, 123, reply));
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_round());
    TEST_ASSERT_EQUAL(ERR_OK, reply_status);
    TEST_ASSERT_EQUAL(123, reply_token);
}
static void test_fairness_and_infinite_loop(void)
{
    cases();
    for (unsigned i = 0; i < 100; i++) TEST_ASSERT_EQUAL(ERR_OK, scheduler_round());
    TEST_ASSERT_EQUAL(100, context(1)->locals[0]);
    TEST_ASSERT_EQUAL(100, context(2)->locals[0]);
    TEST_ASSERT_EQUAL(20000, context(0)->locals[0]);
    TEST_ASSERT_EQUAL(PT_DONE, context(3)->state);
    TEST_ASSERT_EQUAL(0, scheduler_wait_us());
}
static void test_time_boundary_and_wrap(void)
{
    cases();
    for (uint8_t i = 0; i < 3; i++) {
        context(i)->state = PT_WAITING;
        context(i)->wait_reason = WAIT_TIME;
        context(i)->wake_us = 10000;
    }
    TEST_ASSERT_EQUAL(1000, scheduler_wait_us());
    sim_advance_us(9000);
    scheduler_round();
    TEST_ASSERT_EQUAL(PT_WAITING, context(1)->state);
    TEST_ASSERT_EQUAL(1000, scheduler_wait_us());
    sim_advance_us(1000);
    scheduler_round();
    TEST_ASSERT_EQUAL(1, context(1)->locals[0]);
    sim_advance_us(UINT64_MAX - hal_time_us() - 5);
    context(1)->state = PT_WAITING;
    context(1)->wait_reason = WAIT_TIME;
    context(1)->wake_us = 4;
    scheduler_round();
    TEST_ASSERT_EQUAL(PT_WAITING, context(1)->state);
    sim_advance_us(10);
    scheduler_round();
    TEST_ASSERT_EQUAL(PT_READY, context(1)->state);
}
static void services(TopicKind kind)
{
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_load(services_sbp, sizeof services_sbp));
    for (uint8_t i = 0; i < 7; i++) if (i != 5) context(i)->state = PT_DONE;
    uint8_t local;
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_declare(0x0200, kind, TOPIC_FORMAT_INT,
        0, OWNER_PROTOTHREAD(4), 100, 0, &local));
    scheduler_round();
    TEST_ASSERT_EQUAL(PT_WAITING, context(5)->state);
}
static void test_topic_delivery(void)
{
    services(TOPIC_KIND_EVENT);
    sim_advance_us(20000);
    const uint32_t value = 42;
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_publish(0x0200, OWNER_PROTOTHREAD(4),
        (const uint8_t *)&value, 4));
    scheduler_round();
    TEST_ASSERT_EQUAL(PT_DONE, context(5)->state);
    TEST_ASSERT_EQUAL(2, context(5)->sp);
    TEST_ASSERT_EQUAL(42, context(5)->stack[0]);
    TEST_ASSERT_EQUAL(ERR_OK, context(5)->stack[1]);
}
static void test_topic_timeout(void)
{
    services(TOPIC_KIND_VALUE);
    sim_advance_us(499999);
    scheduler_round();
    TEST_ASSERT_EQUAL(PT_WAITING, context(5)->state);
    sim_advance_us(1);
    scheduler_round();
    TEST_ASSERT_EQUAL(PT_DONE, context(5)->state);
    TEST_ASSERT_EQUAL(IO_TIMEOUT, context(5)->stack[1]);
}
static void test_operations_and_late_completion(void)
{
    cases();
    uint16_t old, next;
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_wait_operation(1, 100000, &old));
    sim_advance_us(5000);
    HalCompletion done = {old, ERR_OK, 7};
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_operation_done(done.operation_id, done.status, done.length));
    TEST_ASSERT_EQUAL(PT_READY, context(1)->state);
    TEST_ASSERT_EQUAL(7, context(1)->stack[1]);
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_wait_operation(1, 100000, &next));
    TEST_ASSERT_NOT_EQUAL(old, next);
    scheduler_operation_done(done.operation_id, done.status, done.length);
    TEST_ASSERT_EQUAL(PT_WAITING, context(1)->state);
    sim_advance_us(100000);
    scheduler_round();
    TEST_ASSERT_EQUAL(HAL_TIMEOUT, context(1)->stack[2]);
    TEST_ASSERT_EQUAL(0, context(1)->stack[3]);
    done.operation_id = next;
    scheduler_operation_done(done.operation_id, done.status, done.length);
    TEST_ASSERT_EQUAL(4, context(1)->sp);
}
static void test_pause_stop_start(void)
{
    cases();
    scheduler_round();
    command(CMD_PAUSE_ALL);
    scheduler_round();
    TEST_ASSERT_EQUAL(1, context(1)->locals[0]);
    command(CMD_RESUME_ALL);
    TEST_ASSERT_EQUAL(2, context(1)->locals[0]);
    command(CMD_STOP);
    scheduler_round();
    TEST_ASSERT_EQUAL(PT_DONE, context(1)->state);
    TEST_ASSERT_EQUAL(2, context(1)->locals[0]);
    command(CMD_START);
    TEST_ASSERT_EQUAL(1, context(1)->locals[0]);
    TEST_ASSERT_EQUAL(PT_DONE, context(3)->state);
}
static void test_overflow_is_trap(void)
{
    cases();
    uint16_t id;
    context(1)->sp = VM_STACK_CELLS;
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_wait_operation(1, 1000, &id));
    HalCompletion done = {id, ERR_OK, 0};
    TEST_ASSERT_EQUAL(VM_STACK, scheduler_operation_done(done.operation_id, done.status, done.length));
    TEST_ASSERT_EQUAL(PT_ERROR, context(1)->state);
    scheduler_round();
    TEST_ASSERT_EQUAL(1, context(2)->locals[0]);
}
static void test_idle_publish_notifies_runtime(void)
{
    HalQueue *queue;
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_create(4, sizeof(HalCompletion), &queue));
    scheduler_bind_runtime(queue);
    services(TOPIC_KIND_VALUE);
    const uint32_t v = 12;
    internal_bus_publish(0x0200, OWNER_PROTOTHREAD(4), (const uint8_t *)&v, 4);
    HalCompletion item;
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_receive(queue, &item, 0));
    TEST_ASSERT_EQUAL(HAL_OPERATION_WAKE, item.operation_id);
    scheduler_round();
    TEST_ASSERT_EQUAL(12, context(5)->stack[0]);
}
static void test_selected_event_preserves_other_topics(void)
{
    uint8_t a, b, sub;
    internal_bus_declare(400, TOPIC_KIND_EVENT, TOPIC_FORMAT_INT, 0, OWNER_FLOW, 0, 0, &a);
    internal_bus_declare(401, TOPIC_KIND_EVENT, TOPIC_FORMAT_INT, 0, OWNER_FLOW, 0, 0, &b);
    internal_bus_add_subscriber(OWNER_PROTOTHREAD(0), SUBSCRIBER_PROTOTHREAD, NULL, &sub);
    internal_bus_subscribe(400, sub, NULL);
    internal_bus_subscribe(401, sub, NULL);
    uint32_t v = 11;
    internal_bus_publish(400, OWNER_FLOW, (uint8_t *)&v, 4);
    v = 22;
    internal_bus_publish(401, OWNER_FLOW, (uint8_t *)&v, 4);
    Event e;
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_take_delivery(sub, b, &e));
    TEST_ASSERT_EQUAL(22, e.data[0]);
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_next_event(sub, &e));
    TEST_ASSERT_EQUAL(a, e.topic);
    TEST_ASSERT_EQUAL(11, e.data[0]);
}
/* A publisher callback emulates time spent in a turn and a concurrent stop
 * command; the next context must never run after that turn. */
static void slow_stop(uint8_t topic, const Event *event)
{
    (void)topic; (void)event;
    sim_advance_us(15000);
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_command(CMD_STOP, 77, reply));
}
static void test_stop_at_turn_boundary_and_slow_round_log(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_load(services_sbp, sizeof services_sbp));
    for (uint8_t i = 0; i < 7; i++) if (i != 4 && i != 5) context(i)->state = PT_DONE;
    uint8_t local, sub;
    internal_bus_declare(0x0200, TOPIC_KIND_VALUE, TOPIC_FORMAT_INT, 0,
                        OWNER_PROTOTHREAD(4), 100, 0, &local);
    internal_bus_add_subscriber(OWNER_FLOW, SUBSCRIBER_SYSTEM_ACTION, slow_stop, &sub);
    internal_bus_subscribe(0x0200, sub, NULL);
    scheduler_round();
    TEST_ASSERT_EQUAL(ERR_OK, reply_status);
    TEST_ASSERT_EQUAL(77, reply_token);
    TEST_ASSERT_EQUAL(PT_DONE, context(5)->state);
    TEST_ASSERT_EQUAL(0, context(5)->instr_count);
    TEST_ASSERT_EQUAL(15000, context(4)->turn_us_max);
    LogRecord records[8]; uint16_t count; uint32_t next;
    diagnostics_read(0, records, 8, &count, &next);
    TEST_ASSERT_GREATER_THAN(0, count);
    TEST_ASSERT_EQUAL(0xF004, records[count - 1].message_id);
}
static void test_filtered_delivery_keeps_accepted_sample(void)
{
    uint8_t local, sub;
    internal_bus_declare(400, TOPIC_KIND_VALUE, TOPIC_FORMAT_INT, 0, OWNER_FLOW, 0, 0, &local);
    internal_bus_add_subscriber(OWNER_PROTOTHREAD(0), SUBSCRIBER_PROTOTHREAD, NULL, &sub);
    SubscribeFilter filter = {.deadband = 10};
    internal_bus_subscribe(400, sub, &filter);
    uint32_t v = 42;
    internal_bus_publish(400, OWNER_FLOW, (uint8_t *)&v, 4);
    v = 43;
    internal_bus_publish(400, OWNER_FLOW, (uint8_t *)&v, 4);
    Event e;
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_take_delivery(sub, local, &e));
    TEST_ASSERT_EQUAL(42, e.data[0]);
    TEST_ASSERT_EQUAL(BUS_EMPTY, internal_bus_take_delivery(sub, local, &e));
}
static void test_operation_ids_recycle_after_completion(void)
{
    cases();
    uint16_t timed_out;
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_wait_operation(1, 1000, &timed_out));
    sim_advance_us(1000);
    scheduler_round();
    for (unsigned i = 0; i < 40000; i++) {
        uint16_t id;
        context(1)->sp = 0;
        TEST_ASSERT_EQUAL(ERR_OK, scheduler_wait_operation(1, 1000, &id));
        TEST_ASSERT_GREATER_THAN(0, id);
        TEST_ASSERT_NOT_EQUAL(timed_out, id);
        TEST_ASSERT_LESS_THAN(0x8000, id);
        TEST_ASSERT_EQUAL(ERR_OK, scheduler_operation_done(id, ERR_OK, 1));
    }
}
static void wait_exact_topic400_50ms(void)
{
    TEST_ASSERT_EQUAL(ERR_OK,interpreter_load(vm_acceptance_sbp,sizeof vm_acceptance_sbp));
    for(unsigned i=0;i<5;++i)if(i!=1)context((uint8_t)i)->state=PT_DONE;
    uint8_t local;TEST_ASSERT_EQUAL(ERR_OK,internal_bus_declare(400,TOPIC_KIND_EVENT,TOPIC_FORMAT_INT,UNIT_NONE,OWNER_PROTOTHREAD(4),0,0,&local));
    TEST_ASSERT_EQUAL(ERR_OK,scheduler_round());TEST_ASSERT_EQUAL(PT_WAITING,context(1)->state);
    TEST_ASSERT_EQUAL(WAIT_TOPIC,context(1)->wait_reason);TEST_ASSERT_EQUAL(50000,context(1)->wake_us);
}
static void test_exact_topic400_event_at_20ms_resumes_waiter(void)
{
    wait_exact_topic400_50ms();sim_advance_us(20000);uint32_t value=42;
    TEST_ASSERT_EQUAL(ERR_OK,internal_bus_publish(400,OWNER_PROTOTHREAD(4),(const uint8_t *)&value,4));
    TEST_ASSERT_EQUAL(ERR_OK,scheduler_round());TEST_ASSERT_EQUAL(PT_READY,context(1)->state);
    TEST_ASSERT_EQUAL(2,context(1)->sp);TEST_ASSERT_EQUAL(42,context(1)->stack[0]);TEST_ASSERT_EQUAL(ERR_OK,context(1)->stack[1]);
}
static void test_exact_topic400_timeout_at_50ms_not_before(void)
{
    wait_exact_topic400_50ms();sim_advance_us(49999);TEST_ASSERT_EQUAL(ERR_OK,scheduler_round());TEST_ASSERT_EQUAL(PT_WAITING,context(1)->state);
    sim_advance_us(1);TEST_ASSERT_EQUAL(ERR_OK,scheduler_round());TEST_ASSERT_EQUAL(PT_READY,context(1)->state);
    TEST_ASSERT_EQUAL(2,context(1)->sp);TEST_ASSERT_EQUAL(IO_TIMEOUT,context(1)->stack[1]);
}
#if defined(SBB_EXPERIMENT_DEADLINE_TIMER) && SBB_EXPERIMENT_DEADLINE_TIMER
static HalQueue *deadline_fixture(uint32_t delay)
{
    cases();uint8_t count;interpreter_count(&count);
    for(uint8_t pt=0;pt<count;++pt)context(pt)->state=PT_DONE;
    context(1)->state=PT_WAITING;context(1)->wait_reason=WAIT_TIME;context(1)->wake_us=hal_time_us()+delay;
    HalQueue *q;TEST_ASSERT_EQUAL(ERR_OK,hal_queue_create(1,sizeof(HalCompletion),&q));
    TEST_ASSERT_EQUAL(ERR_OK,scheduler_deadline_start(q));TEST_ASSERT_EQUAL(ERR_OK,scheduler_deadline_refresh());return q;
}
static void test_deadline_never_early_and_only_one_priority_resume(void)
{
    (void)deadline_fixture(1000);sim_advance_us(999);
    TEST_ASSERT_FALSE(hal_deadline_pending());TEST_ASSERT_EQUAL(ERR_OK,scheduler_deadline_checkpoint());
    TEST_ASSERT_EQUAL(PT_WAITING,context(1)->state);sim_advance_us(1);
    TEST_ASSERT_TRUE(hal_deadline_pending());TEST_ASSERT_EQUAL(ERR_OK,scheduler_deadline_checkpoint());
    TEST_ASSERT_EQUAL(1,context(1)->locals[0]);TEST_ASSERT_EQUAL(ERR_OK,scheduler_deadline_checkpoint());
    TEST_ASSERT_EQUAL(1,context(1)->locals[0]);
}
static void test_deadline_full_queue_cannot_hide_expiry(void)
{
    HalQueue *q=deadline_fixture(100);HalCompletion filler={42,ERR_OK,0};
    TEST_ASSERT_EQUAL(ERR_OK,hal_queue_send(q,&filler));sim_advance_us(100);
    TEST_ASSERT_TRUE(hal_deadline_pending());TEST_ASSERT_EQUAL(ERR_OK,scheduler_deadline_checkpoint());
    TEST_ASSERT_EQUAL(1,context(1)->locals[0]);
}
static void test_deadline_stop_precedes_expired_user_work(void)
{
    (void)deadline_fixture(1);sim_advance_us(1);
    RuntimeCommand stop={.kind=CMD_STOP};TEST_ASSERT_EQUAL(ERR_OK,scheduler_post_command(&stop));
    TEST_ASSERT_EQUAL(ERR_OK,scheduler_deadline_checkpoint());
    TEST_ASSERT_EQUAL(PT_DONE,context(1)->state);TEST_ASSERT_EQUAL(0,context(1)->locals[0]);
    TEST_ASSERT_FALSE(hal_deadline_active());
}
static void test_deadline_pause_resume_keeps_absolute_wait(void)
{
    (void)deadline_fixture(1);RuntimeCommand pause={.kind=CMD_PAUSE_ALL};
    TEST_ASSERT_EQUAL(ERR_OK,scheduler_post_command(&pause));TEST_ASSERT_EQUAL(ERR_OK,scheduler_deadline_checkpoint());
    sim_advance_us(100);TEST_ASSERT_EQUAL(ERR_OK,scheduler_deadline_checkpoint());TEST_ASSERT_EQUAL(0,context(1)->locals[0]);
    RuntimeCommand resume={.kind=CMD_RESUME_ALL};TEST_ASSERT_EQUAL(ERR_OK,scheduler_post_command(&resume));
    TEST_ASSERT_EQUAL(ERR_OK,scheduler_deadline_checkpoint());TEST_ASSERT_EQUAL(1,context(1)->locals[0]);
}
static void test_deadline_stale_notification_cannot_restart_retired_program(void)
{
    (void)deadline_fixture(1);sim_advance_us(1);scheduler_program_changed();
    TEST_ASSERT_EQUAL(ERR_OK,scheduler_deadline_checkpoint());TEST_ASSERT_EQUAL(0,context(1)->locals[0]);TEST_ASSERT_FALSE(hal_deadline_active());
}
static void test_deadline_vm_preemption_keeps_pc_and_stack(void)
{
    cases();HalQueue *q;TEST_ASSERT_EQUAL(ERR_OK,hal_queue_create(1,sizeof(HalCompletion),&q));TEST_ASSERT_EQUAL(ERR_OK,hal_deadline_init(q));
    ProtothreadContext before=*context(0);TurnResult result;TEST_ASSERT_EQUAL(ERR_OK,hal_deadline_arm(hal_time_us()));
    TEST_ASSERT_EQUAL(ERR_OK,interpreter_run_deadline_turn(0,&result,1000,1));
    TEST_ASSERT_EQUAL(64,context(0)->instr_count);ProtothreadContext interrupted=*context(0);
    *context(0)=before;hal_deadline_cancel();TEST_ASSERT_EQUAL(ERR_OK,interpreter_run_deadline_turn(0,&result,64,0));
    TEST_ASSERT_EQUAL_MEMORY(&interrupted,context(0),sizeof interrupted);
}
#endif

#if defined(SBB_DIAG_DEADLINE_TRACE) && SBB_DIAG_DEADLINE_TRACE
static void test_diagnostic_wait_cannot_survive_stop_program_change_or_unload(void)
{
    cases();diagnostics_set_level(7,LOG_WARNING);diagnostics_set_level(7,LOG_INFO);hal_deadline_trace_poll();
    hal_deadline_trace_wait(hal_time_us()+1000);command(CMD_STOP);
    TEST_ASSERT_EQUAL(0,sbb_deadline_resume_trace.current.flags);TEST_ASSERT_EQUAL(1,sbb_deadline_resume_trace.canceled);
    hal_deadline_trace_wait(hal_time_us()+1000);scheduler_program_changed();
    TEST_ASSERT_EQUAL(0,sbb_deadline_resume_trace.current.flags);TEST_ASSERT_EQUAL(2,sbb_deadline_resume_trace.canceled);
    hal_deadline_trace_wait(hal_time_us()+1000);TEST_ASSERT_EQUAL(ERR_OK,interpreter_unload());
    TEST_ASSERT_EQUAL(0,sbb_deadline_resume_trace.current.flags);TEST_ASSERT_EQUAL(3,sbb_deadline_resume_trace.canceled);
}
#endif
int main(void)
{
    UNITY_BEGIN();
#if defined(SBB_DIAG_DEADLINE_TRACE) && SBB_DIAG_DEADLINE_TRACE
    RUN_TEST(test_diagnostic_wait_cannot_survive_stop_program_change_or_unload);
#endif
#if defined(SBB_EXPERIMENT_DEADLINE_TIMER) && SBB_EXPERIMENT_DEADLINE_TIMER
    RUN_TEST(test_deadline_never_early_and_only_one_priority_resume);
    RUN_TEST(test_deadline_full_queue_cannot_hide_expiry);
    RUN_TEST(test_deadline_stop_precedes_expired_user_work);
    RUN_TEST(test_deadline_pause_resume_keeps_absolute_wait);
    RUN_TEST(test_deadline_stale_notification_cannot_restart_retired_program);
    RUN_TEST(test_deadline_vm_preemption_keeps_pc_and_stack);
#endif
RUN_TEST(test_exact_topic400_event_at_20ms_resumes_waiter);RUN_TEST(test_exact_topic400_timeout_at_50ms_not_before);
    RUN_TEST(test_operation_ids_recycle_after_completion);
    RUN_TEST(test_stop_at_turn_boundary_and_slow_round_log);
    RUN_TEST(test_filtered_delivery_keeps_accepted_sample);
    RUN_TEST(test_fairness_and_infinite_loop);
    RUN_TEST(test_time_boundary_and_wrap);
    RUN_TEST(test_topic_delivery);
    RUN_TEST(test_topic_timeout);
    RUN_TEST(test_operations_and_late_completion);
    RUN_TEST(test_pause_stop_start);
    RUN_TEST(test_overflow_is_trap);
    RUN_TEST(test_idle_publish_notifies_runtime);
    RUN_TEST(test_selected_event_preserves_other_topics);
    return UNITY_END();
}
