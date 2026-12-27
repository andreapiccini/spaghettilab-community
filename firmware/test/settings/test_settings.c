/** SET-01 core: typed defaults, bounds, writer permissions and atomic cache. */
#include <math.h>
#include <string.h>
#include "unity.h"
#include "test_support.h"
#include "settings.h"
#include "system_tables.h"
#include "internal_bus.h"
#include "diagnostics.h"
#include "hal_storage.h"
#include "sim_control.h"
#include "error_codes.h"

void setUp(void)
{
    test_reset_all();
    diagnostics_init(0);
    internal_bus_init();
    TEST_ASSERT_EQUAL(ERR_OK, settings_init());
}

void tearDown(void)
{
}

static void test_every_default_validates(void)
{
    uint8_t bytes[32];
    uint16_t size;

    for (unsigned i = 0; i < setting_count; ++i)
    {
        TEST_ASSERT_EQUAL(ERR_OK, settings_read(setting_table[i].id, bytes, sizeof bytes, &size));
        TEST_ASSERT_EQUAL(ERR_OK, settings_validate(setting_table[i].id, bytes, size));
    }
    settings_read(SETTING_LOG_LEVELS, bytes, sizeof bytes, &size);
    TEST_ASSERT_EQUAL(32, size);

    for (unsigned i = 0; i < 32; ++i)
    {
        TEST_ASSERT_EQUAL(LOG_INFO, bytes[i]);
    }
}

static void test_factory_values_and_forbidden_writers(void)
{
    float f = .9f;
    uint8_t bytes[4];
    memcpy(bytes, &f, 4);
    TEST_ASSERT_EQUAL(SYS_KEY_NOT_ALLOWED,
                      settings_write(SETTING_CAL_CURRENT_GAIN, bytes, 4, OWNER_FLOW));
    TEST_ASSERT_EQUAL(SYS_KEY_NOT_ALLOWED,
                      settings_write(SETTING_CAL_CURRENT_GAIN, bytes, 4, LOG_SOURCE_SYSTEM));
    TEST_ASSERT_EQUAL(ERR_OK,
                      settings_write(SETTING_CAL_CURRENT_GAIN, bytes, 4, SETTINGS_FACTORY_OWNER));
    uint8_t b = 1;
    TEST_ASSERT_EQUAL(SYS_KEY_NOT_ALLOWED,
                      settings_write(SETTING_NEXT_BOOT_SAFE, &b, 1, OWNER_FLOW));
    TEST_ASSERT_EQUAL(SYS_KEY_NOT_ALLOWED,
                      settings_write(SETTING_BOOT_COUNT, bytes, 4, OWNER_FLOW));
    TEST_ASSERT_EQUAL(SYS_KEY_NOT_ALLOWED,
                      settings_write(SETTING_LED_BRIGHTNESS_PCT, &b, 1, OWNER_PROTOTHREAD(0)));
}

static void test_limits_special_enums_and_invalid_lengths(void)
{
    uint8_t v = 0;
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE,
                      settings_write(SETTING_LED_BRIGHTNESS_PCT, &v, 1, OWNER_FLOW));
    v = 100;
    TEST_ASSERT_EQUAL(ERR_OK, settings_write(SETTING_LED_BRIGHTNESS_PCT, &v, 1, OWNER_FLOW));
    v = 126;
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, settings_validate(SETTING_CAN_NODE_ID, &v, 1));
    v = 255;
    TEST_ASSERT_EQUAL(ERR_OK, settings_validate(SETTING_CAN_NODE_ID, &v, 1));
    v = 2;
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, settings_validate(SETTING_PACKAGE_ACTIVE_SLOT, &v, 1));
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, settings_validate(SETTING_BOOT_COUNT, &v, 1));
    TEST_ASSERT_EQUAL(SYS_KEY_NOT_ALLOWED, settings_validate(0x70, &v, 1));
    float f = NAN;
    uint8_t bytes[4];
    memcpy(bytes, &f, 4);
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, settings_validate(SETTING_CAL_CURRENT_GAIN, bytes, 4));
    uint8_t log[32] = {0};
    log[31] = 4;
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, settings_validate(SETTING_LOG_LEVELS, log, 32));
}

static void test_failed_commit_keeps_cached_previous_value(void)
{
    uint8_t value = 20;
    uint8_t got = 0;
    uint16_t len;
    TEST_ASSERT_EQUAL(ERR_OK, settings_write(SETTING_LED_BRIGHTNESS_PCT, &value, 1, OWNER_FLOW));
    simStorageFailNext(0, 0, 1);
    value = 30;
    TEST_ASSERT_EQUAL(HAL_IO, settings_write(SETTING_LED_BRIGHTNESS_PCT, &value, 1, OWNER_FLOW));
    settings_read(SETTING_LED_BRIGHTNESS_PCT, &got, 1, &len);
    TEST_ASSERT_EQUAL(20, got);
    settings_init();
    settings_read(SETTING_LED_BRIGHTNESS_PCT, &got, 1, &len);
    TEST_ASSERT_EQUAL(20, got);
}

static void test_corrupt_storage_defaults_and_text_encoding(void)
{
    uint8_t bad = 255;
    hal_kv_set(SETTING_LED_BRIGHTNESS_PCT, &bad, 1);
    settings_init();
    uint8_t got;
    uint16_t n;
    settings_read(SETTING_LED_BRIGHTNESS_PCT, &got, 1, &n);
    TEST_ASSERT_EQUAL(10, got);
    const uint8_t utf8[] = {
        0xc3,
        0xa8,
    };
    TEST_ASSERT_EQUAL(ERR_OK, settings_write(SETTING_BOARD_NAME, utf8, 2, OWNER_FLOW));
    const uint8_t overlong[] = {
        0xc0,
        0x80,
    };
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE,
                      settings_write(SETTING_BOARD_NAME, overlong, 2, OWNER_FLOW));
}

static void test_setting_change_notification_uses_system_topic(void)
{
    uint8_t sub;
    internal_bus_add_subscriber(OWNER_FLOW, SUBSCRIBER_FLOW, NULL, &sub);
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_subscribe(TOPIC_SETTINGS_CHANGED, sub, NULL));
    uint8_t value = 10;
    TEST_ASSERT_EQUAL(ERR_OK, settings_write(SETTING_LED_BRIGHTNESS_PCT, &value, 1, OWNER_FLOW));
    TEST_ASSERT_EQUAL(ERR_OK, settings_comm_round());
    Event event;
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_next_event(sub, &event));
    TEST_ASSERT_EQUAL(4, event.len);
    TEST_ASSERT_EQUAL(0x20, event.data[0]);
}

static void test_factory_reset_keeps_unknown_calibration_and_reports_failure(void)
{
    uint8_t extra[3] = {
        11,
        22,
        33,
    };
    TEST_ASSERT_EQUAL(ERR_OK, hal_kv_set(0x6e, extra, 3));
    uint8_t brightness = 70;
    TEST_ASSERT_EQUAL(ERR_OK,
                      settings_write(SETTING_LED_BRIGHTNESS_PCT, &brightness, 1, OWNER_FLOW));
    simStorageFailNext(0, 0, 1);
    TEST_ASSERT_EQUAL(HAL_IO, settings_factory_reset());
    uint8_t bytes[32];
    uint16_t n;
    TEST_ASSERT_EQUAL(ERR_OK, hal_kv_get(0x6e, bytes, sizeof bytes, &n));
    TEST_ASSERT_EQUAL_MEMORY(extra, bytes, 3);
    TEST_ASSERT_EQUAL(ERR_OK, settings_read(SETTING_LED_BRIGHTNESS_PCT, bytes, sizeof bytes, &n));
    TEST_ASSERT_EQUAL(70, bytes[0]);
    TEST_ASSERT_EQUAL(ERR_OK, settings_factory_reset());
    TEST_ASSERT_EQUAL(ERR_OK, hal_kv_get(0x6e, bytes, sizeof bytes, &n));
    TEST_ASSERT_EQUAL_MEMORY(extra, bytes, 3);
    TEST_ASSERT_EQUAL(HAL_UNKNOWN_ID,
                      hal_kv_get(SETTING_LED_BRIGHTNESS_PCT, bytes, sizeof bytes, &n));
    settings_read(SETTING_LED_BRIGHTNESS_PCT, bytes, sizeof bytes, &n);
    TEST_ASSERT_EQUAL(10, bytes[0]);
}

static void test_current_limit_boundaries_and_corrupt_boot_default(void)
{
    const uint8_t low[2] = {
        49,
        0,
    };
    const uint8_t minimum[2] = {
        50,
        0,
    };
    const uint8_t excessive[2] = {
        0xb8,
        0x0b,
    };
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, settings_validate(SETTING_USER_CURRENT_LIMIT_MA, low, 2));
    TEST_ASSERT_EQUAL(ERR_OK, settings_validate(SETTING_USER_CURRENT_LIMIT_MA, minimum, 2));
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE,
                      settings_validate(SETTING_USER_CURRENT_LIMIT_MA, excessive, 2));
    TEST_ASSERT_EQUAL(ERR_OK, hal_kv_set(SETTING_USER_CURRENT_LIMIT_MA, excessive, 2));
    settings_init();
    uint8_t bytes[2];
    uint16_t size;
    TEST_ASSERT_EQUAL(ERR_OK, settings_read(SETTING_USER_CURRENT_LIMIT_MA, bytes, 2, &size));
    TEST_ASSERT_EQUAL(0x2c, bytes[0]);
    TEST_ASSERT_EQUAL(1, bytes[1]);
    size = 99;
    bytes[0] = 77;
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE,
                      settings_read(SETTING_USER_CURRENT_LIMIT_MA, bytes, 1, &size));
    TEST_ASSERT_EQUAL(99, size);
    TEST_ASSERT_EQUAL(77, bytes[0]);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_current_limit_boundaries_and_corrupt_boot_default);
    RUN_TEST(test_factory_reset_keeps_unknown_calibration_and_reports_failure);
    RUN_TEST(test_every_default_validates);
    RUN_TEST(test_factory_values_and_forbidden_writers);
    RUN_TEST(test_limits_special_enums_and_invalid_lengths);
    RUN_TEST(test_failed_commit_keeps_cached_previous_value);
    RUN_TEST(test_corrupt_storage_defaults_and_text_encoding);
    RUN_TEST(test_setting_change_notification_uses_system_topic);
    return UNITY_END();
}
