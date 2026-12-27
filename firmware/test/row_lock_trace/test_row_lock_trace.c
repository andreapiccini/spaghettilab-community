#include "unity.h"
#include "test_support.h"
#include "hal_platform_services.h"
#include "sim_control.h"
#include "diagnostics.h"
#include "error_codes.h"
#if defined(SBB_SIM_THREADS) && SBB_SIM_THREADS
#include <stdatomic.h>
#endif
static HalLock *watched;
static HalLock *other;

static void enable(void)
{
    hal_deadline_trace_request(0);
    hal_deadline_trace_request(1);
    hal_deadline_trace_poll();
    hal_critical_window_program(7);
}

void setUp(void)
{
    test_reset_all();
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_init(0));
    HalQueue *queue;
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_create(4, sizeof(HalCompletion), &queue));
    TEST_ASSERT_EQUAL(ERR_OK, hal_runtime_bind(queue));
    HalCompletion event;
    (void)hal_runtime_receive(queue, &event, 0);
    TEST_ASSERT_TRUE(hal_runtime_trace_owner());
    TEST_ASSERT_EQUAL(ERR_OK, hal_lock_create(&watched));
    TEST_ASSERT_EQUAL(ERR_OK, hal_lock_create(&other));
    TEST_ASSERT_EQUAL(ERR_OK, hal_row_lock_trace_watch(watched));
    enable();
}

void tearDown(void)
{
    simReset();
}
#if defined(SBB_SIM_THREADS) && SBB_SIM_THREADS
static atomic_uint request;
static atomic_uint held;
static atomic_uint finished;
static atomic_uint error;

static void holder(void)
{
    if (atomic_exchange(&request, 0))
    {
        if (hal_lock(watched) != ERR_OK)
        {
            atomic_store(&error, 1);
        }
        atomic_store(&held, 1);
        simAdvanceUs(3000);
        if (hal_unlock(watched) != ERR_OK)
        {
            atomic_store(&error, 1);
        }
        atomic_store(&finished, 1);
    }
    else
    {
        simAdvanceUs(100);
    }
}

static void test_real_holder_release_and_wait_are_correlated_across_threads(void)
{
    atomic_store(&request, 0);
    atomic_store(&held, 0);
    atomic_store(&finished, 0);
    atomic_store(&error, 0);
    TEST_ASSERT_EQUAL(ERR_OK, hal_context_create(holder, CONTEXT_COMM, GROUP_SYSTEM, 3, 4096));
    unsigned matched = 0;

    for (unsigned trial = 0; trial < 16; ++trial)
    {
        enable();
        atomic_store(&held, 0);
        atomic_store(&finished, 0);
        hal_deadline_trace_wait(hal_time_us() + 100);
        atomic_store(&request, 1);
        uint64_t limit = hal_time_us() + 1000000;

        while (!atomic_load(&held) && hal_time_us() < limit)
        {
            simAdvanceUs(20);
        }
        TEST_ASSERT_TRUE(atomic_load(&held));
        TEST_ASSERT_EQUAL(ERR_OK, hal_lock(other));
        TEST_ASSERT_EQUAL(ERR_OK, hal_unlock(other));
        TEST_ASSERT_EQUAL(0, sbb_row_lock_trace.worst.wait_id);
        TEST_ASSERT_EQUAL(ERR_OK, hal_lock(watched));
        TEST_ASSERT_EQUAL(ERR_OK, hal_unlock(watched));
        hal_deadline_trace_ready();
        hal_deadline_trace_resume();
        TEST_ASSERT_EQUAL(0, atomic_load(&error));
        const volatile HalRowLockWaitSample *p = &sbb_row_lock_trace.worst;
        TEST_ASSERT_TRUE(p->flags & 1u);
        TEST_ASSERT_FALSE(p->flags & 16u);
        if (p->flags & 4u)
        {
            ++matched;
            TEST_ASSERT_TRUE(p->flags & 2u);
            TEST_ASSERT_FALSE(p->flags & 8u);
            TEST_ASSERT_EQUAL(CONTEXT_COMM + 1u, p->holder_meta & 255u);
            TEST_ASSERT_GREATER_THAN(0, p->holder_pc);
            TEST_ASSERT_LESS_OR_EQUAL(p->holder_release_us, p->wait_begin_us);
            TEST_ASSERT_LESS_OR_EQUAL(p->wait_end_us, p->holder_release_us);
        }
        else
        {
            TEST_ASSERT_TRUE(p->flags &
                             8u); /* Host preemption can miss the owner; never invent it. */
        }
        TEST_ASSERT_EQUAL(sbb_critical_window_trace.worst.id, p->wait_id);
        TEST_ASSERT_EQUAL(p->program_epoch, sbb_critical_window_trace.worst.program_epoch);
        limit = hal_time_us() + 1000000;

        while (!atomic_load(&finished) && hal_time_us() < limit)
        {
            simAdvanceUs(20);
        }
        TEST_ASSERT_TRUE(atomic_load(&finished));
    }
    TEST_ASSERT_GREATER_THAN(0, matched);
}
#else
static unsigned ownerAction;

static void owner(void)
{
    if (ownerAction == 0)
    {
        TEST_ASSERT_EQUAL(ERR_OK, hal_lock(watched));
    }
    else
    {
        TEST_ASSERT_EQUAL(ERR_OK, hal_unlock(watched));
    }
}

static void prepareOwner(void)
{
    ownerAction = 0;
    TEST_ASSERT_EQUAL(ERR_OK, hal_context_create(owner, CONTEXT_COMM, GROUP_SYSTEM, 3, 4096));
    simStep(CONTEXT_COMM);
}

static void releaseOwner(void)
{
    ownerAction = 1;
    simStep(CONTEXT_COMM);
}

/* The deterministic backend cannot block, so drive the take boundary hooks
 * around an independently scheduled holder. Native test above uses real locks. */
static void witnessedWait(void)
{
    hal_deadline_trace_wait(hal_time_us() + 20);
    prepareOwner();
    simAdvanceUs(30);
    hal_row_lock_trace_take_begin(watched, 0x111);
    simAdvanceUs(50);
    releaseOwner();
    simAdvanceUs(10);
    hal_row_lock_trace_take_end(watched, 0x111, 1);
    simAdvanceUs(10);
    hal_deadline_trace_ready();
    simAdvanceUs(10);
    hal_deadline_trace_resume();
    TEST_ASSERT_EQUAL(ERR_OK, hal_unlock(watched));
}

static void test_matching_owner_has_complete_own_window_and_release_gap(void)
{
    witnessedWait();
    const volatile HalRowLockWaitSample *p = &sbb_row_lock_trace.worst;
    TEST_ASSERT_EQUAL(7, p->flags);
    TEST_ASSERT_EQUAL(20, p->deadline_us);
    TEST_ASSERT_EQUAL(30, p->wait_begin_us);
    TEST_ASSERT_EQUAL(90, p->wait_end_us);
    TEST_ASSERT_EQUAL(0, p->holder_begin_us);
    TEST_ASSERT_EQUAL(80, p->holder_release_us);
    TEST_ASSERT_EQUAL(100, p->ready_us);
    TEST_ASSERT_EQUAL(110, p->resume_us);
    TEST_ASSERT_EQUAL(CONTEXT_COMM + 1u, p->holder_meta);
    TEST_ASSERT_EQUAL(0x111, p->waiter_pc);
    uint32_t first = p->wait_id;
    hal_deadline_trace_wait(hal_time_us() + 1);
    simAdvanceUs(1000);
    hal_deadline_trace_ready();
    hal_deadline_trace_resume();
    TEST_ASSERT_EQUAL(first, sbb_row_lock_trace.worst.wait_id);
    TEST_ASSERT_NOT_EQUAL(first, sbb_critical_window_trace.worst.id);
    TEST_ASSERT_EQUAL(
        110, sbb_row_lock_trace.worst.resume_us); /* Never joined to the new global worst. */
}

static void secondOwner(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, hal_lock(watched));
    TEST_ASSERT_EQUAL(ERR_OK, hal_unlock(watched));
}

static void test_intervening_owner_is_marked_ambiguous_instead_of_misattributed(void)
{
    hal_deadline_trace_wait(hal_time_us() + 1);
    prepareOwner();
    simAdvanceUs(2);
    hal_row_lock_trace_take_begin(watched, 0x222);
    simAdvanceUs(5);
    releaseOwner();
    TEST_ASSERT_EQUAL(ERR_OK,
                      hal_context_create(secondOwner, CONTEXT_SYSTEM, GROUP_SYSTEM, 3, 4096));
    simStep(CONTEXT_SYSTEM);
    simAdvanceUs(5);
    hal_row_lock_trace_take_end(watched, 0x222, 1);
    hal_deadline_trace_ready();
    hal_deadline_trace_resume();
    TEST_ASSERT_TRUE(sbb_row_lock_trace.worst.flags & 8u);
    TEST_ASSERT_FALSE(sbb_row_lock_trace.worst.flags & 4u);
    TEST_ASSERT_EQUAL(0, sbb_row_lock_trace.worst.holder_release_us);
    TEST_ASSERT_EQUAL(ERR_OK, hal_unlock(watched));
}

static void test_other_lock_and_re_registration_are_excluded_and_epoch_is_not_reused(void)
{
    TEST_ASSERT_EQUAL(HAL_BUSY, hal_row_lock_trace_watch(other));
    hal_deadline_trace_wait(hal_time_us() + 1);
    simAdvanceUs(2);
    TEST_ASSERT_EQUAL(ERR_OK, hal_lock(other));
    simAdvanceUs(10);
    TEST_ASSERT_EQUAL(ERR_OK, hal_unlock(other));
    hal_deadline_trace_ready();
    hal_deadline_trace_resume();
    TEST_ASSERT_EQUAL(0, sbb_row_lock_trace.worst.wait_id);
    witnessedWait();
    uint32_t old = sbb_row_lock_trace.worst.wait_id;
    hal_critical_window_program(8);
    witnessedWait();
    TEST_ASSERT_EQUAL(8, sbb_row_lock_trace.worst.program_epoch);
    TEST_ASSERT_NOT_EQUAL(old, sbb_row_lock_trace.worst.wait_id);
}

static void test_cancel_drops_pending_and_wrap_keeps_nonnegative_intervals(void)
{
    hal_deadline_trace_wait(hal_time_us() + 1);
    prepareOwner();
    simAdvanceUs(2);
    hal_row_lock_trace_take_begin(watched, 0x333);
    hal_deadline_trace_cancel();
    releaseOwner();
    hal_row_lock_trace_take_end(watched, 0x333, 1);
    hal_deadline_trace_resume();
    TEST_ASSERT_EQUAL(0, sbb_row_lock_trace.worst.wait_id);
    TEST_ASSERT_EQUAL(1, sbb_row_lock_trace.canceled);
    TEST_ASSERT_EQUAL(ERR_OK, hal_unlock(watched));
    enable();
    simAdvanceUs(0xfffffff0u - hal_time_us());
    hal_deadline_trace_wait(hal_time_us() + 32);
    prepareOwner();
    simAdvanceUs(16);
    hal_row_lock_trace_take_begin(watched, 0x444);
    simAdvanceUs(32);
    releaseOwner();
    simAdvanceUs(8);
    hal_row_lock_trace_take_end(watched, 0x444, 1);
    hal_deadline_trace_ready();
    hal_deadline_trace_resume();
    TEST_ASSERT_EQUAL(
        40, sbb_row_lock_trace.worst.wait_end_us - sbb_row_lock_trace.worst.wait_begin_us);
    TEST_ASSERT_EQUAL(7, sbb_row_lock_trace.worst.flags);
    TEST_ASSERT_EQUAL(ERR_OK, hal_unlock(watched));
}
#endif
int main(void)
{
    UNITY_BEGIN();
#if defined(SBB_SIM_THREADS) && SBB_SIM_THREADS
    RUN_TEST(test_real_holder_release_and_wait_are_correlated_across_threads);
#else
    RUN_TEST(test_matching_owner_has_complete_own_window_and_release_gap);
    RUN_TEST(test_intervening_owner_is_marked_ambiguous_instead_of_misattributed);
    RUN_TEST(test_other_lock_and_re_registration_are_excluded_and_epoch_is_not_reused);
    RUN_TEST(test_cancel_drops_pending_and_wrap_keeps_nonnegative_intervals);
#endif
    return UNITY_END();
}
