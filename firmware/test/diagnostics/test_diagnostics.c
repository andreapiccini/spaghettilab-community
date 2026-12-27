/**
 * @file test_diagnostics.c
 * @brief Unit tests of the diagnostics module (the minimal log).
 *
 * Backlog: FND-01, LOG-01 (one test per acceptance row, plus read edge cases).
 */
#include "unity.h"
#include <string.h>
#include "test_support.h"
#include "sim_control.h"
#include "diagnostics.h"
#include "error_codes.h"
#include "system_tables.h"
#include "hal_platform_services.h"

void setUp(void)
{
    test_reset_all();
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, diagnostics_init(5));
}

void tearDown(void)
{
}

/* LOG-01 row 1: debug record, source at info -> nothing written. */
static void test_debug_filtered_at_info(void)
{
    LogRecord r[2];
    uint16_t count = 99;
    uint32_t next = 0;
    diagnostics_log(LOG_DEBUG, LOG_SOURCE_POWER, 0xF001, 1, 2);
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, diagnostics_read(0, r, 2, &count, &next));
    TEST_ASSERT_EQUAL_UINT16(0, count);
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, diagnostics_set_level(LOG_SOURCE_POWER, LOG_DEBUG));
    diagnostics_log(LOG_DEBUG, LOG_SOURCE_POWER, 0xF001, 1, 2);
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, diagnostics_read(0, r, 2, &count, &next));
    TEST_ASSERT_EQUAL_UINT16(1, count);
    TEST_ASSERT_EQUAL_HEX8((5u << 2) | LOG_DEBUG, r[0].level_boot);
    TEST_ASSERT_EQUAL_HEX16(0xF001, r[0].message_id);
    TEST_ASSERT_EQUAL_INT32(2, r[0].arg1);
}

/* LOG-01 row 2: full ring, new record -> oldest overwritten, lost +1. */
static void test_full_ring_overwrites_oldest(void)
{
    for (uint32_t i = 0; i < DIAGNOSTICS_RING_RECORDS; i++)
    {
        diagnostics_log(LOG_INFO, LOG_SOURCE_SYSTEM, 1, (int32_t)i, 0);
    }
    uint32_t lost = 7;
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, diagnostics_lost(&lost));
    TEST_ASSERT_EQUAL_UINT32(0, lost);
    diagnostics_log(LOG_INFO, LOG_SOURCE_SYSTEM, 1, -1, 0);
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, diagnostics_lost(&lost));
    TEST_ASSERT_EQUAL_UINT32(1, lost);
    LogRecord r;
    uint16_t count;
    uint32_t next;
    /* index 0 is gone: reading from 0 starts at the oldest (index 1). */
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, diagnostics_read(0, &r, 1, &count, &next));
    TEST_ASSERT_EQUAL_UINT16(1, count);
    TEST_ASSERT_EQUAL_INT32(1, r.arg0);
    TEST_ASSERT_EQUAL_UINT32(2, next);
    TEST_ASSERT_EQUAL_UINT16(ERR_OK,
                             diagnostics_read(DIAGNOSTICS_RING_RECORDS, &r, 1, &count, &next));
    TEST_ASSERT_EQUAL_INT32(-1, r.arg0);
}

/* LOG-01 row 3: 1000 records -> read back in time order. */
static void test_thousand_records_in_time_order(void)
{
    static LogRecord r[1000];

    for (int i = 0; i < 1000; i++)
    {
        simAdvanceUs(1500);
        diagnostics_log(LOG_WARNING, (uint8_t)(0x80 + i % 32), 0x8000, i, 0);
    }
    uint16_t count;
    uint32_t next;
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, diagnostics_read(0, r, 1000, &count, &next));
    TEST_ASSERT_EQUAL_UINT16(1000, count);
    TEST_ASSERT_EQUAL_UINT32(1000, next);

    for (int i = 1; i < 1000; i++)
    {
        TEST_ASSERT_TRUE(r[i].time_ms >= r[i - 1].time_ms);
        TEST_ASSERT_EQUAL_INT32(i, r[i].arg0);
    }
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, diagnostics_read(next, r, 10, &count, &next));
    TEST_ASSERT_EQUAL_UINT16(0, count);
}

static void test_invalid_level_refused(void)
{
    TEST_ASSERT_EQUAL_UINT16(SYS_INVALID_VALUE, diagnostics_set_level(0, (LogLevel)7));
}

static void test_atomic_level_table_rejects_invalid_tail_before_applying_prefix(void)
{
    uint8_t levels[32];
    memset(levels, LOG_INFO, sizeof levels);
    levels[LOG_SOURCE_POWER] = LOG_DEBUG;
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_set_levels(levels));
    levels[LOG_SOURCE_POWER] = LOG_ERROR;
    levels[31] = 4;
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, diagnostics_set_levels(levels));
    diagnostics_log(LOG_DEBUG, LOG_SOURCE_POWER, 0x8001, 3, 0);
    LogRecord record;
    uint16_t count;
    uint32_t next;
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_read(0, &record, 1, &count, &next));
    TEST_ASSERT_EQUAL(1, count);
    TEST_ASSERT_EQUAL(3, record.arg0);
}

static void test_reader_loss_is_not_the_same_as_total_overwrites(void)
{
    uint32_t oldest;
    uint32_t next;
    uint32_t overwritten;
    uint32_t missed;
    uint16_t count;
    LogRecord record;

    for (unsigned i = 0; i < 4100; ++i)
    {
        diagnostics_log(LOG_INFO, LOG_SOURCE_SYSTEM, 0x8001, (int32_t)i, 0);
    }
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_window(&oldest, &next, &overwritten));
    TEST_ASSERT_EQUAL(4, oldest);
    TEST_ASSERT_EQUAL(4100, next);
    TEST_ASSERT_EQUAL(4, overwritten);
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_read_detailed(0, &record, 1, &count, &next, &missed));
    TEST_ASSERT_EQUAL(4, missed);
    TEST_ASSERT_EQUAL(4, record.arg0);
    TEST_ASSERT_EQUAL(5, next);
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_read_detailed(4099, &record, 1, &count, &next, &missed));
    TEST_ASSERT_EQUAL(0, missed);
    TEST_ASSERT_EQUAL(4099, record.arg0);
    TEST_ASSERT_EQUAL(4100, next);
}
#if defined(SBB_DIAG_CPU_PROFILE) && SBB_DIAG_CPU_PROFILE
static void test_profile_level_snapshot_matches_filter_and_preserves_ring(void)
{
    uint32_t oldest;
    uint32_t next;
    uint32_t overwritten;
    uint32_t afterOldest;
    uint32_t afterNext;
    uint32_t afterOverwritten;
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_window(&oldest, &next, &overwritten));
    LogLevel level = LOG_ERROR;
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_profile_level(LOG_SOURCE_CAN_BRIDGE, &level));
    TEST_ASSERT_EQUAL(LOG_INFO, level);
    uint8_t table[DIAGNOSTICS_LEVEL_SOURCES];
    memset(table, LOG_INFO, sizeof table);
    table[LOG_SOURCE_CAN_BRIDGE] = LOG_WARNING;
    table[31] = LOG_DEBUG;
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_set_levels(table));
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_profile_level(LOG_SOURCE_CAN_BRIDGE, &level));
    TEST_ASSERT_EQUAL(LOG_WARNING, level);
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_profile_level(0x80, &level));
    TEST_ASSERT_EQUAL(LOG_DEBUG, level);
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_profile_level(0xff, &level));
    TEST_ASSERT_EQUAL(LOG_DEBUG, level);
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_profile_level(LOG_SOURCE_HEALTH_SUPERVISOR, &level));
    TEST_ASSERT_EQUAL(LOG_INFO, level);
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, diagnostics_profile_level(LOG_SOURCE_CAN_BRIDGE, NULL));
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_window(&afterOldest, &afterNext, &afterOverwritten));
    TEST_ASSERT_EQUAL(oldest, afterOldest);
    TEST_ASSERT_EQUAL(next, afterNext);
    TEST_ASSERT_EQUAL(overwritten, afterOverwritten);
}
#endif

#if defined(SBB_DIAG_DEADLINE_TRACE) && SBB_DIAG_DEADLINE_TRACE
static void traceOn(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_set_level(7, LOG_WARNING));
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_set_level(7, LOG_INFO));
    hal_deadline_trace_poll();
    TEST_ASSERT_EQUAL(1, sbb_deadline_lock_trace.enabled);
}

static void traceTimer(uint32_t delay)
{
    HalQueue *q = NULL;
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_create(8, sizeof(HalCompletion), &q));
    TEST_ASSERT_EQUAL(ERR_OK, hal_deadline_init(q));
    TEST_ASSERT_EQUAL(ERR_OK, hal_deadline_arm(hal_time_us() + delay));
}

static void traceSample(uint32_t delay)
{
    HalDeadlineLockSample sample;
    hal_deadline_trace_lock_begin(&sample);
    simAdvanceUs(delay);
    hal_deadline_trace_lock_end(&sample, 11, 22);
}

static void test_trace_gate_requires_explicit_off_and_runtime_apply(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_set_level(7, LOG_INFO));
    hal_deadline_trace_poll();
    TEST_ASSERT_EQUAL(0, sbb_deadline_lock_trace.enabled);
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_set_level(31, LOG_WARNING));
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_set_level(7, LOG_INFO));
    hal_deadline_trace_poll();
    TEST_ASSERT_EQUAL(0, sbb_deadline_lock_trace.enabled);
    traceOn();
    uint32_t prior = sbb_deadline_lock_trace.applied_request;
    traceTimer(1000);
    traceSample(7);
    TEST_ASSERT_EQUAL(1, sbb_deadline_lock_trace.count);
    traceOn();
    TEST_ASSERT_NOT_EQUAL(prior, sbb_deadline_lock_trace.applied_request);
    TEST_ASSERT_EQUAL(0, sbb_deadline_lock_trace.count);
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_set_level(7, LOG_WARNING));
    TEST_ASSERT_EQUAL(1, sbb_deadline_lock_trace.enabled); /* Comm cannot reset data. */
    hal_deadline_trace_poll();
    TEST_ASSERT_EQUAL(0, sbb_deadline_lock_trace.enabled);
    traceSample(7);
    TEST_ASSERT_EQUAL(0, sbb_deadline_lock_trace.count);
}

static void test_trace_bulk_validation_preserves_gate_and_levels(void)
{
    uint8_t table[32];
    memset(table, LOG_INFO, sizeof table);
    table[7] = LOG_WARNING;
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_set_levels(table));
    hal_deadline_trace_poll();
    table[7] = LOG_INFO;
    table[31] = 4;
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, diagnostics_set_levels(table));
    hal_deadline_trace_poll();
    TEST_ASSERT_EQUAL(0, sbb_deadline_lock_trace.enabled);
    table[31] = LOG_INFO;
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_set_levels(table));
    hal_deadline_trace_poll();
    TEST_ASSERT_EQUAL(1, sbb_deadline_lock_trace.enabled);
}

static void test_trace_long_startup_alarm_not_reclassified_and_cancel_excludes(void)
{
    traceOn();
    traceTimer(10000);
    simAdvanceUs(9000);
    traceSample(5);
    TEST_ASSERT_EQUAL(0, sbb_deadline_lock_trace.count);
    TEST_ASSERT_EQUAL(ERR_OK, hal_deadline_arm(hal_time_us() + 1000));
    traceSample(0);
    TEST_ASSERT_EQUAL(1, sbb_deadline_lock_trace.count);
    TEST_ASSERT_EQUAL(0, sbb_deadline_lock_trace.max_us);
    hal_deadline_cancel();
    traceSample(25);
    TEST_ASSERT_EQUAL(1, sbb_deadline_lock_trace.count);
}

static void test_trace_records_worst_wait_and_advisory_irq(void)
{
    traceOn();
    traceTimer(1000);
    uint32_t start = (uint32_t)hal_time_us();
    traceSample(1100);
    TEST_ASSERT_EQUAL(1, sbb_deadline_lock_trace.count);
    TEST_ASSERT_EQUAL(1100, sbb_deadline_lock_trace.max_us);
    TEST_ASSERT_EQUAL(start, sbb_deadline_lock_trace.begin_us);
    TEST_ASSERT_EQUAL(start + 1100, sbb_deadline_lock_trace.end_us);
    TEST_ASSERT_EQUAL(start + 1000, sbb_deadline_lock_trace.deadline_us);
    TEST_ASSERT_EQUAL(11, sbb_deadline_lock_trace.lock);
    TEST_ASSERT_EQUAL(22, sbb_deadline_lock_trace.caller_pc);
    TEST_ASSERT_EQUAL(0, sbb_deadline_lock_trace.irq_before);
    TEST_ASSERT_NOT_EQUAL(0, sbb_deadline_lock_trace.irq_after);
    traceSample(1);
    TEST_ASSERT_EQUAL(2, sbb_deadline_lock_trace.count);
    TEST_ASSERT_EQUAL(1100, sbb_deadline_lock_trace.max_us);
}

static void test_trace_wrap_and_counter_saturation_are_explicit(void)
{
    traceOn();
    simAdvanceUs(UINT32_MAX - 10u);
    traceTimer(1000);
    traceSample(25);
    TEST_ASSERT_EQUAL(25, sbb_deadline_lock_trace.max_us);
    TEST_ASSERT_EQUAL(0, sbb_deadline_lock_trace.invalid);
    sbb_deadline_lock_trace.count = UINT32_MAX;
    traceSample(1);
    TEST_ASSERT_EQUAL(UINT32_MAX, sbb_deadline_lock_trace.count);
    TEST_ASSERT_EQUAL(1, sbb_deadline_lock_trace.invalid);
}
#endif

#if defined(SBB_DIAG_DEADLINE_TRACE) && SBB_DIAG_DEADLINE_TRACE
static void test_resume_trace_correlates_runtime_steps_once(void)
{
    traceOn();
    uint32_t start = (uint32_t)hal_time_us();
    hal_deadline_trace_wait(hal_time_us() + 1000);
    traceTimer(1000);
    hal_deadline_trace_phase(9);
    simAdvanceUs(1005);
    hal_deadline_trace_ready();
    simAdvanceUs(10);
    hal_deadline_trace_phase(13);
    hal_deadline_trace_resume();
    TEST_ASSERT_EQUAL(1, sbb_deadline_resume_trace.count);
    TEST_ASSERT_EQUAL(0, sbb_deadline_resume_trace.invalid);
    TEST_ASSERT_EQUAL(start + 1000, sbb_deadline_resume_trace.worst.deadline_us);
    TEST_ASSERT_EQUAL(start + 1005, sbb_deadline_resume_trace.worst.ready_us);
    TEST_ASSERT_EQUAL(start + 1015, sbb_deadline_resume_trace.worst.resume_us);
    TEST_ASSERT_EQUAL(15, sbb_deadline_resume_trace.worst.flags);
    TEST_ASSERT_EQUAL(9, sbb_deadline_resume_trace.worst.irq_phase);
    TEST_ASSERT_EQUAL(13, sbb_deadline_resume_trace.worst.phase);
    hal_deadline_trace_resume();
    TEST_ASSERT_EQUAL(1, sbb_deadline_resume_trace.count);
}

static void test_resume_trace_cancels_and_marks_incomplete_and_early_samples(void)
{
    traceOn();
    hal_deadline_trace_wait(hal_time_us() + 10000000);
    TEST_ASSERT_EQUAL(0, sbb_deadline_resume_trace.current.flags);
    hal_deadline_trace_wait(hal_time_us() + 1000);
    hal_deadline_trace_cancel();
    TEST_ASSERT_EQUAL(1, sbb_deadline_resume_trace.canceled);
    hal_deadline_trace_resume();
    TEST_ASSERT_EQUAL(0, sbb_deadline_resume_trace.count);
    hal_deadline_trace_wait(hal_time_us() + 1000);
    hal_deadline_trace_resume();
    TEST_ASSERT_EQUAL(1, sbb_deadline_resume_trace.invalid);
    hal_deadline_trace_wait(hal_time_us() + 1000);
    hal_deadline_trace_ready();
    simAdvanceUs(1001);
    hal_deadline_trace_resume();
    TEST_ASSERT_EQUAL(2, sbb_deadline_resume_trace.invalid);
    TEST_ASSERT_EQUAL(0, sbb_deadline_resume_trace.count);
    traceOn();
    TEST_ASSERT_EQUAL(0, sbb_deadline_resume_trace.invalid);
    TEST_ASSERT_EQUAL(0, sbb_deadline_resume_trace.canceled);
}

static void test_resume_trace_wrap_and_counter_saturation_are_not_valid_new_samples(void)
{
    traceOn();
    simAdvanceUs(UINT32_MAX - 500u);
    hal_deadline_trace_wait(hal_time_us() + 1000);
    traceTimer(1000);
    simAdvanceUs(1000);
    hal_deadline_trace_ready();
    simAdvanceUs(1);
    hal_deadline_trace_resume();
    TEST_ASSERT_EQUAL(1, sbb_deadline_resume_trace.count);
    TEST_ASSERT_EQUAL(0, sbb_deadline_resume_trace.invalid);
    TEST_ASSERT_EQUAL(
        1, sbb_deadline_resume_trace.worst.resume_us - sbb_deadline_resume_trace.worst.deadline_us);
    sbb_deadline_resume_trace.count = UINT32_MAX;
    hal_deadline_trace_wait(hal_time_us() + 1);
    simAdvanceUs(1);
    hal_deadline_trace_ready();
    hal_deadline_trace_resume();
    TEST_ASSERT_EQUAL(UINT32_MAX, sbb_deadline_resume_trace.count);
    TEST_ASSERT_EQUAL(UINT32_MAX, sbb_deadline_resume_trace.invalid);
}
#endif
int main(void)
{
#if defined(SBB_DIAG_CPU_PROFILE) && SBB_DIAG_CPU_PROFILE
    LogLevel initial = LOG_DEBUG;
    if (diagnostics_profile_level(LOG_SOURCE_CAN_BRIDGE, &initial) != HAL_INVALID_PARAM ||
        initial != LOG_DEBUG)
    {
        return 1;
    }
#endif
    UNITY_BEGIN();
#if defined(SBB_DIAG_DEADLINE_TRACE) && SBB_DIAG_DEADLINE_TRACE
    RUN_TEST(test_resume_trace_correlates_runtime_steps_once);
    RUN_TEST(test_resume_trace_cancels_and_marks_incomplete_and_early_samples);
    RUN_TEST(test_resume_trace_wrap_and_counter_saturation_are_not_valid_new_samples);
    RUN_TEST(test_trace_gate_requires_explicit_off_and_runtime_apply);
    RUN_TEST(test_trace_bulk_validation_preserves_gate_and_levels);
    RUN_TEST(test_trace_long_startup_alarm_not_reclassified_and_cancel_excludes);
    RUN_TEST(test_trace_records_worst_wait_and_advisory_irq);
    RUN_TEST(test_trace_wrap_and_counter_saturation_are_explicit);
#endif
#if defined(SBB_DIAG_CPU_PROFILE) && SBB_DIAG_CPU_PROFILE
    RUN_TEST(test_profile_level_snapshot_matches_filter_and_preserves_ring);
#endif
    RUN_TEST(test_atomic_level_table_rejects_invalid_tail_before_applying_prefix);
    RUN_TEST(test_reader_loss_is_not_the_same_as_total_overwrites);
    RUN_TEST(test_debug_filtered_at_info);
    RUN_TEST(test_full_ring_overwrites_oldest);
    RUN_TEST(test_thousand_records_in_time_order);
    RUN_TEST(test_invalid_level_refused);
    return UNITY_END();
}
