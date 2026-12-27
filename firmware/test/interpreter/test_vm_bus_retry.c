/* State/lifecycle regression only. Physical timing is measured on the board. */
#include <string.h>
#include "unity.h"
#include "test_support.h"
#include "sim_control.h"
#include "diagnostics.h"
#include "internal_bus.h"
#include "interpreter.h"
#include "interpreter_private.h"
#include "device_registry.h"
#include "scheduler.h"
#include "error_codes.h"
#include "bus_retry_sbp.h"
#if defined(SBB_EXPERIMENT_VM_PUBLISH_WORKER) && SBB_EXPERIMENT_VM_PUBLISH_WORKER
#include "runtime_services.h"
#endif
#define INTEGER_NET 0x5d00u
#define BYTES_NET 0x5d01u
static uint8_t subscriber;
static unsigned stepNotices;

static void stopped(uint8_t pt, uint32_t pc, uint8_t reason)
{
    (void)pt;
    (void)pc;
    if (reason == DEBUG_HOOK_STEP)
    {
        ++stepNotices;
    }
}

void setUp(void)
{
    test_reset_all();
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_init(0));
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_init());
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_init());
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_init());
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_init(NULL));
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_load(bus_retry_sbp, sizeof bus_retry_sbp));
    uint8_t local;
    TEST_ASSERT_EQUAL(ERR_OK,
                      internal_bus_declare(INTEGER_NET,
                                           TOPIC_KIND_EVENT,
                                           TOPIC_FORMAT_INT,
                                           0,
                                           OWNER_PROTOTHREAD(0),
                                           0,
                                           0,
                                           &local));
    TEST_ASSERT_EQUAL(ERR_OK,
                      internal_bus_declare(BYTES_NET,
                                           TOPIC_KIND_EVENT,
                                           TOPIC_FORMAT_BYTES,
                                           0,
                                           OWNER_PROTOTHREAD(2),
                                           0,
                                           0,
                                           &local));
    TEST_ASSERT_EQUAL(
        ERR_OK, internal_bus_add_subscriber(OWNER_FLOW, SUBSCRIBER_PROTOTHREAD, NULL, &subscriber));
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_subscribe(INTEGER_NET, subscriber, NULL));
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_subscribe(BYTES_NET, subscriber, NULL));
    stepNotices = 0;
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_set_debug_hook(stopped));
}

void tearDown(void)
{
}

static ProtothreadContext *run(uint8_t pt, TurnResult expected)
{
    TurnResult result;
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_run_turn(pt, &result));
    TEST_ASSERT_EQUAL(expected, result);
    ProtothreadContext *ctx;
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_context(pt, &ctx));
    return ctx;
}

static void empty(void)
{
    Event event;
    TEST_ASSERT_EQUAL(BUS_EMPTY, internal_bus_next_event(subscriber, &event));
}

static void integerOnce(void)
{
    Event event;
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_next_event(subscriber, &event));
    uint32_t value = 0;
    memcpy(&value, event.data, 4);
    TEST_ASSERT_EQUAL(42, value);
    empty();
}

static void test_hal_try_preserves_ownership(void)
{
    HalLock *lock;
    TEST_ASSERT_EQUAL(ERR_OK, hal_lock_create(&lock));
    TEST_ASSERT_EQUAL(ERR_OK, hal_lock(lock));
    TEST_ASSERT_EQUAL(HAL_BUSY, hal_try_lock(lock));
    TEST_ASSERT_EQUAL(ERR_OK, hal_unlock(lock));
    TEST_ASSERT_EQUAL(ERR_OK, hal_try_lock(lock));
    TEST_ASSERT_EQUAL(HAL_BUSY, hal_try_lock(lock));
    TEST_ASSERT_EQUAL(ERR_OK, hal_unlock(lock));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, hal_try_lock(NULL));
}

static void test_busy_retains_instruction_and_peer_advances_then_exactly_one_commit(void)
{
    simTryLockBusy(3);
    ProtothreadContext *ctx = run(0, TURN_READY);
    TEST_ASSERT_EQUAL(7, ctx->pc);
    TEST_ASSERT_EQUAL(2, ctx->sp);
    TEST_ASSERT_EQUAL(INTEGER_NET, ctx->stack[0]);
    TEST_ASSERT_EQUAL(42, ctx->stack[1]);
    TEST_ASSERT_EQUAL(1, vm_bus_retry_mask);
    empty();
    TEST_ASSERT_EQUAL(1, run(1, TURN_READY)->locals[0]);

    for (unsigned i = 0; i < 2; ++i)
    {
        ctx = run(0, TURN_READY);
        TEST_ASSERT_EQUAL(7, ctx->pc);
        TEST_ASSERT_EQUAL(2, ctx->sp);
        empty();
    }
    ctx = run(0, TURN_FINISHED);
    TEST_ASSERT_EQUAL(0, ctx->sp);
    TEST_ASSERT_EQUAL(0, vm_bus_retry_mask);
    integerOnce();
}

static void test_bytes_commit_once_after_retries(void)
{
    simTryLockBusy(2);
    ProtothreadContext *ctx = run(2, TURN_READY);
    uint32_t pc = ctx->pc;
    TEST_ASSERT_EQUAL(3, ctx->sp);
    TEST_ASSERT_EQUAL(BYTES_NET, ctx->stack[0]);
    TEST_ASSERT_EQUAL(3, ctx->stack[2]);
    empty();
    ctx = run(2, TURN_READY);
    TEST_ASSERT_EQUAL(pc, ctx->pc);
    TEST_ASSERT_EQUAL(3, ctx->sp);
    empty();
    run(2, TURN_FINISHED);
    Event event;
    const uint8_t expected[3] = {
        18,
        52,
        86,
    };
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_next_event(subscriber, &event));
    TEST_ASSERT_EQUAL(3, event.len);
    TEST_ASSERT_EQUAL_MEMORY(expected, event.data, 3);
    empty();
}

static void test_breakpoint_hits_not_recounted_for_pending_instruction(void)
{
    Breakpoint point = {.id = 0, .protothread = 0, .pc = 7, .count_target = 2};
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_set_breakpoint(&point));
    simTryLockBusy(10);

    for (unsigned i = 0; i < 10; ++i)
    {
        ProtothreadContext *ctx = run(0, TURN_READY);
        TEST_ASSERT_EQUAL(0, ctx->debug_flags & 1u);
        empty();
    }
    run(0, TURN_FINISHED);
    integerOnce();
}

static void test_step_waits_for_commit_while_peer_runs(void)
{
    simTryLockBusy(2);
    run(0, TURN_READY);
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_debug_control(0, DEBUG_PAUSE));
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_debug_control(0, DEBUG_STEP));
    ProtothreadContext *ctx = run(0, TURN_READY);
    TEST_ASSERT_EQUAL(2, ctx->debug_flags);
    TEST_ASSERT_EQUAL(0, stepNotices);
    empty();
    TEST_ASSERT_EQUAL(1, run(1, TURN_READY)->locals[0]);
    ctx = run(0, TURN_WAITING);
    TEST_ASSERT_EQUAL(10, ctx->pc);
    TEST_ASSERT_EQUAL(1, ctx->debug_flags);
    TEST_ASSERT_EQUAL(1, stepNotices);
    integerOnce();
}

static void test_stop_discards_retry_without_late_publication(void)
{
    simTryLockBusy(1);
    run(0, TURN_READY);
    TEST_ASSERT_EQUAL(1, vm_bus_retry_mask);
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_stop_all());
    TEST_ASSERT_EQUAL(0, vm_bus_retry_mask);
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_round());
    empty();
}

static void test_reset_and_reload_clear_pending_attempts(void)
{
    simTryLockBusy(1);
    run(0, TURN_READY);
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_reset_context(0));
    TEST_ASSERT_EQUAL(0, vm_bus_retry_mask);
    run(0, TURN_FINISHED);
    integerOnce();
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_load(bus_retry_sbp, sizeof bus_retry_sbp));
    simTryLockBusy(1);
    run(0, TURN_READY);
    TEST_ASSERT_EQUAL(1, vm_bus_retry_mask);
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_unload());
    TEST_ASSERT_EQUAL(0, vm_bus_retry_mask);
    empty();
}
#if defined(SBB_EXPERIMENT_VM_PUBLISH_WORKER) && SBB_EXPERIMENT_VM_PUBLISH_WORKER
static void test_worker_continuation_busy_step_and_stop_are_exactly_once(void)
{
    HalQueue *queue;
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_create(32, sizeof(HalCompletion), &queue));
    TEST_ASSERT_EQUAL(ERR_OK, runtime_services_init(queue));
    runtime_services_round();
#if defined(SBB_EXPERIMENT_DEADLINE_TIMER) && SBB_EXPERIMENT_DEADLINE_TIMER
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_deadline_start(queue));
#endif
    simTryLockBusy(1);
    ProtothreadContext *ctx = run(0, TURN_WAITING);
    TEST_ASSERT_EQUAL(WAIT_PUBLICATION, ctx->wait_reason);
    TEST_ASSERT_EQUAL(10, ctx->pc);
    TEST_ASSERT_EQUAL(2, ctx->sp);
    empty();
#if defined(SBB_EXPERIMENT_DEADLINE_TIMER) && SBB_EXPERIMENT_DEADLINE_TIMER
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_deadline_refresh());
    TEST_ASSERT_FALSE(hal_deadline_active()); /* Only an untimed publication waits. */
#endif
    runtime_services_round();
    scheduler_poll_async_services();
    TEST_ASSERT_EQUAL(PT_READY, ctx->state);
    TEST_ASSERT_EQUAL(7, ctx->pc);
    TEST_ASSERT_EQUAL(2, ctx->sp);
    empty();
    runtime_services_publish_round_end();
    runtime_services_publish_round_end();
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_debug_control(0, DEBUG_PAUSE));
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_debug_control(0, DEBUG_STEP));
    ctx = run(0, TURN_WAITING);
    TEST_ASSERT_EQUAL(0, stepNotices);
    TEST_ASSERT_EQUAL(2, ctx->debug_flags);
    runtime_services_round();
    scheduler_poll_async_services();
    TEST_ASSERT_EQUAL(10, ctx->pc);
    TEST_ASSERT_EQUAL(0, ctx->sp);
    TEST_ASSERT_EQUAL(1, stepNotices);
    TEST_ASSERT_EQUAL(1, ctx->debug_flags);
    integerOnce();
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_debug_control(0, DEBUG_RESUME));
    run(0, TURN_FINISHED);
    empty();
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_reset_context(0));
    runtime_services_publish_round_end();
    runtime_services_publish_round_end();
    run(0, TURN_WAITING);
    TEST_ASSERT_EQUAL(ERR_OK, scheduler_stop_all());
    runtime_services_round();
    scheduler_poll_async_services();
    empty();
    TEST_ASSERT_EQUAL(0, vm_bus_retry_mask);
}
#endif
#if defined(SBB_EXPERIMENT_PUBLISH_PENDING_DEADLINE) && SBB_EXPERIMENT_PUBLISH_PENDING_DEADLINE
static void test_pending_deadline_defers_without_effect_then_commits_once(void)
{
    HalQueue *queue;
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_create(4, sizeof(HalCompletion), &queue));
    TEST_ASSERT_EQUAL(ERR_OK, hal_deadline_init(queue));
    TEST_ASSERT_EQUAL(ERR_OK, hal_deadline_arm(hal_time_us() + 10));
    simAdvanceUs(10);
    TEST_ASSERT_TRUE(hal_deadline_pending());
    ProtothreadContext *ctx = run(0, TURN_READY);
    TEST_ASSERT_EQUAL(7, ctx->pc);
    TEST_ASSERT_EQUAL(2, ctx->sp);
    TEST_ASSERT_EQUAL(1, vm_bus_retry_mask);
    empty();
    TEST_ASSERT_EQUAL(1, run(1, TURN_READY)->locals[0]);
    hal_deadline_ack();
    TEST_ASSERT_FALSE(hal_deadline_pending());
    ctx = run(0, TURN_FINISHED);
    TEST_ASSERT_EQUAL(0, ctx->sp);
    TEST_ASSERT_EQUAL(0, vm_bus_retry_mask);
    integerOnce();
}
#endif
int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_hal_try_preserves_ownership);
#if defined(SBB_EXPERIMENT_PUBLISH_PENDING_DEADLINE) && SBB_EXPERIMENT_PUBLISH_PENDING_DEADLINE
    RUN_TEST(test_pending_deadline_defers_without_effect_then_commits_once);
#endif
    RUN_TEST(test_busy_retains_instruction_and_peer_advances_then_exactly_one_commit);
    RUN_TEST(test_bytes_commit_once_after_retries);
    RUN_TEST(test_breakpoint_hits_not_recounted_for_pending_instruction);
    RUN_TEST(test_step_waits_for_commit_while_peer_runs);
    RUN_TEST(test_stop_discards_retry_without_late_publication);
    RUN_TEST(test_reset_and_reload_clear_pending_attempts);
#if defined(SBB_EXPERIMENT_VM_PUBLISH_WORKER) && SBB_EXPERIMENT_VM_PUBLISH_WORKER
    RUN_TEST(test_worker_continuation_busy_step_and_stop_are_exactly_once);
#endif
    return UNITY_END();
}
