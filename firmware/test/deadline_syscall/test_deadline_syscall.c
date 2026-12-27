#include "unity.h"
#include "test_support.h"
#include "hal_platform_services.h"
#include "diagnostics.h"
#include "internal_bus.h"
#include "interpreter.h"
#include "error_codes.h"
#include "sim_control.h"
#include "syscalls_sbp.h"
#include "../../platform/syscall_trace_private.h"

void setUp(void)
{
    test_reset_all();
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_init(0));
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_init());
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_init());
}

void tearDown(void)
{
}

static void enable(void)
{
    hal_deadline_trace_request(0);
    hal_deadline_trace_request(1);
    hal_deadline_trace_poll();
}

static void capture(uint8_t inside)
{
    HalQueue *q;
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_create(2, sizeof(HalCompletion), &q));
    TEST_ASSERT_EQUAL(ERR_OK, hal_deadline_init(q));
    uint64_t due = hal_time_us() + 100;
    hal_deadline_trace_wait(due);
    TEST_ASSERT_EQUAL(ERR_OK, hal_deadline_arm(due));
    if (inside)
    {
        hal_deadline_syscall_enter(3, 1234, 17);
    }
    simAdvanceUs(100);
    TEST_ASSERT_TRUE(hal_deadline_pending());
    hal_deadline_ack();
    hal_deadline_trace_ready();
    simAdvanceUs(10);
    if (inside)
    {
        hal_deadline_syscall_exit(); /* IRQ context survives exit before resume. */
    }
    hal_deadline_trace_resume();
    TEST_ASSERT_EQUAL(1, sbb_deadline_syscall_trace.version);
    TEST_ASSERT_EQUAL(1, sbb_deadline_resume_trace.count);
    TEST_ASSERT_EQUAL_UINT32(sbb_deadline_resume_trace.worst.irq_us,
                             sbb_deadline_syscall_trace.irq_us);
    TEST_ASSERT_EQUAL_UINT32(sbb_deadline_resume_trace.worst.deadline_us,
                             sbb_deadline_syscall_trace.deadline_us);
    UNITY_INT selectedExpected;
    if (inside)
    {
        selectedExpected = 3;
    }
    else
    {
        selectedExpected = 1;
    }
    TEST_ASSERT_EQUAL(selectedExpected, sbb_deadline_syscall_trace.flags);
    uint32_t selectedExpected2;
    if (inside)
    {
        selectedExpected2 = (4u << 16) | 17u;
    }
    else
    {
        selectedExpected2 = 0;
    }
    TEST_ASSERT_EQUAL_UINT32(selectedExpected2, sbb_deadline_syscall_trace.context_meta);
    uint32_t selectedExpected3;
    if (inside)
    {
        selectedExpected3 = 1234;
    }
    else
    {
        selectedExpected3 = 0;
    }
    TEST_ASSERT_EQUAL_UINT32(selectedExpected3, sbb_deadline_syscall_trace.vm_pc);
}

static void test_latched_syscall_is_correlated_to_irq_not_resume_context(void)
{
    enable();
    capture(1);
}

static void test_outside_syscall_cannot_reuse_previous_publication(void)
{
    enable();
    hal_deadline_syscall_enter(0, 123, 7);
    hal_deadline_syscall_exit();
    capture(0);
}

static void test_disable_during_call_still_clears_publication(void)
{
    enable();
    hal_deadline_syscall_enter(1, 99, 5);
    hal_deadline_trace_request(0);
    hal_deadline_syscall_exit();
    hal_deadline_trace_request(1);
    hal_deadline_trace_poll();
    capture(0);
}

static void test_partial_and_changed_publications_are_rejected_without_retry(void)
{
    SyscallPublication p = {0};
    uint32_t meta = 88;
    uint32_t pc = 99;
    atomic_store(&p.sequence, 1);
    atomic_store(&p.meta, 7);
    TEST_ASSERT_FALSE(syscallSnapshot(&p, 1, &meta, &pc));
    TEST_ASSERT_EQUAL(88, meta);
    TEST_ASSERT_EQUAL(99, pc);
    atomic_store(&p.sequence, 2);
    uint32_t before = atomic_load(&p.sequence);
    syscallPublish(&p, 42, 1234);
    TEST_ASSERT_FALSE(syscallSnapshot(&p, before, &meta, &pc));
    TEST_ASSERT_EQUAL(88, meta);
    TEST_ASSERT_TRUE(syscallSnapshot(&p, atomic_load(&p.sequence), &meta, &pc));
    TEST_ASSERT_EQUAL(42, meta);
    TEST_ASSERT_EQUAL(1234, pc);
}

static void test_normal_error_and_wait_paths_clear_syscall_context(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_load(syscalls_sbp, sizeof syscalls_sbp));
    enable();
    TurnResult result;
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_run_turn(0, &result));
    TEST_ASSERT_EQUAL(TURN_WAITING, result);
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_run_turn(1, &result));
    TEST_ASSERT_EQUAL(TURN_ERROR, result);
    capture(0);
}

static void test_debug_instruction_paths_clear_syscall_context(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_load(syscalls_sbp, sizeof syscalls_sbp));
    Breakpoint point = {.id = 0, .protothread = 0, .pc = 0};
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_set_breakpoint(&point));
    enable();
    TurnResult result;
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_run_turn(0, &result));
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_debug_control(0, DEBUG_RESUME));
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_run_turn(0, &result));
    TEST_ASSERT_EQUAL(TURN_WAITING, result);
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_run_turn(1, &result));
    TEST_ASSERT_EQUAL(TURN_ERROR, result);
    capture(0);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_latched_syscall_is_correlated_to_irq_not_resume_context);
    RUN_TEST(test_outside_syscall_cannot_reuse_previous_publication);
    RUN_TEST(test_disable_during_call_still_clears_publication);
    RUN_TEST(test_partial_and_changed_publications_are_rejected_without_retry);
    RUN_TEST(test_normal_error_and_wait_paths_clear_syscall_context);
    RUN_TEST(test_debug_instruction_paths_clear_syscall_context);
    return UNITY_END();
}
