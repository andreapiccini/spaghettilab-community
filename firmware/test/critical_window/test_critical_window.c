#include "unity.h"
#include "test_support.h"
#include "hal_platform_services.h"
#include "sim_control.h"
#include "error_codes.h"

static void enable(void)
{
    hal_deadline_trace_request(0);
    hal_deadline_trace_request(1);
    hal_deadline_trace_poll();
}

void setUp(void)
{
    test_reset_all();
    enable();
    hal_critical_window_program(7);
}

void tearDown(void)
{
}

static void test_clipped_nested_intervals_split_at_ready_and_are_not_additive(void)
{
    hal_deadline_trace_phase(4);
    hal_critical_window_fragment_begin(3, hal_time_us());
    hal_deadline_trace_wait(hal_time_us() + 100);
    simAdvanceUs(90);
    hal_deadline_syscall_enter(3, 44, 0x400);
    simAdvanceUs(30);
    hal_deadline_trace_ready();
    simAdvanceUs(20);
    hal_deadline_syscall_exit();
    simAdvanceUs(10);
    hal_critical_window_fragment_end(hal_time_us());
    hal_deadline_trace_phase(13);
    simAdvanceUs(10);
    hal_deadline_trace_resume();
    const volatile HalCriticalWindowSample *s = &sbb_critical_window_trace.worst;
    TEST_ASSERT_EQUAL(1, sbb_critical_window_trace.version);
    TEST_ASSERT_EQUAL(7, s->program_epoch);
    TEST_ASSERT_EQUAL(60, s->resume_us - s->deadline_us);
    TEST_ASSERT_EQUAL(50, s->phase_us[4]);
    TEST_ASSERT_EQUAL(10, s->phase_us[13]);
    TEST_ASSERT_EQUAL(50, s->other_vm_us);
    TEST_ASSERT_EQUAL(3, s->fragment_pt);
    TEST_ASSERT_EQUAL(100, s->fragment_begin_us);
    TEST_ASSERT_EQUAL(50, s->fragment_max_us);
    TEST_ASSERT_EQUAL(20, s->syscall_pre_us);
    TEST_ASSERT_EQUAL(20, s->syscall_post_us);
    TEST_ASSERT_EQUAL(40, s->syscall_max_us);
    TEST_ASSERT_EQUAL(100, s->syscall_begin_us);
    TEST_ASSERT_EQUAL(140, s->syscall_end_us);
    TEST_ASSERT_EQUAL(44, s->syscall_pc);
    TEST_ASSERT_EQUAL((4u << 16) | 0x400, s->syscall_meta);
    TEST_ASSERT_EQUAL((1u << 16) | 1u, s->counts);
    TEST_ASSERT_EQUAL(3, s->flags);
}

static void test_new_program_replaces_retired_worst_and_ids_do_not_repeat(void)
{
    hal_deadline_trace_wait(hal_time_us() + 1);
    simAdvanceUs(10);
    hal_deadline_trace_ready();
    simAdvanceUs(100);
    hal_deadline_trace_resume();
    uint32_t first = sbb_critical_window_trace.worst.id;
    TEST_ASSERT_EQUAL(7, sbb_critical_window_trace.worst.program_epoch);
    hal_critical_window_program(8);
    TEST_ASSERT_EQUAL(7, sbb_critical_window_trace.worst.program_epoch);
    hal_deadline_trace_wait(hal_time_us() + 1);
    simAdvanceUs(2);
    hal_deadline_trace_ready();
    hal_deadline_trace_resume();
    TEST_ASSERT_EQUAL(8, sbb_critical_window_trace.worst.program_epoch);
    TEST_ASSERT_NOT_EQUAL(first, sbb_critical_window_trace.worst.id);
    TEST_ASSERT_EQUAL(1, sbb_critical_window_trace.worst.resume_us -
                             sbb_critical_window_trace.worst.deadline_us);
}

static void test_cancel_never_completes_retired_wait_and_missing_ready_is_invalid(void)
{
    hal_deadline_trace_wait(hal_time_us() + 10);
    hal_deadline_trace_cancel();
    simAdvanceUs(20);
    hal_deadline_trace_resume();
    TEST_ASSERT_EQUAL(1, sbb_critical_window_trace.canceled);
    TEST_ASSERT_EQUAL(0, sbb_critical_window_trace.worst.id);
    hal_deadline_trace_wait(hal_time_us() + 10);
    simAdvanceUs(20);
    hal_deadline_trace_resume();
    TEST_ASSERT_EQUAL(1, sbb_critical_window_trace.invalid);
    TEST_ASSERT_EQUAL(0, sbb_critical_window_trace.worst.id);
}

static void test_wrap_saturation_unknown_phase_and_armed_marker_are_explicit(void)
{
    simAdvanceUs(0xfffffff0u);
    hal_deadline_trace_phase(4);
    uint64_t due = hal_time_us() + 32;
    hal_deadline_trace_wait(due);
    HalQueue *q;
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_create(2, sizeof(HalCompletion), &q));
    TEST_ASSERT_EQUAL(ERR_OK, hal_deadline_init(q));
    TEST_ASSERT_EQUAL(ERR_OK, hal_deadline_arm(due));
    simAdvanceUs(40);
    hal_deadline_trace_ready();
    simAdvanceUs(8);
    hal_deadline_trace_resume();
    TEST_ASSERT_EQUAL(16, sbb_critical_window_trace.worst.resume_us -
                              sbb_critical_window_trace.worst.deadline_us);
    TEST_ASSERT_TRUE(sbb_critical_window_trace.worst.flags & 4u);
    enable();
    hal_deadline_trace_phase(4);
    hal_deadline_trace_wait(hal_time_us() + 1);
    simAdvanceUs(70000);
    hal_deadline_trace_ready();
    hal_deadline_trace_resume();
    TEST_ASSERT_EQUAL(65535, sbb_critical_window_trace.worst.phase_us[4]);
    TEST_ASSERT_TRUE(sbb_critical_window_trace.worst.flags & 8u);
    enable();
    hal_deadline_trace_phase(99);
    hal_deadline_trace_wait(hal_time_us() + 1);
    simAdvanceUs(3);
    hal_deadline_trace_ready();
    hal_deadline_trace_resume();
    TEST_ASSERT_TRUE(sbb_critical_window_trace.worst.flags & 16u);
    TEST_ASSERT_GREATER_THAN(0, sbb_critical_window_trace.invalid);
}

static void test_frame_crossing_first_instruction_is_clipped_and_not_counted_twice(void)
{
    hal_deadline_trace_phase(13);
    hal_deadline_trace_wait(hal_time_us() + 10);
    simAdvanceUs(10);
    hal_deadline_trace_ready();
    hal_critical_window_fragment_begin(2, hal_time_us());
    simAdvanceUs(5);
    hal_deadline_trace_resume();
    uint32_t count = sbb_critical_window_trace.worst.counts;
    simAdvanceUs(10);
    hal_critical_window_fragment_end(hal_time_us());
    TEST_ASSERT_EQUAL(5, sbb_critical_window_trace.worst.other_vm_us);
    TEST_ASSERT_EQUAL(count, sbb_critical_window_trace.worst.counts);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_clipped_nested_intervals_split_at_ready_and_are_not_additive);
    RUN_TEST(test_new_program_replaces_retired_worst_and_ids_do_not_repeat);
    RUN_TEST(test_cancel_never_completes_retired_wait_and_missing_ready_is_invalid);
    RUN_TEST(test_wrap_saturation_unknown_phase_and_armed_marker_are_explicit);
    RUN_TEST(test_frame_crossing_first_instruction_is_clipped_and_not_counted_twice);
    return UNITY_END();
}
