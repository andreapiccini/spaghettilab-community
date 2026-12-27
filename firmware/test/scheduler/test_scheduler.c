/** Acceptance and boundary tests. Backlog: SCH-01..04. */
#include <string.h>
#include "unity.h"
#include "test_support.h"
#include "scheduler.h"
#include "runtime_services.h"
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
#include "deadline_burst_sbp.h"
#include "deadline_continuation_sbp.h"
#include "deadline_first_step_sbp.h"
#include "deadline_reentry_sbp.h"
#include "deadline_post_wake_sbp.h"
#include "deadline_ordinary_irq_sbp.h"

static ErrorCode replyStatus;
static uint32_t replyToken;

void setUp(void)
{
    test_reset_all();
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_init(0));
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_init());
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_init());
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_init(NULL));
    replyStatus = 0xffff;
}

void tearDown(void)
{
}

static ProtothreadContext *context(uint8_t pt)
{
    ProtothreadContext *ctx = NULL;
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_context(pt, &ctx));
    return ctx;
}
#if (defined(SBB_EXPERIMENT_R2_ORDINARY_IRQ_PREEMPT) && SBB_EXPERIMENT_R2_ORDINARY_IRQ_PREEMPT) || \
    (defined(SBB_EXPERIMENT_R2_INSTRUCTION_IRQ_POLL_ONLY) &&                                       \
     SBB_EXPERIMENT_R2_INSTRUCTION_IRQ_POLL_ONLY) ||                                               \
    (defined(SBB_EXPERIMENT_R2_POST_SERVICE_POLL) && SBB_EXPERIMENT_R2_POST_SERVICE_POLL)
static unsigned ordinaryIrqPublications;
static unsigned ordinaryIrqExpected;
static uint8_t ordinaryIrqRequireArm;

static void ordinaryIrqPublication(uint8_t topic, const Event *event)
{
    (void)topic;
    (void)event;
    if (++ordinaryIrqPublications == 1)
    {
        if (ordinaryIrqRequireArm)
        {
            TEST_ASSERT_TRUE(hal_deadline_active());
        }
        simAdvanceUs(100); /* IRQ becomes pending inside the first syscall. */
    }
    else
    {
        TEST_ASSERT_EQUAL(ordinaryIrqExpected, context(0)->locals[0]);
    }
}

static void ordinaryIrqFixture(void)
{
    TEST_ASSERT_EQUAL(
        ERR_OK, interpreter_load(deadline_ordinary_irq_sbp, sizeof deadline_ordinary_irq_sbp));
    TurnResult result;
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_run_turn(0, &result));
    TEST_ASSERT_EQUAL(TURN_WAITING, result);
    uint8_t local;
    uint8_t sub;
    TEST_ASSERT_EQUAL(
        ERR_OK,
        internal_bus_declare(
            0x0200, TOPIC_KIND_VALUE, TOPIC_FORMAT_INT, 0, OWNER_PROTOTHREAD(1), 100, 0, &local));
    TEST_ASSERT_EQUAL(ERR_OK,
                      internal_bus_add_subscriber(
                          OWNER_FLOW, SUBSCRIBER_SYSTEM_ACTION, ordinaryIrqPublication, &sub));
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_subscribe(0x0200, sub, NULL));
    HalQueue *queue;
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_create(1, sizeof(HalCompletion), &queue));
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_deadline_start(queue));
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_deadline_refresh());
    ordinaryIrqPublications = ordinaryIrqRequireArm = 0;
}

static void test_ordinary_irq_stops_after_syscall_before_another_publication(void)
{
    ordinaryIrqFixture();
    ordinaryIrqExpected = 1;
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_round());
    TEST_ASSERT_EQUAL(2, ordinaryIrqPublications);
    TEST_ASSERT_EQUAL(1, context(0)->locals[0]);
}
#if defined(SBB_EXPERIMENT_R2_ORDINARY_IRQ_PREEMPT) && SBB_EXPERIMENT_R2_ORDINARY_IRQ_PREEMPT
static void test_checkpoint_arms_new_wait_before_ordinary_fragment(void)
{
    ordinaryIrqFixture();
    ordinaryIrqExpected = 2;
    ordinaryIrqRequireArm = 1;
    simAdvanceUs(100);
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_executor_checkpoint());
    TEST_ASSERT_EQUAL(1, ordinaryIrqPublications);
    TEST_ASSERT_EQUAL(1, context(0)->locals[0]);
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_executor_checkpoint());
    TEST_ASSERT_EQUAL(2, ordinaryIrqPublications);
    TEST_ASSERT_EQUAL(2, context(0)->locals[0]);
}
#endif
#endif
static void cases(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_load(scheduler_cases_sbp, sizeof scheduler_cases_sbp));
}

static void reply(uint32_t token, ErrorCode status)
{
    replyStatus = status;
    replyToken = token;
}

static void command(SchedulerCommand c)
{
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_command(c, 123, reply));
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_round());
    TEST_ASSERT_EQUAL(ERR_OK, replyStatus);
    TEST_ASSERT_EQUAL(123, replyToken);
}

static void test_fairness_and_infinite_loop(void)
{
    cases();

    for (unsigned i = 0; i < 100; i++)
    {
        TEST_ASSERT_EQUAL(ERR_OK, scheduler_round());
    }
    TEST_ASSERT_EQUAL(100, context(1)->locals[0]);
    TEST_ASSERT_EQUAL(100, context(2)->locals[0]);
    TEST_ASSERT_EQUAL(20000, context(0)->locals[0]);
    TEST_ASSERT_EQUAL(PT_DONE, context(3)->state);
    TEST_ASSERT_EQUAL(0, scheduler_wait_us());
}

static void test_time_boundary_and_wrap(void)
{
    cases();

    for (uint8_t i = 0; i < 3; i++)
    {
        context(i)->state = PT_WAITING;
        context(i)->wait_reason = WAIT_TIME;
        context(i)->wake_us = 10000;
    }
    TEST_ASSERT_EQUAL(1000, scheduler_wait_us());
    simAdvanceUs(9000);
    scheduler_round();
    TEST_ASSERT_EQUAL(PT_WAITING, context(1)->state);
    TEST_ASSERT_EQUAL(1000, scheduler_wait_us());
    simAdvanceUs(1000);
    scheduler_round();
    TEST_ASSERT_EQUAL(1, context(1)->locals[0]);
    simAdvanceUs(UINT64_MAX - hal_time_us() - 5);
    context(1)->state = PT_WAITING;
    context(1)->wait_reason = WAIT_TIME;
    context(1)->wake_us = 4;
    scheduler_round();
    TEST_ASSERT_EQUAL(PT_WAITING, context(1)->state);
    simAdvanceUs(10);
    scheduler_round();
    TEST_ASSERT_EQUAL(PT_READY, context(1)->state);
}

static void services(TopicKind kind)
{
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_load(services_sbp, sizeof services_sbp));

    for (uint8_t i = 0; i < 7; i++)
    {
        if (i != 5)
        {
            context(i)->state = PT_DONE;
        }
    }
    uint8_t local;
    TEST_ASSERT_EQUAL(ERR_OK,
                      internal_bus_declare(
                          0x0200, kind, TOPIC_FORMAT_INT, 0, OWNER_PROTOTHREAD(4), 100, 0, &local));
    scheduler_round();
    TEST_ASSERT_EQUAL(PT_WAITING, context(5)->state);
}

static void test_topic_delivery(void)
{
    services(TOPIC_KIND_EVENT);
    simAdvanceUs(20000);
    const uint32_t value = 42;
    TEST_ASSERT_EQUAL(
        ERR_OK, internal_bus_publish(0x0200, OWNER_PROTOTHREAD(4), (const uint8_t *)&value, 4));
    scheduler_round();
    TEST_ASSERT_EQUAL(PT_DONE, context(5)->state);
    TEST_ASSERT_EQUAL(2, context(5)->sp);
    TEST_ASSERT_EQUAL(42, context(5)->stack[0]);
    TEST_ASSERT_EQUAL(ERR_OK, context(5)->stack[1]);
}

static void test_topic_timeout(void)
{
    services(TOPIC_KIND_VALUE);
    simAdvanceUs(499999);
    scheduler_round();
    TEST_ASSERT_EQUAL(PT_WAITING, context(5)->state);
    simAdvanceUs(1);
    scheduler_round();
    TEST_ASSERT_EQUAL(PT_DONE, context(5)->state);
    TEST_ASSERT_EQUAL(IO_TIMEOUT, context(5)->stack[1]);
}

static void test_operations_and_late_completion(void)
{
    cases();
    uint16_t old;
    uint16_t next;
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_wait_operation(1, 100000, &old));
    simAdvanceUs(5000);
    HalCompletion done = {old, ERR_OK, 7};
    TEST_ASSERT_EQUAL(ERR_OK,
                      scheduler_operation_done(done.operation_id, done.status, done.length));
    TEST_ASSERT_EQUAL(PT_READY, context(1)->state);
    TEST_ASSERT_EQUAL(7, context(1)->stack[1]);
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_wait_operation(1, 100000, &next));
    TEST_ASSERT_NOT_EQUAL(old, next);
    scheduler_operation_done(done.operation_id, done.status, done.length);
    TEST_ASSERT_EQUAL(PT_WAITING, context(1)->state);
    simAdvanceUs(100000);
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
    TEST_ASSERT_EQUAL(VM_STACK,
                      scheduler_operation_done(done.operation_id, done.status, done.length));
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
    uint8_t a;
    uint8_t b;
    uint8_t sub;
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
static void slowStop(uint8_t topic, const Event *event)
{
    (void)topic;
    (void)event;
    simAdvanceUs(15000);
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_command(CMD_STOP, 77, reply));
}

static void test_stop_at_turn_boundary_and_slow_round_log(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_load(services_sbp, sizeof services_sbp));

    for (uint8_t i = 0; i < 7; i++)
    {
        if (i != 4 && i != 5)
        {
            context(i)->state = PT_DONE;
        }
    }
    uint8_t local;
    uint8_t sub;
    internal_bus_declare(
        0x0200, TOPIC_KIND_VALUE, TOPIC_FORMAT_INT, 0, OWNER_PROTOTHREAD(4), 100, 0, &local);
    internal_bus_add_subscriber(OWNER_FLOW, SUBSCRIBER_SYSTEM_ACTION, slowStop, &sub);
    internal_bus_subscribe(0x0200, sub, NULL);
    scheduler_round();
    TEST_ASSERT_EQUAL(ERR_OK, replyStatus);
    TEST_ASSERT_EQUAL(77, replyToken);
    TEST_ASSERT_EQUAL(PT_DONE, context(5)->state);
    TEST_ASSERT_EQUAL(0, context(5)->instr_count);
    TEST_ASSERT_EQUAL(15000, context(4)->turn_us_max);
    LogRecord records[8];
    uint16_t count;
    uint32_t next;
    diagnostics_read(0, records, 8, &count, &next);
    TEST_ASSERT_GREATER_THAN(0, count);
    TEST_ASSERT_EQUAL(0xF004, records[count - 1].message_id);
}

static void test_filtered_delivery_keeps_accepted_sample(void)
{
    uint8_t local;
    uint8_t sub;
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
    simAdvanceUs(1000);
    scheduler_round();

    for (unsigned i = 0; i < 40000; i++)
    {
        uint16_t id;
        context(1)->sp = 0;
        TEST_ASSERT_EQUAL(ERR_OK, scheduler_wait_operation(1, 1000, &id));
        TEST_ASSERT_GREATER_THAN(0, id);
        TEST_ASSERT_NOT_EQUAL(timed_out, id);
        TEST_ASSERT_LESS_THAN(0x8000, id);
        TEST_ASSERT_EQUAL(ERR_OK, scheduler_operation_done(id, ERR_OK, 1));
    }
}

static void waitExactTopic40050ms(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_load(vm_acceptance_sbp, sizeof vm_acceptance_sbp));

    for (unsigned i = 0; i < 5; ++i)
    {
        if (i != 1)
        {
            context((uint8_t)i)->state = PT_DONE;
        }
    }
    uint8_t local;
    TEST_ASSERT_EQUAL(ERR_OK,
                      internal_bus_declare(400,
                                           TOPIC_KIND_EVENT,
                                           TOPIC_FORMAT_INT,
                                           UNIT_NONE,
                                           OWNER_PROTOTHREAD(4),
                                           0,
                                           0,
                                           &local));
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_round());
    TEST_ASSERT_EQUAL(PT_WAITING, context(1)->state);
    TEST_ASSERT_EQUAL(WAIT_TOPIC, context(1)->wait_reason);
    TEST_ASSERT_EQUAL(50000, context(1)->wake_us);
}

static void test_exact_topic400_event_at_20ms_resumes_waiter(void)
{
    waitExactTopic40050ms();
    simAdvanceUs(20000);
    uint32_t value = 42;
    TEST_ASSERT_EQUAL(ERR_OK,
                      internal_bus_publish(400, OWNER_PROTOTHREAD(4), (const uint8_t *)&value, 4));
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_round());
    TEST_ASSERT_EQUAL(PT_READY, context(1)->state);
    TEST_ASSERT_EQUAL(2, context(1)->sp);
    TEST_ASSERT_EQUAL(42, context(1)->stack[0]);
    TEST_ASSERT_EQUAL(ERR_OK, context(1)->stack[1]);
}

static void test_exact_topic400_timeout_at_50ms_not_before(void)
{
    waitExactTopic40050ms();
    simAdvanceUs(49999);
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_round());
    TEST_ASSERT_EQUAL(PT_WAITING, context(1)->state);
    simAdvanceUs(1);
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_round());
    TEST_ASSERT_EQUAL(PT_READY, context(1)->state);
    TEST_ASSERT_EQUAL(2, context(1)->sp);
    TEST_ASSERT_EQUAL(IO_TIMEOUT, context(1)->stack[1]);
}
#if defined(SBB_EXPERIMENT_DEADLINE_TIMER) && SBB_EXPERIMENT_DEADLINE_TIMER
static HalQueue *deadlineFixture(uint32_t delay)
{
    cases();
    uint8_t count;
    interpreter_count(&count);

    for (uint8_t pt = 0; pt < count; ++pt)
    {
        context(pt)->state = PT_DONE;
    }
    context(1)->state = PT_WAITING;
    context(1)->wait_reason = WAIT_TIME;
    context(1)->wake_us = hal_time_us() + delay;
    HalQueue *q;
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_create(1, sizeof(HalCompletion), &q));
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_deadline_start(q));
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_deadline_refresh());
    return q;
}

static void test_deadline_never_early_and_only_one_priority_resume(void)
{
    (void)deadlineFixture(1000);
    simAdvanceUs(999);
    TEST_ASSERT_FALSE(hal_deadline_pending());
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_deadline_checkpoint());
    TEST_ASSERT_EQUAL(PT_WAITING, context(1)->state);
    simAdvanceUs(1);
    TEST_ASSERT_TRUE(hal_deadline_pending());
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_deadline_checkpoint());
    TEST_ASSERT_EQUAL(1, context(1)->locals[0]);
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_deadline_checkpoint());
    TEST_ASSERT_EQUAL(1, context(1)->locals[0]);
}

static void test_deadline_full_queue_cannot_hide_expiry(void)
{
    HalQueue *q = deadlineFixture(100);
    HalCompletion filler = {42, ERR_OK, 0};
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_send(q, &filler));
    simAdvanceUs(100);
    TEST_ASSERT_TRUE(hal_deadline_pending());
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_deadline_checkpoint());
    TEST_ASSERT_EQUAL(1, context(1)->locals[0]);
}

static void test_deadline_stop_precedes_expired_user_work(void)
{
    (void)deadlineFixture(1);
    simAdvanceUs(1);
    RuntimeCommand stop = {.kind = CMD_STOP};
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_post_command(&stop));
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_deadline_checkpoint());
    TEST_ASSERT_EQUAL(PT_DONE, context(1)->state);
    TEST_ASSERT_EQUAL(0, context(1)->locals[0]);
    TEST_ASSERT_FALSE(hal_deadline_active());
}

static void test_deadline_pause_resume_keeps_absolute_wait(void)
{
    (void)deadlineFixture(1);
    RuntimeCommand pause = {.kind = CMD_PAUSE_ALL};
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_post_command(&pause));
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_deadline_checkpoint());
    simAdvanceUs(100);
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_deadline_checkpoint());
    TEST_ASSERT_EQUAL(0, context(1)->locals[0]);
    RuntimeCommand resume = {.kind = CMD_RESUME_ALL};
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_post_command(&resume));
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_deadline_checkpoint());
    TEST_ASSERT_EQUAL(1, context(1)->locals[0]);
}

static void test_deadline_stale_notification_cannot_restart_retired_program(void)
{
    (void)deadlineFixture(1);
    simAdvanceUs(1);
    scheduler_program_changed();
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_deadline_checkpoint());
    TEST_ASSERT_EQUAL(0, context(1)->locals[0]);
    TEST_ASSERT_FALSE(hal_deadline_active());
}

static void test_deadline_vm_preemption_keeps_pc_and_stack(void)
{
    cases();
    HalQueue *q;
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_create(1, sizeof(HalCompletion), &q));
    TEST_ASSERT_EQUAL(ERR_OK, hal_deadline_init(q));
    ProtothreadContext before = *context(0);
    TurnResult result;
    TEST_ASSERT_EQUAL(ERR_OK, hal_deadline_arm(hal_time_us()));
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_run_deadline_turn(0, &result, 1000, 1));
    TEST_ASSERT_EQUAL(64, context(0)->instr_count);
    ProtothreadContext interrupted = *context(0);
    *context(0) = before;
    hal_deadline_cancel();
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_run_deadline_turn(0, &result, 64, 0));
    TEST_ASSERT_EQUAL_MEMORY(&interrupted, context(0), sizeof interrupted);
}
#endif

#if defined(SBB_DIAG_DEADLINE_TRACE) && SBB_DIAG_DEADLINE_TRACE
static void test_diagnostic_wait_cannot_survive_stop_program_change_or_unload(void)
{
    cases();
    diagnostics_set_level(7, LOG_WARNING);
    diagnostics_set_level(7, LOG_INFO);
    hal_deadline_trace_poll();
    hal_deadline_trace_wait(hal_time_us() + 1000);
    command(CMD_STOP);
    TEST_ASSERT_EQUAL(0, sbb_deadline_resume_trace.current.flags);
    TEST_ASSERT_EQUAL(1, sbb_deadline_resume_trace.canceled);
    hal_deadline_trace_wait(hal_time_us() + 1000);
    scheduler_program_changed();
    TEST_ASSERT_EQUAL(0, sbb_deadline_resume_trace.current.flags);
    TEST_ASSERT_EQUAL(2, sbb_deadline_resume_trace.canceled);
    hal_deadline_trace_wait(hal_time_us() + 1000);
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_unload());
    TEST_ASSERT_EQUAL(0, sbb_deadline_resume_trace.current.flags);
    TEST_ASSERT_EQUAL(3, sbb_deadline_resume_trace.canceled);
}
#endif

#if defined(SBB_EXPERIMENT_DEADLINE_BURST_BUDGET) && SBB_EXPERIMENT_DEADLINE_BURST_BUDGET
static unsigned burstSum(void)
{
    unsigned sum = 0;

    for (uint8_t pt = 0; pt < 32; ++pt)
    {
        sum += context(pt)->locals[0];
    }
    return sum;
}

static void burstFixture(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_load(deadline_burst_sbp, sizeof deadline_burst_sbp));
    uint8_t count;
    interpreter_count(&count);
    TEST_ASSERT_EQUAL(32, count);

    for (uint8_t pt = 0; pt < 32; ++pt)
    {
        TurnResult turn;
        TEST_ASSERT_EQUAL(ERR_OK, interpreter_run_turn(pt, &turn));
        TEST_ASSERT_EQUAL(TURN_WAITING, turn);
        context(pt)->wake_us = hal_time_us() + 100;
    }
    HalQueue *q;
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_create(1, sizeof(HalCompletion), &q));
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_deadline_start(q));
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_deadline_refresh());
}

static void test_burst_never_waits_early_or_runs_without_credit(void)
{
    burstFixture();
    uint8_t credits = 7;
    uint64_t before = hal_time_us();
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_deadline_checkpoint_budget(&credits));
    TEST_ASSERT_EQUAL(before, hal_time_us());
    TEST_ASSERT_EQUAL(7, credits);
    TEST_ASSERT_EQUAL(0, burstSum());
    simAdvanceUs(100);
    credits = 8;
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, scheduler_deadline_checkpoint_budget(&credits));
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, scheduler_deadline_checkpoint_budget(NULL));
    credits = 0;
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_deadline_checkpoint_budget(&credits));
    TEST_ASSERT_EQUAL(0, burstSum());
}

static void test_burst_shares_credit_and_prioritizes_oldest_absolute_deadline(void)
{
    burstFixture();

    for (uint8_t pt = 2; pt < 32; ++pt)
    {
        context(pt)->wake_us = hal_time_us() + 2000;
    }
    context(1)->wake_us = hal_time_us() + 50;
    scheduler_deadline_refresh();
    simAdvanceUs(100);
    uint8_t credits = 1;
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_deadline_checkpoint_budget(&credits));
    TEST_ASSERT_EQUAL(0, credits);
    TEST_ASSERT_EQUAL(1, context(1)->locals[0]);
    TEST_ASSERT_EQUAL(0, context(0)->locals[0]);
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_deadline_checkpoint_budget(&credits));
    TEST_ASSERT_EQUAL(1, burstSum());
    credits = 1;
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_deadline_checkpoint_budget(&credits));
    TEST_ASSERT_EQUAL(1, context(0)->locals[0]);
    TEST_ASSERT_EQUAL(2, burstSum());
}

static void test_burst_visits_each_context_once_and_does_not_starve_32_waiters(void)
{
    burstFixture();
    simAdvanceUs(100);
    uint8_t credits = 7;
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_deadline_checkpoint_budget(&credits));
    TEST_ASSERT_EQUAL(0, credits);
    TEST_ASSERT_EQUAL(7, burstSum());

    for (uint8_t pt = 0; pt < 32; ++pt)
    {
        TEST_ASSERT_LESS_OR_EQUAL(1, context(pt)->locals[0]);
        TEST_ASSERT_LESS_OR_EQUAL(SBB_DEADLINE_URGENT_INSTRUCTIONS, context(pt)->instr_count);
    }

    for (unsigned pass = 0; pass < 4; ++pass)
    {
        credits = 7;
        TEST_ASSERT_EQUAL(ERR_OK, scheduler_deadline_checkpoint_budget(&credits));
    }

    for (uint8_t pt = 0; pt < 32; ++pt)
    {
        TEST_ASSERT_GREATER_OR_EQUAL(1, context(pt)->locals[0]);
    }
    TEST_ASSERT_LESS_OR_EQUAL(35, burstSum());
}

static void test_burst_zero_credit_still_processes_stop_and_retires_waiters(void)
{
    burstFixture();
    simAdvanceUs(100);
    RuntimeCommand stop = {.kind = CMD_STOP};
    scheduler_post_command(&stop);
    uint8_t credits = 0;
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_deadline_checkpoint_budget(&credits));
    TEST_ASSERT_EQUAL(0, burstSum());
    TEST_ASSERT_FALSE(hal_deadline_active());

    for (uint8_t pt = 0; pt < 32; ++pt)
    {
        TEST_ASSERT_EQUAL(PT_DONE, context(pt)->state);
    }
}

static void test_burst_pause_configuration_and_debug_guards_remain_effective(void)
{
    burstFixture();
    simAdvanceUs(100);
    RuntimeCommand pause = {.kind = CMD_PAUSE_ALL};
    scheduler_post_command(&pause);
    uint8_t credits = 7;
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_deadline_checkpoint_budget(&credits));
    TEST_ASSERT_EQUAL(7, credits);
    TEST_ASSERT_EQUAL(0, burstSum());
    RuntimeCommand resume = {.kind = CMD_RESUME_ALL};
    scheduler_post_command(&resume);
    context(0)->debug_flags |= 1;
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_deadline_checkpoint_budget(&credits));
    TEST_ASSERT_EQUAL(0, context(0)->locals[0]);
    TEST_ASSERT_EQUAL(7, burstSum());
    scheduler_configuration_hold(1);
    credits = 7;
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_deadline_checkpoint_budget(&credits));
    TEST_ASSERT_EQUAL(7, burstSum());
    TEST_ASSERT_EQUAL(7, credits);
}

static uint8_t retireAfterFirstBurstTurn(void)
{
    if (burstSum())
    {
        scheduler_program_changed();
        return 0;
    }
    return 1;
}

static void test_burst_epoch_change_between_turns_never_runs_retired_contexts(void)
{
    burstFixture();
    simAdvanceUs(100);
    scheduler_set_run_guard(retireAfterFirstBurstTurn);
    uint8_t credits = 7;
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_deadline_checkpoint_budget(&credits));
    TEST_ASSERT_EQUAL(1, burstSum());
    TEST_ASSERT_EQUAL(6, credits);
    TEST_ASSERT_FALSE(scheduler_execution_enabled());
    TEST_ASSERT_FALSE(hal_deadline_active());
}
#endif
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
static void test_fragments_preserve_full_turn_state_and_do_not_restart_instruction_budget(void)
{
    cases();
    ProtothreadContext before = *context(0);
    TurnResult result;
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_run_turn(0, &result));
    ProtothreadContext expected = *context(0);
    TEST_ASSERT_EQUAL(1000, expected.instr_count);
    *context(0) = before;
    uint8_t open = 0;
    unsigned calls = 0;

    do
    {
        TEST_ASSERT_EQUAL(ERR_OK, interpreter_run_fragment(0, &result, 16, 0, &open));
        TEST_ASSERT_LESS_OR_EQUAL(1000, context(0)->instr_count);
        TEST_ASSERT_LESS_THAN(64, ++calls);
    } while (open);
    TEST_ASSERT_EQUAL_MEMORY(&expected, context(0), sizeof expected);
    TEST_ASSERT_EQUAL(63, calls);
}

static void test_fragment_preemption_obeys_policy_and_preserves_resume(void)
{
    cases();
    HalQueue *q;
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_create(1, sizeof(HalCompletion), &q));
    TEST_ASSERT_EQUAL(ERR_OK, hal_deadline_init(q));
    ProtothreadContext before = *context(0);
    TurnResult result;
    uint8_t open = 0;
    TEST_ASSERT_EQUAL(ERR_OK, hal_deadline_arm(hal_time_us()));
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_run_fragment(0, &result, 1000, 1, &open));
#if (defined(SBB_EXPERIMENT_R2_DEADLINE_SAFEPOINTS) && SBB_EXPERIMENT_R2_DEADLINE_SAFEPOINTS) ||   \
    (defined(SBB_EXPERIMENT_R2_ORDINARY_IRQ_PREEMPT) && SBB_EXPERIMENT_R2_ORDINARY_IRQ_PREEMPT) || \
    (defined(SBB_EXPERIMENT_R2_INSTRUCTION_IRQ_POLL_ONLY) &&                                       \
     SBB_EXPERIMENT_R2_INSTRUCTION_IRQ_POLL_ONLY)
    TEST_ASSERT_EQUAL(1, context(0)->instr_count);
    TEST_ASSERT_TRUE(open);
    /* A pending alarm must not suspend an already open turn without progress. */
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_run_fragment(0, &result, 16, 1, &open));
    TEST_ASSERT_EQUAL(2, context(0)->instr_count);
#else
    TEST_ASSERT_EQUAL(SBB_RUNTIME_FRAGMENT_INSTRUCTIONS, context(0)->instr_count);
#endif
    TEST_ASSERT_TRUE(open);
    hal_deadline_cancel();
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_run_fragment(0, &result, 1000, 1, &open));
    TEST_ASSERT_FALSE(open);
    ProtothreadContext actual = *context(0);
    *context(0) = before;
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_run_turn(0, &result));
    TEST_ASSERT_EQUAL_MEMORY(&actual, context(0), sizeof actual);
}

static void test_explicit_yield_closes_logical_turn_instead_of_carrying_credit(void)
{
    cases();
    TurnResult result;
    uint8_t open = 0;
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_run_fragment(1, &result, 16, 0, &open));
    TEST_ASSERT_EQUAL(TURN_READY, result);
    TEST_ASSERT_FALSE(open);
    TEST_ASSERT_EQUAL(1, context(1)->locals[0]);
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_run_fragment(1, &result, 16, 0, &open));
    TEST_ASSERT_FALSE(open);
    TEST_ASSERT_EQUAL(2, context(1)->locals[0]);
}

static void test_executor_visits_all_32_due_contexts_and_does_not_run_early(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_load(deadline_burst_sbp, sizeof deadline_burst_sbp));

    for (uint8_t pt = 0; pt < 32; ++pt)
    {
        TurnResult result;
        TEST_ASSERT_EQUAL(ERR_OK, interpreter_run_turn(pt, &result));
        context(pt)->wake_us = hal_time_us() + 100;
    }
    HalQueue *q;
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_create(1, sizeof(HalCompletion), &q));
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_deadline_start(q));
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_deadline_refresh());
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_executor_checkpoint());

    for (uint8_t pt = 0; pt < 32; ++pt)
    {
        TEST_ASSERT_EQUAL(0, context(pt)->locals[0]);
    }
    simAdvanceUs(100);
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_executor_checkpoint());

    for (uint8_t pt = 0; pt < 32; ++pt)
    {
        TEST_ASSERT_GREATER_OR_EQUAL(1, context(pt)->locals[0]);
        TEST_ASSERT_LESS_OR_EQUAL(2, context(pt)->locals[0]);
    }
    RuntimeCommand stop = {.kind = CMD_STOP};
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_post_command(&stop));
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_executor_checkpoint());

    for (uint8_t pt = 0; pt < 32; ++pt)
    {
        TEST_ASSERT_EQUAL(PT_DONE, context(pt)->state);
    }
}
#endif
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
static void test_executor_cannot_run_until_service_context_really_started(void)
{
    cases();
    HalQueue *q;
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_create(32, sizeof(HalCompletion), &q));
    TEST_ASSERT_EQUAL(ERR_OK, runtime_services_init(q));
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_round());
    TEST_ASSERT_EQUAL(0, context(0)->locals[0]);
    TEST_ASSERT_GREATER_THAN(0, scheduler_wait_us()); /* Not a startup busy-wait. */
    runtime_services_round();
    TEST_ASSERT_TRUE(runtime_services_worker_ready());
    TEST_ASSERT_EQUAL(0, scheduler_wait_us());
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_round());
    TEST_ASSERT_GREATER_THAN(0, context(0)->locals[0]);
}
#endif
#if defined(SBB_EXPERIMENT_R2_POST_WAKE_DISPATCH) && SBB_EXPERIMENT_R2_POST_WAKE_DISPATCH
static unsigned postWakeGuards;
static unsigned postWakePublications;

static uint8_t postWakeCrossDeadline(void)
{
    if (++postWakeGuards == 2)
    {
        hal_deadline_cancel();
        simAdvanceUs(100);
    }
    return 1;
}

static void postWakePublication(uint8_t topic, const Event *event)
{
    (void)topic;
    (void)event;
    TEST_ASSERT_EQUAL(1, context(0)->locals[0]);
    ++postWakePublications;
}

static void test_newly_discovered_expiry_uses_fragment_before_ordinary_callback(void)
{
    TEST_ASSERT_EQUAL(ERR_OK,
                      interpreter_load(deadline_post_wake_sbp, sizeof deadline_post_wake_sbp));

    for (uint8_t pt = 0; pt < 2; ++pt)
    {
        TurnResult result;
        TEST_ASSERT_EQUAL(ERR_OK, interpreter_run_turn(pt, &result));
    }
    uint8_t local;
    uint8_t sub;
    TEST_ASSERT_EQUAL(
        ERR_OK,
        internal_bus_declare(
            0x0200, TOPIC_KIND_VALUE, TOPIC_FORMAT_INT, 0, OWNER_PROTOTHREAD(1), 100, 0, &local));
    TEST_ASSERT_EQUAL(ERR_OK,
                      internal_bus_add_subscriber(
                          OWNER_FLOW, SUBSCRIBER_SYSTEM_ACTION, postWakePublication, &sub));
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_subscribe(0x0200, sub, NULL));
    HalQueue *q;
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_create(1, sizeof(HalCompletion), &q));
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_deadline_start(q));
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_deadline_refresh());
    postWakeGuards = postWakePublications = 0;
    scheduler_set_run_guard(postWakeCrossDeadline);
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_round());
    TEST_ASSERT_EQUAL(1, context(0)->locals[0]);
    TEST_ASSERT_EQUAL(1, postWakePublications);
    TEST_ASSERT_GREATER_THAN(0, context(2)->instr_count);
}
#endif
#if defined(SBB_EXPERIMENT_R2_DEADLINE_REENTRY) && SBB_EXPERIMENT_R2_DEADLINE_REENTRY
static void reentryDelay(uint8_t topic, const Event *event)
{
    (void)topic;
    (void)event;
    simAdvanceUs(60);
}

static void test_new_wait_of_served_context_is_admitted_without_extra_turns(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_load(deadline_reentry_sbp, sizeof deadline_reentry_sbp));

    for (uint8_t pt = 0; pt < 2; ++pt)
    {
        TurnResult result;
        TEST_ASSERT_EQUAL(ERR_OK, interpreter_run_turn(pt, &result));
        TEST_ASSERT_EQUAL(TURN_WAITING, result);
    }
    uint8_t local;
    uint8_t sub;
    TEST_ASSERT_EQUAL(
        ERR_OK,
        internal_bus_declare(
            0x0200, TOPIC_KIND_VALUE, TOPIC_FORMAT_INT, 0, OWNER_PROTOTHREAD(1), 100, 0, &local));
    TEST_ASSERT_EQUAL(
        ERR_OK,
        internal_bus_add_subscriber(OWNER_FLOW, SUBSCRIBER_SYSTEM_ACTION, reentryDelay, &sub));
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_subscribe(0x0200, sub, NULL));
    HalQueue *q;
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_create(1, sizeof(HalCompletion), &q));
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_deadline_start(q));
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_deadline_refresh());
    simAdvanceUs(150);
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_executor_checkpoint());
    /* Three urgent slots: timed, publisher, timed's NEW expired wait. */
    TEST_ASSERT_EQUAL(2, context(0)->locals[0]);
    TEST_ASSERT_EQUAL(PT_WAITING, context(0)->state);
    TEST_ASSERT_EQUAL(230, context(0)->wake_us);
    TEST_ASSERT_EQUAL(PT_DONE, context(1)->state);
    TEST_ASSERT_EQUAL(SBB_RUNTIME_FRAGMENT_INSTRUCTIONS,
                      context(2)->instr_count); /* Same ordinary slot, configured quantum. */
    RuntimeCommand stop = {.kind = CMD_STOP};
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_post_command(&stop));
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_executor_checkpoint());

    for (uint8_t pt = 0; pt < 3; ++pt)
    {
        TEST_ASSERT_EQUAL(PT_DONE, context(pt)->state);
    }
}
#endif
#if (defined(SBB_EXPERIMENT_R2_DEADLINE_FIRST_STEP) && SBB_EXPERIMENT_R2_DEADLINE_FIRST_STEP) ||   \
    (defined(SBB_EXPERIMENT_R2_FIRST_RESUME_DISPATCH) && SBB_EXPERIMENT_R2_FIRST_RESUME_DISPATCH)
static uint32_t firstStepPc[2];
static unsigned firstStepPublications;
static unsigned firstStepAction;

static void firstStepPublication(uint8_t topic, const Event *event)
{
    (void)topic;
    (void)event;
    /* On the old policy PT0 published while PT1 was still at its wake PC. */
    TEST_ASSERT_GREATER_THAN(firstStepPc[0], context(0)->pc);
    TEST_ASSERT_GREATER_THAN(firstStepPc[1], context(1)->pc);
    ++firstStepPublications;
    if (firstStepAction == 1)
    {
        TEST_ASSERT_EQUAL(ERR_OK, scheduler_command(CMD_STOP, 77, reply));
    }
}

static void firstStepFixture(void)
{
    TEST_ASSERT_EQUAL(ERR_OK,
                      interpreter_load(deadline_first_step_sbp, sizeof deadline_first_step_sbp));

    for (uint8_t pt = 0; pt < 2; ++pt)
    {
        TurnResult result;
        TEST_ASSERT_EQUAL(ERR_OK, interpreter_run_turn(pt, &result));
        TEST_ASSERT_EQUAL(TURN_WAITING, result);
        firstStepPc[pt] = context(pt)->pc;
    }
    firstStepPublications = firstStepAction = 0;
    uint8_t local;

    for (uint8_t pt = 0; pt < 2; ++pt)
    {
        TEST_ASSERT_EQUAL(ERR_OK,
                          internal_bus_declare((uint16_t)(0x0200 + pt),
                                               TOPIC_KIND_VALUE,
                                               TOPIC_FORMAT_INT,
                                               0,
                                               OWNER_PROTOTHREAD(pt),
                                               100,
                                               0,
                                               &local));
    }
    uint8_t sub;
    TEST_ASSERT_EQUAL(ERR_OK,
                      internal_bus_add_subscriber(
                          OWNER_FLOW, SUBSCRIBER_SYSTEM_ACTION, firstStepPublication, &sub));
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_subscribe(0x0200, sub, NULL));
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_subscribe(0x0201, sub, NULL));
    HalQueue *q;
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_create(1, sizeof(HalCompletion), &q));
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_deadline_start(q));
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_deadline_refresh());
    simAdvanceUs(100);
}

static void test_first_step_precedes_peer_publication_and_keeps_ordinary_progress(void)
{
    firstStepFixture();
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_executor_checkpoint());
    TEST_ASSERT_EQUAL(2, firstStepPublications);

    for (uint8_t pt = 0; pt < 3; ++pt)
    {
        TEST_ASSERT_EQUAL(SBB_RUNTIME_FRAGMENT_INSTRUCTIONS, context(pt)->instr_count);
    }

    for (unsigned n = 0; n < 80; ++n)
    {
        TEST_ASSERT_EQUAL(ERR_OK, scheduler_round());
    }

    for (uint8_t pt = 0; pt < 3; ++pt)
    {
        TEST_ASSERT_LESS_OR_EQUAL(1000, context(pt)->instr_count);
    }
}

static void test_first_step_stop_prevents_second_peer_remainder(void)
{
    firstStepFixture();
    firstStepAction = 1;
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_executor_checkpoint());
    TEST_ASSERT_EQUAL(1, firstStepPublications);
    TEST_ASSERT_EQUAL(ERR_OK, replyStatus);
    TEST_ASSERT_EQUAL(1, context(1)->instr_count);
    TEST_ASSERT_EQUAL(0, context(2)->instr_count);

    for (uint8_t pt = 0; pt < 3; ++pt)
    {
        TEST_ASSERT_EQUAL(PT_DONE, context(pt)->state);
    }
}

static uint8_t firstStepGate(void)
{
    if (context(0)->pc > firstStepPc[0] && context(1)->pc > firstStepPc[1])
    {
        if (firstStepAction == 2)
        {
            TEST_ASSERT_EQUAL(ERR_OK, scheduler_pause_all());
        }
        if (firstStepAction == 3)
        {
            scheduler_program_changed();
        }
        return 0;
    }
    return 1;
}

static void test_first_step_pause_between_passes_never_rewinds_or_publishes(void)
{
    firstStepFixture();
    firstStepAction = 2;
    scheduler_set_run_guard(firstStepGate);
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_executor_checkpoint());
    TEST_ASSERT_EQUAL(0, firstStepPublications);

    for (uint8_t pt = 0; pt < 2; ++pt)
    {
        TEST_ASSERT_EQUAL(1, context(pt)->instr_count);
        TEST_ASSERT_EQUAL(firstStepPc[pt] + 1, context(pt)->pc);
    }
    TEST_ASSERT_TRUE(scheduler_globally_paused());
    scheduler_set_run_guard(NULL);
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_command(CMD_RESUME_ALL, 77, reply));
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_round());
    TEST_ASSERT_EQUAL(2, firstStepPublications);
}

static void test_first_step_epoch_change_discards_local_remainders(void)
{
    firstStepFixture();
    firstStepAction = 3;
    scheduler_set_run_guard(firstStepGate);
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_executor_checkpoint());
    TEST_ASSERT_EQUAL(0, firstStepPublications);
    TEST_ASSERT_EQUAL(0, context(2)->instr_count);
    TEST_ASSERT_FALSE(scheduler_execution_enabled());
}
#endif
#if defined(SBB_EXPERIMENT_R2_DEADLINE_CONTINUATION) && SBB_EXPERIMENT_R2_DEADLINE_CONTINUATION
static void continuationFixture(void)
{
    TEST_ASSERT_EQUAL(
        ERR_OK, interpreter_load(deadline_continuation_sbp, sizeof deadline_continuation_sbp));
    TurnResult turn;
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_run_turn(0, &turn));
    TEST_ASSERT_EQUAL(TURN_WAITING, turn);
    HalQueue *q;
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_create(1, sizeof(HalCompletion), &q));
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_deadline_start(q));
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_deadline_refresh());
}

static void test_continuation_survives_round_without_full_busy_turn_and_wait_releases_it(void)
{
    continuationFixture();
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_round());
    TEST_ASSERT_EQUAL(PT_WAITING, context(0)->state);
    simAdvanceUs(100);
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_executor_checkpoint());
    TEST_ASSERT_EQUAL(SBB_RUNTIME_FRAGMENT_INSTRUCTIONS, context(0)->instr_count);
    uint16_t before = context(1)->instr_count;
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_round());
    TEST_ASSERT_EQUAL(2 * SBB_RUNTIME_FRAGMENT_INSTRUCTIONS, context(0)->instr_count);
    TEST_ASSERT_EQUAL(before + SBB_RUNTIME_FRAGMENT_INSTRUCTIONS, context(1)->instr_count);

    for (unsigned n = 0; n < 8 && context(0)->state == PT_READY; ++n)
    {
        TEST_ASSERT_EQUAL(ERR_OK, scheduler_executor_checkpoint());
    }
    TEST_ASSERT_EQUAL(1, context(0)->locals[0]);
    TEST_ASSERT_EQUAL(PT_WAITING, context(0)->state);
    uint32_t pc = context(0)->pc;
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_executor_checkpoint());
    TEST_ASSERT_EQUAL(pc, context(0)->pc);
    simAdvanceUs(100);

    for (unsigned n = 0; n < 130; ++n)
    {
        TEST_ASSERT_EQUAL(ERR_OK, scheduler_executor_checkpoint());
    }
    TEST_ASSERT_EQUAL(1000, context(0)->instr_count);
    TEST_ASSERT_FALSE(hal_deadline_active());
}

static void test_pause_withdraws_urgency_without_rewinding_continuation(void)
{
    continuationFixture();
    simAdvanceUs(100);
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_executor_checkpoint());
    uint32_t pc = context(0)->pc;
    uint16_t instructions = context(0)->instr_count;
    RuntimeCommand pause = {.kind = CMD_PAUSE_ALL};
    RuntimeCommand resume = {.kind = CMD_RESUME_ALL};
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_post_command(&pause));
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_executor_checkpoint());
    TEST_ASSERT_FALSE(hal_deadline_active());
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_post_command(&resume));
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_executor_checkpoint());
    TEST_ASSERT_EQUAL(pc, context(0)->pc);
    TEST_ASSERT_EQUAL(instructions, context(0)->instr_count);
    command(CMD_STOP);
    TEST_ASSERT_EQUAL(PT_DONE, context(0)->state);
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_executor_checkpoint());
    TEST_ASSERT_FALSE(hal_deadline_active());
}
#endif
#if defined(SBB_EXPERIMENT_SCHEDULER_COMMAND_EMPTY_HINT) &&                                        \
    SBB_EXPERIMENT_SCHEDULER_COMMAND_EMPTY_HINT
static unsigned commandSeen;
static unsigned commandAppendUntil;

static void countHintCommand(const RuntimeCommand *command)
{
    TEST_ASSERT_EQUAL(commandSeen + 1u, command->value);
    ++commandSeen;
    if (commandSeen < commandAppendUntil)
    {
        RuntimeCommand next = {.kind = CMD_SET_ROWS, .value = commandSeen + 1u};
        TEST_ASSERT_EQUAL(ERR_OK, scheduler_post_command(&next));
    }
}

static void test_command_hint_preserves_bounded_refills_and_fifo(void)
{
    commandSeen = 0;
    commandAppendUntil = 40;
    scheduler_set_command_handler(countHintCommand);
    RuntimeCommand first = {.kind = CMD_SET_ROWS, .value = 1};
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_post_command(&first));
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_round());
    TEST_ASSERT_EQUAL(16, commandSeen);
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_round());
    TEST_ASSERT_EQUAL(32, commandSeen);
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_round());
    TEST_ASSERT_EQUAL(40, commandSeen);
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_round());
    TEST_ASSERT_EQUAL(40, commandSeen);
    RuntimeCommand fresh = {.kind = CMD_SET_ROWS, .value = 41};
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_post_command(&fresh));
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_round());
    TEST_ASSERT_EQUAL(41, commandSeen);
}

static void test_command_hint_preserves_full_queue_refusal_and_no_duplicates(void)
{
    commandSeen = commandAppendUntil = 0;
    scheduler_set_command_handler(countHintCommand);

    for (unsigned i = 1; i <= 16; ++i)
    {
        RuntimeCommand command = {.kind = CMD_SET_ROWS, .value = i};
        TEST_ASSERT_EQUAL(ERR_OK, scheduler_post_command(&command));
    }
    RuntimeCommand rejected = {.kind = CMD_SET_ROWS, .value = 17};
    TEST_ASSERT_EQUAL(HAL_QUEUE_FULL, scheduler_post_command(&rejected));
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_round());
    TEST_ASSERT_EQUAL(16, commandSeen);
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_round());
    TEST_ASSERT_EQUAL(16, commandSeen);
}
#endif
int main(void)
{
    UNITY_BEGIN();
#if defined(SBB_EXPERIMENT_SCHEDULER_COMMAND_EMPTY_HINT) &&                                        \
    SBB_EXPERIMENT_SCHEDULER_COMMAND_EMPTY_HINT
    RUN_TEST(test_command_hint_preserves_bounded_refills_and_fifo);
    RUN_TEST(test_command_hint_preserves_full_queue_refusal_and_no_duplicates);
#endif
#if (defined(SBB_EXPERIMENT_R2_ORDINARY_IRQ_PREEMPT) && SBB_EXPERIMENT_R2_ORDINARY_IRQ_PREEMPT) || \
    (defined(SBB_EXPERIMENT_R2_INSTRUCTION_IRQ_POLL_ONLY) &&                                       \
     SBB_EXPERIMENT_R2_INSTRUCTION_IRQ_POLL_ONLY) ||                                               \
    (defined(SBB_EXPERIMENT_R2_POST_SERVICE_POLL) && SBB_EXPERIMENT_R2_POST_SERVICE_POLL)
    RUN_TEST(test_ordinary_irq_stops_after_syscall_before_another_publication);
#if defined(SBB_EXPERIMENT_R2_ORDINARY_IRQ_PREEMPT) && SBB_EXPERIMENT_R2_ORDINARY_IRQ_PREEMPT
    RUN_TEST(test_checkpoint_arms_new_wait_before_ordinary_fragment);
#endif
#endif
#if defined(SBB_EXPERIMENT_R2_POST_WAKE_DISPATCH) && SBB_EXPERIMENT_R2_POST_WAKE_DISPATCH
    RUN_TEST(test_newly_discovered_expiry_uses_fragment_before_ordinary_callback);
#endif
#if defined(SBB_EXPERIMENT_R2_DEADLINE_REENTRY) && SBB_EXPERIMENT_R2_DEADLINE_REENTRY
    RUN_TEST(test_new_wait_of_served_context_is_admitted_without_extra_turns);
#endif
#if (defined(SBB_EXPERIMENT_R2_DEADLINE_FIRST_STEP) && SBB_EXPERIMENT_R2_DEADLINE_FIRST_STEP) ||   \
    (defined(SBB_EXPERIMENT_R2_FIRST_RESUME_DISPATCH) && SBB_EXPERIMENT_R2_FIRST_RESUME_DISPATCH)
    RUN_TEST(test_first_step_precedes_peer_publication_and_keeps_ordinary_progress);
    RUN_TEST(test_first_step_stop_prevents_second_peer_remainder);
    RUN_TEST(test_first_step_pause_between_passes_never_rewinds_or_publishes);
    RUN_TEST(test_first_step_epoch_change_discards_local_remainders);
#endif
#if defined(SBB_EXPERIMENT_R2_DEADLINE_CONTINUATION) && SBB_EXPERIMENT_R2_DEADLINE_CONTINUATION
    RUN_TEST(test_continuation_survives_round_without_full_busy_turn_and_wait_releases_it);
    RUN_TEST(test_pause_withdraws_urgency_without_rewinding_continuation);
#endif
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
    RUN_TEST(test_executor_cannot_run_until_service_context_really_started);
    RUN_TEST(test_fragments_preserve_full_turn_state_and_do_not_restart_instruction_budget);
    RUN_TEST(test_fragment_preemption_obeys_policy_and_preserves_resume);
    RUN_TEST(test_explicit_yield_closes_logical_turn_instead_of_carrying_credit);
    RUN_TEST(test_executor_visits_all_32_due_contexts_and_does_not_run_early);
#endif
#if defined(SBB_EXPERIMENT_DEADLINE_BURST_BUDGET) && SBB_EXPERIMENT_DEADLINE_BURST_BUDGET
    RUN_TEST(test_burst_never_waits_early_or_runs_without_credit);
    RUN_TEST(test_burst_shares_credit_and_prioritizes_oldest_absolute_deadline);
    RUN_TEST(test_burst_visits_each_context_once_and_does_not_starve_32_waiters);
    RUN_TEST(test_burst_zero_credit_still_processes_stop_and_retires_waiters);
    RUN_TEST(test_burst_pause_configuration_and_debug_guards_remain_effective);
    RUN_TEST(test_burst_epoch_change_between_turns_never_runs_retired_contexts);
#endif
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
    RUN_TEST(test_exact_topic400_event_at_20ms_resumes_waiter);
    RUN_TEST(test_exact_topic400_timeout_at_50ms_not_before);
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
