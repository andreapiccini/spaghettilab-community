/** LOG-02: retained ring, crash journal, torn writes and factory serialization. */
#include <string.h>
#include "unity.h"
#include "test_support.h"
#include "diagnostics.h"
#include "health_supervisor.h"
#include "hal_storage.h"
#include "retained_layout.h"
#include "crc32.h"
#include "system_tables.h"
#include "sim_control.h"
#include "error_codes.h"
static LogRecord records[200];
static BlackBoxInfo info;
static uint16_t count;

void setUp(void)
{
    test_reset_all();
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_init(5));
}

void tearDown(void)
{
}

static void logValue(int n)
{
    diagnostics_log(LOG_INFO, LOG_SOURCE_SYSTEM, 0x8001, n, 0);
}

static void reboot(ResetReason reason, unsigned boot)
{
    simSetResetReason(reason);
    simRestart();
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_init((uint8_t)boot));
}

static void read_all(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_read_black_box_page(0, records, 200, &count, &info));
}

static void test_last_two_hundred_are_archived_chronologically(void)
{
    for (int i = 0; i < 237; ++i)
    {
        logValue(i);
    }
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_black_box_cause(SYS_WATCHDOG, 3));
    reboot(RESET_COMMAND, 6);
    read_all();
    TEST_ASSERT_EQUAL(200, count);
    TEST_ASSERT_EQUAL(200, info.total);
    TEST_ASSERT_EQUAL(5, info.boot_count);
    TEST_ASSERT_EQUAL(RESET_WATCHDOG, info.reason);
    TEST_ASSERT_EQUAL(SYS_WATCHDOG, info.cause);
    TEST_ASSERT_EQUAL(3, info.detail);

    for (int i = 0; i < 200; ++i)
    {
        TEST_ASSERT_EQUAL(i + 37, records[i].arg0);
    }
    ResetReason reason;
    uint16_t boot;
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_read_black_box(records, 3, &count, &reason, &boot));
    TEST_ASSERT_EQUAL(3, count);
    TEST_ASSERT_EQUAL(234, records[0].arg0);
    TEST_ASSERT_EQUAL(236, records[2].arg0);
    TEST_ASSERT_EQUAL(RESET_WATCHDOG, reason);
    TEST_ASSERT_EQUAL(5, boot);
}

static void test_filter_is_shared_and_clean_boot_never_archives(void)
{
    diagnostics_log(LOG_DEBUG, LOG_SOURCE_SYSTEM, 0x8001, 999, 0);
    logValue(1);
    simSetResetReason(RESET_COMMAND);
    simRestart();
    simStorageFailNext(1, 1, 0);
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_init(6));
    TEST_ASSERT_EQUAL(HAL_EMPTY, diagnostics_read_black_box_page(0, records, 200, &count, &info));
    TEST_ASSERT_EQUAL(HAL_IO, hal_storage_erase(PARTITION_BLACKBOX, 0, 4096));
    uint8_t zero = 0;
    TEST_ASSERT_EQUAL(HAL_IO, hal_storage_write(PARTITION_BLACKBOX, 0, &zero, 1));
    logValue(2);
    reboot(RESET_CRASH, 7);
    read_all();
    TEST_ASSERT_EQUAL(1, count);
    TEST_ASSERT_EQUAL(2, records[0].arg0);
}

static void test_previous_header_rejects_an_overwritten_uncommitted_slot(void)
{
    for (int i = 0; i < 205; ++i)
    {
        logValue(i);
    }
    uint8_t *zone;
    uint32_t size;
    hal_retained(&zone, &size);
    /* The latest header is deliberately torn after record 204 was staged. */
    zone[RETAINED_BLACKBOX_OFFSET] ^= 1;
    reboot(RESET_CRASH, 6);
    read_all();
    TEST_ASSERT_EQUAL(199, count);
    TEST_ASSERT_EQUAL(5, records[0].arg0);
    TEST_ASSERT_EQUAL(203, records[198].arg0);
}

static void test_torn_record_and_invalid_headers_are_bounded(void)
{
    for (int i = 0; i < 205; ++i)
    {
        logValue(i);
    }
    uint8_t *zone;
    uint32_t size;
    hal_retained(&zone, &size);
    zone[RETAINED_BLACKBOX_OFFSET + 32 + 4 * 20] ^= 1;
    reboot(RESET_CRASH, 6);
    read_all();
    TEST_ASSERT_EQUAL(199, count);
    TEST_ASSERT_EQUAL(203, records[198].arg0);
    /* Arbitrary retained data must not supply unchecked ring indexes. */
    hal_retained(&zone, &size);
    memset(zone + RETAINED_BLACKBOX_OFFSET, 0xff, 32);
    reboot(RESET_CRASH, 7);
    read_all();
    TEST_ASSERT_EQUAL(0, count);
    TEST_ASSERT_EQUAL(RESET_CRASH, info.reason);
}

static void test_failed_archive_keeps_old_flash_and_retries_frozen_rtc(void)
{
    logValue(1);
    reboot(RESET_CRASH, 6);
    read_all();
    TEST_ASSERT_EQUAL(1, info.generation);
    logValue(2);
    simSetResetReason(RESET_CRASH);
    simRestart();
    simStorageFailNext(1, 0, 0);
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_init(7));
    read_all();
    TEST_ASSERT_EQUAL(1, info.generation);
    TEST_ASSERT_EQUAL(1, records[0].arg0);
    logValue(999);
    reboot(RESET_COMMAND, 8);
    read_all();
    TEST_ASSERT_EQUAL(2, info.generation);
    TEST_ASSERT_EQUAL(6, info.boot_count);
    TEST_ASSERT_EQUAL(1, count);
    TEST_ASSERT_EQUAL(2, records[0].arg0);
}

static void test_journal_rotation_and_uncommitted_bank_fall_back(void)
{
    for (unsigned i = 1; i <= 5; ++i)
    {
        logValue(i);
        reboot(RESET_CRASH, i + 5);
        read_all();
        TEST_ASSERT_EQUAL(i, info.generation);
    }
    uint8_t zero[4] = {0};
    TEST_ASSERT_EQUAL(ERR_OK, hal_storage_write(PARTITION_BLACKBOX, 0, zero, sizeof zero));
    reboot(RESET_COMMAND, 11);
    read_all();
    TEST_ASSERT_EQUAL(4, info.generation);
    TEST_ASSERT_EQUAL(4, records[0].arg0);
}

static ErrorCode cleanup(void)
{
    return ERR_OK;
}

static void test_clean_health_restart_archives_confirmed_cause_and_retry_metadata(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, health_supervisor_set_cleanup(cleanup, cleanup));
    TEST_ASSERT_EQUAL(ERR_OK, health_supervisor_register(PART_RUNTIME, 1));
    simAdvanceUs(1001);
    TEST_ASSERT_EQUAL(SYS_WATCHDOG, health_supervisor_round());
    TEST_ASSERT_TRUE(simRestartRequested());
    simRestart();
    simStorageFailNext(0, 1, 0);
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_init(6));
    /* Mode consumes the health capsule after durable crash counting. */
    TEST_ASSERT_EQUAL(ERR_OK, health_supervisor_clear_reset());
    reboot(RESET_COMMAND, 7);
    read_all();
    TEST_ASSERT_EQUAL(SYS_WATCHDOG, info.cause);
    TEST_ASSERT_EQUAL(PART_RUNTIME, info.detail);
    TEST_ASSERT_TRUE(info.isolation_confirmed);
    TEST_ASSERT_EQUAL(ERR_OK, info.cleanup_error);
}

static void faultAgain(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, health_supervisor_init());
    TEST_ASSERT_EQUAL(ERR_OK, health_supervisor_set_cleanup(cleanup, cleanup));
    TEST_ASSERT_EQUAL(ERR_OK, health_supervisor_register(PART_RUNTIME, 1));
    simAdvanceUs(1001);
    TEST_ASSERT_EQUAL(SYS_WATCHDOG, health_supervisor_round());
}

static void test_stale_capsule_is_not_rearchived_but_identical_new_fault_is(void)
{
    faultAgain();
    simRestart();
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_init(6));
    read_all();
    TEST_ASSERT_EQUAL(1, info.generation);
    /* Crash-count persistence has not yet consumed the same capsule. */
    reboot(RESET_COMMAND, 7);
    read_all();
    TEST_ASSERT_EQUAL(1, info.generation);
    TEST_ASSERT_EQUAL(5, info.boot_count);
    /* A new fault at the same virtual uptime has the same capsule CRC. The
     * current-boot pending marker must distinguish it from the stale copy. */
    faultAgain();
    simRestart();
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_init(8));
    read_all();
    TEST_ASSERT_EQUAL(2, info.generation);
    TEST_ASSERT_EQUAL(7, info.boot_count);
}

static void test_factory_clear_disables_retained_writer_until_restart(void)
{
    logValue(1);
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_retained_clear());
    logValue(999);
    uint8_t *zone;
    uint32_t size;
    hal_retained(&zone, &size);

    for (unsigned i = 0; i < size; ++i)
    {
        TEST_ASSERT_EQUAL(0, zone[i]);
    }
    reboot(RESET_COMMAND, 6);
    TEST_ASSERT_EQUAL(HAL_EMPTY, diagnostics_read_black_box_page(0, records, 200, &count, &info));
}

static void test_archived_snapshot_survives_loss_of_all_retained_memory(void)
{
    logValue(42);
    reboot(RESET_CRASH, 6);
    read_all();
    TEST_ASSERT_EQUAL(1, info.generation);
    uint8_t *zone;
    uint32_t size;
    hal_retained(&zone, &size);
    memset(zone, 0, size);
    /* Preserve flash but lose RTC, as a power cycle would (sim_reset models
     * a brand-new board and intentionally erases both kinds of storage). */
    reboot(RESET_POWER_ON, 7);
    read_all();
    TEST_ASSERT_EQUAL(1, info.generation);
    TEST_ASSERT_EQUAL(42, records[0].arg0);
    TEST_ASSERT_EQUAL(RESET_CRASH, info.reason);
}

static void test_real_boot_counter_persists_and_corrupt_key_is_not_overwritten(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_boot_init());
    uint8_t bytes[4];
    uint16_t size;
    TEST_ASSERT_EQUAL(ERR_OK, hal_kv_get(SETTING_BOOT_COUNT, bytes, sizeof bytes, &size));
    TEST_ASSERT_EQUAL(1, bytes[0]);
    simRestart();
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_boot_init());
    TEST_ASSERT_EQUAL(ERR_OK, hal_kv_get(SETTING_BOOT_COUNT, bytes, sizeof bytes, &size));
    TEST_ASSERT_EQUAL(2, bytes[0]);
    bytes[0] = 0xaa;
    TEST_ASSERT_EQUAL(ERR_OK, hal_kv_set(SETTING_BOOT_COUNT, bytes, 1));
    simRestart();
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_boot_init());
    TEST_ASSERT_EQUAL(ERR_OK, hal_kv_get(SETTING_BOOT_COUNT, bytes, sizeof bytes, &size));
    TEST_ASSERT_EQUAL(1, size);
    TEST_ASSERT_EQUAL(0xaa, bytes[0]);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_archived_snapshot_survives_loss_of_all_retained_memory);
    RUN_TEST(test_stale_capsule_is_not_rearchived_but_identical_new_fault_is);
    RUN_TEST(test_last_two_hundred_are_archived_chronologically);
    RUN_TEST(test_filter_is_shared_and_clean_boot_never_archives);
    RUN_TEST(test_previous_header_rejects_an_overwritten_uncommitted_slot);
    RUN_TEST(test_torn_record_and_invalid_headers_are_bounded);
    RUN_TEST(test_failed_archive_keeps_old_flash_and_retries_frozen_rtc);
    RUN_TEST(test_journal_rotation_and_uncommitted_bank_fall_back);
    RUN_TEST(test_clean_health_restart_archives_confirmed_cause_and_retry_metadata);
    RUN_TEST(test_factory_clear_disables_retained_writer_until_restart);
    RUN_TEST(test_real_boot_counter_persists_and_corrupt_key_is_not_overwritten);
    return UNITY_END();
}
