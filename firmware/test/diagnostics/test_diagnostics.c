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
    for (uint32_t i = 0; i < DIAGNOSTICS_RING_RECORDS; i++) {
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
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, diagnostics_read(DIAGNOSTICS_RING_RECORDS, &r, 1,
                                                      &count, &next));
    TEST_ASSERT_EQUAL_INT32(-1, r.arg0);
}

/* LOG-01 row 3: 1000 records -> read back in time order. */
static void test_thousand_records_in_time_order(void)
{
    static LogRecord r[1000];
    for (int i = 0; i < 1000; i++) {
        sim_advance_us(1500);
        diagnostics_log(LOG_WARNING, (uint8_t)(0x80 + i % 32), 0x8000, i, 0);
    }
    uint16_t count;
    uint32_t next;
    TEST_ASSERT_EQUAL_UINT16(ERR_OK, diagnostics_read(0, r, 1000, &count, &next));
    TEST_ASSERT_EQUAL_UINT16(1000, count);
    TEST_ASSERT_EQUAL_UINT32(1000, next);
    for (int i = 1; i < 1000; i++) {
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
    uint8_t levels[32];memset(levels,LOG_INFO,sizeof levels);levels[LOG_SOURCE_POWER]=LOG_DEBUG;
    TEST_ASSERT_EQUAL(ERR_OK,diagnostics_set_levels(levels));levels[LOG_SOURCE_POWER]=LOG_ERROR;levels[31]=4;
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE,diagnostics_set_levels(levels));
    diagnostics_log(LOG_DEBUG,LOG_SOURCE_POWER,0x8001,3,0);LogRecord record;uint16_t count;uint32_t next;
    TEST_ASSERT_EQUAL(ERR_OK,diagnostics_read(0,&record,1,&count,&next));TEST_ASSERT_EQUAL(1,count);TEST_ASSERT_EQUAL(3,record.arg0);
}
static void test_reader_loss_is_not_the_same_as_total_overwrites(void)
{
    uint32_t oldest,next,overwritten,missed;uint16_t count;LogRecord record;
    for(unsigned i=0;i<4100;++i)diagnostics_log(LOG_INFO,LOG_SOURCE_SYSTEM,0x8001,(int32_t)i,0);
    TEST_ASSERT_EQUAL(ERR_OK,diagnostics_window(&oldest,&next,&overwritten));TEST_ASSERT_EQUAL(4,oldest);TEST_ASSERT_EQUAL(4100,next);TEST_ASSERT_EQUAL(4,overwritten);
    TEST_ASSERT_EQUAL(ERR_OK,diagnostics_read_detailed(0,&record,1,&count,&next,&missed));TEST_ASSERT_EQUAL(4,missed);TEST_ASSERT_EQUAL(4,record.arg0);TEST_ASSERT_EQUAL(5,next);
    TEST_ASSERT_EQUAL(ERR_OK,diagnostics_read_detailed(4099,&record,1,&count,&next,&missed));TEST_ASSERT_EQUAL(0,missed);TEST_ASSERT_EQUAL(4099,record.arg0);TEST_ASSERT_EQUAL(4100,next);
}
int main(void)
{
    UNITY_BEGIN();RUN_TEST(test_atomic_level_table_rejects_invalid_tail_before_applying_prefix);
    RUN_TEST(test_reader_loss_is_not_the_same_as_total_overwrites);
    RUN_TEST(test_debug_filtered_at_info);
    RUN_TEST(test_full_ring_overwrites_oldest);
    RUN_TEST(test_thousand_records_in_time_order);
    RUN_TEST(test_invalid_level_refused);
    return UNITY_END();
}
