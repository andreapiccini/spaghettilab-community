/** HLT-01: actual simulated time/watchdog, one virtual hour and reset capsules. */
#include <string.h>
#include "unity.h"
#include "test_support.h"
#include "health_supervisor.h"
#include "internal_bus.h"
#include "hal_pin.h"
#include "diagnostics.h"
#include "hal_platform_services.h"
#include "hal_storage.h"
#include "sim_control.h"
#include "system_tables.h"
#include "retained_layout.h"
#include "error_codes.h"
static unsigned begins;
static unsigned polls;
static ErrorCode cleanup;

static ErrorCode begin(void)
{
    ++begins;
    return ERR_OK;
}

static ErrorCode poll(void)
{
    ++polls;
    return cleanup;
}

void setUp(void)
{
    test_reset_all();
    diagnostics_init(0);
    internal_bus_init();
    TEST_ASSERT_EQUAL(ERR_OK, health_supervisor_init());
    begins = polls = 0;
    cleanup = HAL_BUSY;
    TEST_ASSERT_EQUAL(ERR_OK, health_supervisor_set_cleanup(begin, poll));
}

void tearDown(void)
{
}

static void test_registration_and_exact_timeout_boundary(void)
{
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, health_supervisor_register(PART_COUNT, 1));
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, health_supervisor_register(PART_RUNTIME, 0));
    TEST_ASSERT_EQUAL(ERR_OK, health_supervisor_register(PART_RUNTIME, 500));
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, health_supervisor_register(PART_RUNTIME, 500));
    simAdvanceUs(500000);
    TEST_ASSERT_EQUAL(ERR_OK, health_supervisor_round());
    TEST_ASSERT_EQUAL(0, begins);
    TEST_ASSERT_EQUAL(PRG_STATE_NOT_ALLOWED, health_supervisor_register(PART_COMM, 2000));
    simAdvanceUs(1);
    TEST_ASSERT_EQUAL(SYS_WATCHDOG, health_supervisor_round());
    TEST_ASSERT_EQUAL(1, begins);
    TEST_ASSERT_FALSE(simRestartRequested());
    cleanup = ERR_OK;
    TEST_ASSERT_EQUAL(SYS_WATCHDOG, health_supervisor_round());
    TEST_ASSERT_TRUE(simRestartRequested());
    HealthResetCause cause;
    TEST_ASSERT_EQUAL(ERR_OK, health_supervisor_peek_reset(&cause));
    TEST_ASSERT_EQUAL(PART_RUNTIME, cause.part);
    TEST_ASSERT_TRUE(cause.isolated);
    TEST_ASSERT_EQUAL(ERR_OK, cause.cleanup_error);
}

static void test_one_hour_alive_has_no_restart_or_hardware_expiry(void)
{
    const uint32_t limits[] = {
        50,
        500,
        2000,
        2000,
        1000,
    };

    for (PartId part = PART_SAFETY; part < PART_COUNT; ++part)
    {
        TEST_ASSERT_EQUAL(ERR_OK, health_supervisor_register(part, limits[part]));
    }

    for (unsigned step = 0; step < 360000; ++step)
    {
        simAdvanceUs(10000);

        for (PartId part = PART_SAFETY; part < PART_COUNT; ++part)
        {
            health_supervisor_heartbeat(part);
        }
        if (step % 10 == 0)
        {
            TEST_ASSERT_EQUAL(ERR_OK, health_supervisor_round());
        }
    }
    TEST_ASSERT_FALSE(simRestartRequested());
    TEST_ASSERT_FALSE(simWatchdogFired());
    TEST_ASSERT_EQUAL(0, begins);
}

static void test_inactive_parts_need_no_heartbeat_and_new_heartbeat_cannot_undo_trip(void)
{
    health_supervisor_register(PART_COMM, 2000);
    simAdvanceUs(2000001);
    TEST_ASSERT_EQUAL(SYS_WATCHDOG, health_supervisor_round());
    health_supervisor_heartbeat(PART_COMM);
    TEST_ASSERT_EQUAL(SYS_WATCHDOG, health_supervisor_round());
    TEST_ASSERT_EQUAL(1, begins);
    HealthResetCause cause;
    health_supervisor_peek_reset(&cause);
    TEST_ASSERT_EQUAL(PART_COMM, cause.part);
}

static void test_unconfirmed_cleanup_is_bounded_and_factory_cannot_erase_cause(void)
{
    health_supervisor_register(PART_SAFETY, 50);
    simAdvanceUs(50001);
    health_supervisor_round();
    TEST_ASSERT_EQUAL(SYS_WATCHDOG, health_supervisor_clear_retained());
    simAdvanceUs(499999);
    health_supervisor_round();
    TEST_ASSERT_FALSE(simRestartRequested());
    simAdvanceUs(1);
    health_supervisor_round();
    TEST_ASSERT_TRUE(simRestartRequested());
    HealthResetCause cause;
    health_supervisor_peek_reset(&cause);
    TEST_ASSERT_FALSE(cause.isolated);
    TEST_ASSERT_EQUAL(HAL_TIMEOUT, cause.cleanup_error);
    TEST_ASSERT_EQUAL(50001, cause.time_us);
}

static void test_cleanup_failure_is_recorded_and_restart_is_not_delayed(void)
{
    health_supervisor_register(PART_RUNTIME, 1);
    cleanup = HAL_IO;
    simAdvanceUs(1001);
    health_supervisor_round();
    TEST_ASSERT_TRUE(simRestartRequested());
    HealthResetCause cause;
    health_supervisor_peek_reset(&cause);
    TEST_ASSERT_EQUAL(HAL_IO, cause.cleanup_error);
    TEST_ASSERT_FALSE(cause.isolated);
    LogRecord records[4];
    uint16_t count;
    uint32_t next;
    diagnostics_read(0, records, 4, &count, &next);
    TEST_ASSERT_EQUAL(1, count);
    TEST_ASSERT_EQUAL(SYS_WATCHDOG, records[0].message_id);
    TEST_ASSERT_EQUAL(PART_RUNTIME, records[0].arg0);
}

static void test_stalled_system_hardware_watchdog_and_long_uptime(void)
{
    simAdvanceUs(5000000000ULL);
    health_supervisor_register(PART_SYSTEM, 1000);
    health_supervisor_heartbeat(PART_SYSTEM);
    health_supervisor_round();
    simAdvanceUs(1000001);
    TEST_ASSERT_TRUE(simWatchdogFired()); /* System did not run/feed. */
}

static void test_capsule_crc_and_startup_clear_are_independent_of_future_blackbox(void)
{
    health_supervisor_register(PART_RUNTIME, 1);
    cleanup = ERR_OK;
    simAdvanceUs(1001);
    health_supervisor_round();
    uint8_t *zone;
    uint32_t size;
    hal_retained(&zone, &size);
    zone[RETAINED_BLACKBOX_OFFSET] = 77;
    HealthResetCause cause;
    TEST_ASSERT_EQUAL(ERR_OK, health_supervisor_peek_reset(&cause));
    zone[12] ^= 1;
    TEST_ASSERT_EQUAL(HAL_EMPTY, health_supervisor_peek_reset(&cause));
    zone[12] ^= 1;
    TEST_ASSERT_EQUAL(ERR_OK, health_supervisor_clear_reset());
    TEST_ASSERT_EQUAL(HAL_EMPTY, health_supervisor_peek_reset(&cause));
    TEST_ASSERT_EQUAL(77, zone[RETAINED_BLACKBOX_OFFSET]);
}

static void test_startup_failure_inhibits_outputs_without_cleanup_binding(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, health_supervisor_init());
    TEST_ASSERT_EQUAL(ERR_OK, hal_signal_write(SIGNAL_VPORT_EN, 1));
    TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY,
                      health_supervisor_force_restart(SYS_OUT_OF_MEMORY, PART_SYSTEM));
    TEST_ASSERT_TRUE(simRestartRequested());
    TEST_ASSERT_EQUAL(0, simGetSignal(SIGNAL_VPORT_EN));
    HealthResetCause cause;
    TEST_ASSERT_EQUAL(ERR_OK, health_supervisor_peek_reset(&cause));
    TEST_ASSERT_FALSE(cause.isolated);
    TEST_ASSERT_EQUAL(HAL_NOT_SUPPORTED, cause.cleanup_error);
}

static ErrorCode beginChecksAdmission(void)
{
    ++begins;
    TEST_ASSERT_TRUE(health_supervisor_is_stopping());
    TEST_ASSERT_FALSE(health_supervisor_started());
    return ERR_OK;
}

static void test_admission_guard_is_sticky_and_visible_before_cleanup(void)
{
    TEST_ASSERT_FALSE(health_supervisor_is_stopping());
    TEST_ASSERT_FALSE(health_supervisor_started());
    TEST_ASSERT_EQUAL(ERR_OK, health_supervisor_set_cleanup(beginChecksAdmission, poll));
    TEST_ASSERT_EQUAL(ERR_OK, health_supervisor_register(PART_RUNTIME, 1));
    TEST_ASSERT_EQUAL(ERR_OK, health_supervisor_round());
    TEST_ASSERT_TRUE(health_supervisor_started());
    simAdvanceUs(1001);
    TEST_ASSERT_EQUAL(SYS_WATCHDOG, health_supervisor_round());
    TEST_ASSERT_TRUE(health_supervisor_is_stopping());
    TEST_ASSERT_EQUAL(1, begins);
    health_supervisor_heartbeat(PART_RUNTIME);
    TEST_ASSERT_TRUE(health_supervisor_is_stopping());
    cleanup = ERR_OK;
    TEST_ASSERT_EQUAL(SYS_WATCHDOG, health_supervisor_round());
    TEST_ASSERT_TRUE(health_supervisor_is_stopping());
    TEST_ASSERT_FALSE(health_supervisor_started());
    TEST_ASSERT_TRUE(simRestartRequested());
}
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
#include "../../middleware/health_supervisor/atomic_heartbeat_private.h"
static atomic_uint racingStamp;

static uint64_t clockPublishingAfterSample(void)
{
    /* Timer sampled100; another core publishes101 before the reader continues. */
    atomic_store_explicit(&racingStamp, 101, memory_order_release);
    return 100;
}

static uint64_t boundaryTime;

static uint64_t fixedClock(void)
{
    return boundaryTime;
}

static void test_atomic_heartbeat_orders_snapshot_before_clock_and_preserves_timeout(void)
{
    atomic_init(&racingStamp, 99);
    TEST_ASSERT_FALSE(healthAtomicHeartbeatLate(&racingStamp, 500000, clockPublishingAfterSample));
    atomic_store(&racingStamp, 0xfffffff0u);
    boundaryTime = UINT64_C(0x100000010);
    TEST_ASSERT_FALSE(healthAtomicHeartbeatLate(&racingStamp, 32, fixedClock));
    ++boundaryTime;
    TEST_ASSERT_TRUE(healthAtomicHeartbeatLate(&racingStamp, 32, fixedClock));
}

static void test_service_and_executor_watchdogs_are_independent(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, health_supervisor_register(PART_RUNTIME, 500));
    TEST_ASSERT_EQUAL(ERR_OK, health_supervisor_service_register());
    TEST_ASSERT_EQUAL(ERR_OK, health_supervisor_round());

    for (unsigned n = 0; n < 5; ++n)
    {
        simAdvanceUs(100000);
        health_supervisor_heartbeat(PART_RUNTIME);
        TEST_ASSERT_EQUAL(ERR_OK, health_supervisor_round());
    }
    simAdvanceUs(1);
    health_supervisor_heartbeat(PART_RUNTIME);
    TEST_ASSERT_EQUAL(SYS_WATCHDOG, health_supervisor_round());
    TEST_ASSERT_EQUAL(1, begins);
}

static void test_service_progress_does_not_fabricate_executor_heartbeat(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, health_supervisor_register(PART_RUNTIME, 500));
    TEST_ASSERT_EQUAL(ERR_OK, health_supervisor_service_register());
    TEST_ASSERT_EQUAL(ERR_OK, health_supervisor_round());

    for (unsigned n = 0; n < 5; ++n)
    {
        simAdvanceUs(100000);
        health_supervisor_service_heartbeat();
        TEST_ASSERT_EQUAL(ERR_OK, health_supervisor_round());
    }
    simAdvanceUs(1);
    health_supervisor_service_heartbeat();
    TEST_ASSERT_EQUAL(SYS_WATCHDOG, health_supervisor_round());
    TEST_ASSERT_EQUAL(1, begins);
}
#endif
int main(void)
{
    UNITY_BEGIN();
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
    RUN_TEST(test_atomic_heartbeat_orders_snapshot_before_clock_and_preserves_timeout);
    RUN_TEST(test_service_and_executor_watchdogs_are_independent);
    RUN_TEST(test_service_progress_does_not_fabricate_executor_heartbeat);
#endif
    RUN_TEST(test_admission_guard_is_sticky_and_visible_before_cleanup);
    RUN_TEST(test_startup_failure_inhibits_outputs_without_cleanup_binding);
    RUN_TEST(test_registration_and_exact_timeout_boundary);
    RUN_TEST(test_one_hour_alive_has_no_restart_or_hardware_expiry);
    RUN_TEST(test_inactive_parts_need_no_heartbeat_and_new_heartbeat_cannot_undo_trip);
    RUN_TEST(test_unconfirmed_cleanup_is_bounded_and_factory_cannot_erase_cause);
    RUN_TEST(test_cleanup_failure_is_recorded_and_restart_is_not_delayed);
    RUN_TEST(test_stalled_system_hardware_watchdog_and_long_uptime);
    RUN_TEST(test_capsule_crc_and_startup_clear_are_independent_of_future_blackbox);
    return UNITY_END();
}
