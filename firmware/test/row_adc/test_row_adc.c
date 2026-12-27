#include <math.h>
#include <string.h>
#include "unity.h"
#include "test_support.h"
#include "row_adc.h"
#include "settings.h"
#include "hal_storage.h"
#include "system_tables.h"

static void gainWrite(float gain)
{
    uint32_t bits;
    memcpy(&bits, &gain, sizeof bits);
    uint8_t bytes[4];

    for (unsigned i = 0; i < 4; i++)
    {
        bytes[i] = (uint8_t)(bits >> (8 * i));
    }
    TEST_ASSERT_EQUAL(ERR_OK,
                      settings_write(SETTING_CAL_ROW_ADC_GAIN, bytes, 4, SETTINGS_FACTORY_OWNER));
}

void setUp(void)
{
    test_reset_all();
}

void tearDown(void)
{
}

static void test_factory_gain_is_live_but_existing_snapshot_is_immutable(void)
{
    float old;
    float current;
    float value;
    TEST_ASSERT_EQUAL(ERR_OK, row_adc_snapshot(&old));
    TEST_ASSERT_EQUAL_FLOAT(1, old);
    gainWrite(.9f);
    TEST_ASSERT_EQUAL(ERR_OK, row_adc_snapshot(&current));
    TEST_ASSERT_EQUAL(ERR_OK, row_adc_apply(2000, current, 3100, &value));
    TEST_ASSERT_EQUAL_FLOAT(1800, value);
    TEST_ASSERT_EQUAL(ERR_OK, row_adc_apply(2000, old, 3100, &value));
    TEST_ASSERT_EQUAL_FLOAT(2000, value);
    gainWrite(1.1f);
    TEST_ASSERT_EQUAL(ERR_OK, row_adc_snapshot(&current));
    TEST_ASSERT_EQUAL(ERR_OK, row_adc_apply(2000, current, 3100, &value));
    TEST_ASSERT_EQUAL_FLOAT(2200, value);
}

static void test_invalid_conversion_does_not_publish_or_clip(void)
{
    float value = 123;
    TEST_ASSERT_EQUAL(MEAS_OUT_OF_RANGE, row_adc_apply(3000, 1.1f, 3100, &value));
    TEST_ASSERT_EQUAL_FLOAT(123, value);
    TEST_ASSERT_EQUAL(MEAS_OUT_OF_RANGE, row_adc_apply(NAN, 1, 3100, &value));
    TEST_ASSERT_EQUAL(MEAS_OUT_OF_RANGE, row_adc_apply(2000, 1000, 3100, &value));
    TEST_ASSERT_EQUAL(MEAS_OUT_OF_RANGE, row_adc_apply(3200, .9f, 3100, &value));
    TEST_ASSERT_EQUAL(ERR_OK, row_adc_apply(3300, 1, 65535, &value));
    TEST_ASSERT_EQUAL_FLOAT(3300, value);
}

static void test_factory_only_gain_and_corrupt_persistent_value_use_validated_default(void)
{
    uint8_t bytes[4] = {0};
    TEST_ASSERT_EQUAL(SYS_KEY_NOT_ALLOWED,
                      settings_write(SETTING_CAL_ROW_ADC_GAIN, bytes, 4, OWNER_FLOW));
    uint32_t bits = 0x7fc00000;

    for (unsigned i = 0; i < 4; i++)
    {
        bytes[i] = (uint8_t)(bits >> (8 * i));
    }
    TEST_ASSERT_EQUAL(ERR_OK, hal_kv_set(SETTING_CAL_ROW_ADC_GAIN, bytes, 4));
    TEST_ASSERT_EQUAL(ERR_OK, settings_init());
    float gain;
    TEST_ASSERT_NOT_EQUAL(ERR_OK, settings_read_state(SETTING_CAL_ROW_ADC_GAIN));
    TEST_ASSERT_EQUAL(ERR_OK, row_adc_snapshot(&gain));
    TEST_ASSERT_EQUAL_FLOAT(1, gain);
}

static void test_factory_reset_preserves_adc_gain_in_cache_and_storage(void)
{
    gainWrite(.9f);
    TEST_ASSERT_EQUAL(ERR_OK, settings_factory_reset());
    float gain;
    TEST_ASSERT_EQUAL(ERR_OK, row_adc_snapshot(&gain));
    TEST_ASSERT_EQUAL_FLOAT(.9f, gain);
    TEST_ASSERT_EQUAL(ERR_OK, settings_init());
    TEST_ASSERT_EQUAL(ERR_OK, row_adc_snapshot(&gain));
    TEST_ASSERT_EQUAL_FLOAT(.9f, gain);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_factory_reset_preserves_adc_gain_in_cache_and_storage);
    RUN_TEST(test_factory_gain_is_live_but_existing_snapshot_is_immutable);
    RUN_TEST(test_invalid_conversion_does_not_publish_or_clip);
    RUN_TEST(test_factory_only_gain_and_corrupt_persistent_value_use_validated_default);
    return UNITY_END();
}
