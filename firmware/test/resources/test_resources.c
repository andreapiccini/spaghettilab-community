/** HLT-02: exact boundaries, both heaps, event contract and live watchdog. */
#include <string.h>
#include "unity.h"
#include "test_support.h"
#include "health_supervisor.h"
#include "hal_system.h"
#include "diagnostics.h"
#include "internal_bus.h"
#include "system_tables.h"
#include "sim_control.h"
#include "error_codes.h"
static uint8_t subscriber;

void setUp(void)
{
    test_reset_all();
    diagnostics_init(0);
    internal_bus_init();
    TEST_ASSERT_EQUAL(ERR_OK,
                      internal_bus_add_subscriber(LOG_SOURCE_HEALTH_SUPERVISOR,
                                                  SUBSCRIBER_PROTOTHREAD, NULL, &subscriber));
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_subscribe(TOPIC_HEALTH_WARNING, subscriber, NULL));
}

void tearDown(void)
{
}

static ErrorCode tick(void)
{
    simAdvanceUs(1000000);
    return health_supervisor_round();
}

static float value(uint16_t topic)
{
    uint8_t bytes[8], size;
    uint64_t when;
    Quality quality;
    float result;
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_read(topic, bytes, &size, &when, &quality));
    TEST_ASSERT_EQUAL(4, size);
    TEST_ASSERT_EQUAL(QUALITY_GOOD, quality);
    memcpy(&result, bytes, 4);
    return result;
}

static void event(uint16_t code, int32_t percent)
{
    Event item;
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_next_event(subscriber, &item));
    TEST_ASSERT_EQUAL(6, item.len);
    TEST_ASSERT_EQUAL(code, item.data[0] | (uint16_t)item.data[1] << 8);
    uint32_t n = 0;
    for (unsigned i = 0; i < 4; ++i)
    {
        n |= (uint32_t)item.data[2 + i] << (8 * i);
    }
    TEST_ASSERT_EQUAL(percent, (int32_t)n);
}

static void empty(void)
{
    Event item;
    TEST_ASSERT_EQUAL(BUS_EMPTY, internal_bus_next_event(subscriber, &item));
}

static void test_internal_pressure_is_not_hidden_by_free_psram(void)
{
    simSetMemoryFree(200u * 1024u * 15 / 100, 2u * 1024u * 1024u);
    TEST_ASSERT_EQUAL(ERR_OK, tick());
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 85, value(TOPIC_MEMORY_USED));
    event(LOG_MSG_MEMORY_PRESSURE, 85);
    TEST_ASSERT_EQUAL(ERR_OK, tick());
    empty(); /* no repeated warning storm */
    simSetMemoryFree(200u * 1024u, 2u * 1024u * 1024u);
    TEST_ASSERT_EQUAL(ERR_OK, tick());
    event(LOG_MSG_MEMORY_PRESSURE, 0);
    TEST_ASSERT_FALSE(simWatchdogFired());
    TEST_ASSERT_FALSE(simRestartRequested());
}

static void test_exact_boundaries_and_fractional_event_rounding(void)
{
    simSetMemoryTotal(1000, 0);
    simSetMemoryFree(200, 0);
    TEST_ASSERT_EQUAL(ERR_OK, health_supervisor_init());
    TEST_ASSERT_EQUAL(ERR_OK, tick());
    empty();
    simSetMemoryFree(199, 0);
    TEST_ASSERT_EQUAL(ERR_OK, tick());
    event(LOG_MSG_MEMORY_PRESSURE, 81);
    simSetMemoryFree(50, 0);
    TEST_ASSERT_EQUAL(ERR_OK, tick());
    empty(); /* exactly95 remains warning */
    simSetMemoryFree(49, 0);
    TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY, tick());
    event(SYS_OUT_OF_MEMORY, 96);
    TEST_ASSERT_FALSE(health_supervisor_is_stopping());
    TEST_ASSERT_FALSE(simRestartRequested());
}

static void test_psram_critical_and_error_log_then_recovery(void)
{
    simSetMemoryFree(200u * 1024u, 0);
    TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY, tick());
    event(SYS_OUT_OF_MEMORY, 100);
    TEST_ASSERT_EQUAL_FLOAT(100, value(TOPIC_MEMORY_USED));
    LogRecord records[4];
    uint16_t count;
    uint32_t next;
    diagnostics_read(0, records, 4, &count, &next);
    TEST_ASSERT_EQUAL(1, count);
    TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY, records[0].message_id);
    TEST_ASSERT_EQUAL(LOG_ERROR, records[0].level_boot & 3);
    simSetMemoryFree(200u * 1024u, 2u * 1024u * 1024u);
    TEST_ASSERT_EQUAL(ERR_OK, tick());
    event(LOG_MSG_MEMORY_PRESSURE, 0);
}

static void test_cpu_pressure_is_diagnostic_and_does_not_restart(void)
{
    simSetCpuLoad(85);
    TEST_ASSERT_EQUAL(ERR_OK, tick());
    event(LOG_MSG_CPU_PRESSURE, 85);
    TEST_ASSERT_EQUAL_FLOAT(85, value(TOPIC_CPU_LOAD));
    simSetCpuLoad(96);
    TEST_ASSERT_EQUAL(ERR_OK, tick());
    event(LOG_MSG_CPU_PRESSURE, 96);
    simSetCpuLoad(0);
    TEST_ASSERT_EQUAL(ERR_OK, tick());
    event(LOG_MSG_CPU_PRESSURE, 0);
    TEST_ASSERT_FALSE(simWatchdogFired());
    TEST_ASSERT_FALSE(health_supervisor_is_stopping());
}

static void test_capacity_math_and_poll_period(void)
{
    simSetMemoryTotal(UINT32_MAX, 0);
    simSetMemoryFree(0, 0);
    TEST_ASSERT_EQUAL(ERR_OK, health_supervisor_init());
    simAdvanceUs(999999);
    TEST_ASSERT_EQUAL(ERR_OK, health_supervisor_round());
    empty();
    simAdvanceUs(1);
    TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY, health_supervisor_round());
    event(SYS_OUT_OF_MEMORY, 100);
    simSetMemoryTotal(1000, 0);
    simSetMemoryFree(UINT32_MAX, 0);
    TEST_ASSERT_EQUAL(ERR_OK, health_supervisor_init());
    TEST_ASSERT_EQUAL(ERR_OK, tick());
    TEST_ASSERT_EQUAL_FLOAT(0, value(TOPIC_MEMORY_USED));
    simSetMemoryTotal(0, 0);
    TEST_ASSERT_EQUAL(HAL_IO, health_supervisor_init());
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_internal_pressure_is_not_hidden_by_free_psram);
    RUN_TEST(test_exact_boundaries_and_fractional_event_rounding);
    RUN_TEST(test_psram_critical_and_error_log_then_recovery);
    RUN_TEST(test_cpu_pressure_is_diagnostic_and_does_not_restart);
    RUN_TEST(test_capacity_math_and_poll_period);
    return UNITY_END();
}
