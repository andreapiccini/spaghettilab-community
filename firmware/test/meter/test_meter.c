#include "row_adc.h"
/** MEAS-01: isolated resource and averaging tests with controllable HAL reads. */
#include <string.h>
#include "unity.h"
#include "meter.h"
#include "internal_bus.h"
#include "hal_platform_services.h"
#include "hal_pwm_capture.h"
#include "row_manager.h"
#include "hal_analog.h"
#include "hal_pin.h"
#include "error_codes.h"
static float adcGain;
static unsigned gainReads;

ErrorCode row_adc_snapshot(float *gain)
{
    gainReads++;
    *gain = adcGain;
    return ERR_OK;
}

static RowStatus row;
static unsigned reads;
static unsigned fail_at;
static uint16_t samples[8];
static uint8_t digital;
static uint64_t now;
static unsigned published;
static unsigned stale;
static TopicInfo topicInfo;

uint64_t hal_time_us(void)
{
    return now;
}

ErrorCode internal_bus_info(uint16_t network, TopicInfo *info)
{
    if (network != 0x200)
    {
        return BUS_UNKNOWN_TOPIC;
    }
    *info = topicInfo;
    return ERR_OK;
}

ErrorCode internal_bus_publish(uint16_t network, OwnerId owner, const uint8_t *bytes, uint8_t len)
{
    (void)bytes;
    TEST_ASSERT_EQUAL(0x200, network);
    TEST_ASSERT_EQUAL(OWNER_PROTOTHREAD(0), owner);
    TEST_ASSERT_EQUAL(4, len);
    ++published;
    return ERR_OK;
}

ErrorCode internal_bus_mark_stale(uint16_t network)
{
    TEST_ASSERT_EQUAL(0x200, network);
    ++stale;
    return ERR_OK;
}

static Edge *captureBuffer;
static unsigned captureCanceled;

ErrorCode hal_capture_edges(RowId id, uint32_t window, Edge *buffer, uint16_t max, Completion done)
{
    (void)window;
    (void)done;
    TEST_ASSERT_EQUAL(2, id);
    TEST_ASSERT_GREATER_OR_EQUAL(6, max);
    captureBuffer = buffer;
    captureCanceled = 0;
    return ERR_OK;
}

ErrorCode hal_capture_cancel(void)
{
    captureCanceled = 1;
    return ERR_OK;
}

ErrorCode hal_capture_quiescent(void)
{
    return ERR_OK;
}

void meter_samples_init(void)
{
}

uint8_t meter_samples_runtime_idle(void)
{
    return 1;
}

uint8_t meter_capture_runtime_idle(void)
{
    return 1;
}

uint8_t meter_recorder_runtime_idle(void)
{
    return 1;
}

ErrorCode meter_recorder_init(HalQueue *queue)
{
    (void)queue;
    return ERR_OK;
}

void meter_recorder_round(void)
{
}

ErrorCode meter_capture_init(HalQueue *queue)
{
    (void)queue;
    return ERR_OK;
}

void meter_capture_round(void)
{
}

ErrorCode meter_capture_quiescent(void)
{
    return ERR_OK;
}

static unsigned voltageNotes;
static float notedVoltage;

void row_manager_note_voltage(RowId id, float value)
{
    TEST_ASSERT_EQUAL(2, id);
    voltageNotes++;
    notedVoltage = value;
}

ErrorCode row_manager_row_state(RowId id, RowStatus *out)
{
    if (id != 2)
    {
        return ROW_UNKNOWN;
    }
    *out = row;
    return ERR_OK;
}

ErrorCode hal_analog_read(RowId id, uint16_t *mv)
{
    TEST_ASSERT_EQUAL(2, id);
    ++reads;
    if (reads == fail_at)
    {
        return HAL_IO;
    }
    *mv = samples[(reads - 1) % 8];
    return ERR_OK;
}

ErrorCode hal_pin_read(RowId id, uint8_t *level)
{
    TEST_ASSERT_EQUAL(2, id);
    *level = digital;
    return ERR_OK;
}

void setUp(void)
{
    adcGain = 1;
    gainReads = 0;
    row = (RowStatus){.mode = ROW_MODE_INPUT, .state = ROW_STATE_CONNECTED};
    now = 0;
    published = stale = 0;
    topicInfo = (TopicInfo){
        .owner = OWNER_PROTOTHREAD(0), .kind = TOPIC_KIND_VALUE, .format = TOPIC_FORMAT_REAL};
    voltageNotes = 0;
    notedVoltage = -1;
    reads = fail_at = 0;
    digital = 1;

    for (unsigned i = 0; i < 8; ++i)
    {
        samples[i] = (uint16_t)(1193 + 2 * i);
    }
    TEST_ASSERT_EQUAL(ERR_OK, meter_init(NULL));
}

void tearDown(void)
{
}

static void test_eight_sample_mean_and_digital(void)
{
    float volts = -1;
    uint8_t level = 0;
    TEST_ASSERT_EQUAL(ERR_OK, meter_measure_voltage(0, 2, &volts));
    TEST_ASSERT_EQUAL(8, reads);
    TEST_ASSERT_FLOAT_WITHIN(0.00001f, 1.2f, volts);
    TEST_ASSERT_EQUAL(1, voltageNotes);
    TEST_ASSERT_EQUAL_FLOAT(volts, notedVoltage);
    TEST_ASSERT_EQUAL(ERR_OK, meter_measure_level(0, 2, &level));
    TEST_ASSERT_EQUAL(1, level);
    TEST_ASSERT_EQUAL(ERR_OK, meter_reserve(1, METER_ADC));
    meter_release(1, METER_ADC);
}

static void test_factory_gain_applies_once_to_mean_and_voltage_cache(void)
{
    float value;
    adcGain = .9f;
    TEST_ASSERT_EQUAL(ERR_OK, meter_measure_voltage(0, 2, &value));
    TEST_ASSERT_FLOAT_WITHIN(.0001f, 1.08f, value);
    TEST_ASSERT_EQUAL_FLOAT(value, notedVoltage);
    TEST_ASSERT_EQUAL(1, gainReads);
    TEST_ASSERT_EQUAL(8, reads);
    adcGain = 1.1f;
    TEST_ASSERT_EQUAL(ERR_OK, meter_measure_voltage(0, 2, &value));
    TEST_ASSERT_FLOAT_WITHIN(.0001f, 1.32f, value);
    TEST_ASSERT_EQUAL(2, gainReads);
}

static void test_busy_ownership_and_cancel(void)
{
    float volts = -1;
    TEST_ASSERT_TRUE(meter_runtime_idle());
    TEST_ASSERT_EQUAL(ERR_OK, meter_reserve(3, METER_ADC));
    TEST_ASSERT_FALSE(meter_runtime_idle());
    TEST_ASSERT_EQUAL(MEAS_BUSY, meter_measure_voltage(0, 2, &volts));
    TEST_ASSERT_EQUAL(MEAS_BUSY, meter_reserve(3, METER_ADC));
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, meter_release(0, METER_ADC));
    TEST_ASSERT_EQUAL(0, reads);
    TEST_ASSERT_EQUAL_FLOAT(-1, volts);
    meter_cancel_pt(0);
    TEST_ASSERT_EQUAL(MEAS_BUSY, meter_reserve(0, METER_ADC));
    meter_cancel_pt(3);
    TEST_ASSERT_EQUAL(ERR_OK, meter_measure_voltage(0, 2, &volts));
}

static void test_not_ready_and_invalid(void)
{
    float volts = -1;

    for (unsigned state = ROW_STATE_FREE; state <= ROW_STATE_FAULT; ++state)
    {
        if (state == ROW_STATE_CONNECTED)
        {
            continue;
        }
        row.state = (RowState)state;
        TEST_ASSERT_EQUAL(MEAS_ROW_NOT_READY, meter_measure_voltage(0, 2, &volts));
    }
    row.state = ROW_STATE_CONNECTED;
    row.mode = ROW_MODE_OUTPUT;
    TEST_ASSERT_EQUAL(MEAS_ROW_NOT_READY, meter_measure_voltage(0, 2, &volts));
    TEST_ASSERT_EQUAL(MEAS_ROW_NOT_READY, meter_measure_voltage(0, 16, &volts));
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, meter_measure_voltage(0, 2, NULL));
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, meter_reserve(32, METER_ADC));
    TEST_ASSERT_EQUAL(0, reads);
}

static void test_range_and_hal_failure_release_resource(void)
{
    float volts = -1;
    fail_at = 3;
    TEST_ASSERT_EQUAL(HAL_IO, meter_measure_voltage(0, 2, &volts));
    TEST_ASSERT_EQUAL(3, reads);
    TEST_ASSERT_EQUAL_FLOAT(-1, volts);
    fail_at = 0;
    reads = 0;
    samples[3] = HAL_ANALOG_MAX_MV + 1;
    TEST_ASSERT_EQUAL(MEAS_OUT_OF_RANGE, meter_measure_voltage(0, 2, &volts));
    TEST_ASSERT_EQUAL(4, reads);
    TEST_ASSERT_EQUAL_FLOAT(-1, volts);
    reads = 0;

    for (unsigned i = 0; i < 8; ++i)
    {
        samples[i] = HAL_ANALOG_MAX_MV;
    }
    TEST_ASSERT_EQUAL(ERR_OK, meter_measure_voltage(0, 2, &volts));
    TEST_ASSERT_FLOAT_WITHIN(0.00001f, HAL_ANALOG_MAX_MV / 1000.0f, volts);
}

static void test_continuous_cadence_pause_stop_and_invalid_owner(void)
{
    TEST_ASSERT_EQUAL(BUS_NOT_OWNER, meter_start_continuous(1, 2, 1, 10, 0x200));
    TEST_ASSERT_EQUAL(ERR_OK, meter_start_continuous(0, 2, 1, 10, 0x200));
    float volts;
    TEST_ASSERT_EQUAL(MEAS_BUSY, meter_measure_voltage(1, 2, &volts));
    TEST_ASSERT_EQUAL(IO_NOT_DECLARED, meter_stop_for(1, 2));

    for (unsigned i = 0; i < 100; ++i)
    {
        now += 10000;
        meter_round();
    }
    TEST_ASSERT_EQUAL(100, published);
    TEST_ASSERT_EQUAL(800, reads);
    meter_pause(1);
    now += 1000000;
    meter_round();
    TEST_ASSERT_EQUAL(100, published);
    meter_pause(0);
    meter_round();
    TEST_ASSERT_EQUAL(100, published);
    now += 10000;
    meter_round();
    TEST_ASSERT_EQUAL(101, published);
    now += 1000000;
    meter_round();
    TEST_ASSERT_EQUAL(102, published); /* no fake catch-up */
    meter_cancel_pt(0);
    now += 1000000;
    meter_round();
    TEST_ASSERT_EQUAL(102, published);
    TEST_ASSERT_EQUAL(1, stale);
    TEST_ASSERT_EQUAL(ERR_OK, meter_reserve(1, METER_ADC));
}

static void test_continuous_failure_stops_and_invalidates_signal(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, meter_start_continuous(0, 2, 1, 10, 0x200));
    row.state = ROW_STATE_CHANGING;
    now = 10000;
    meter_round();
    TEST_ASSERT_EQUAL(0, published);
    TEST_ASSERT_EQUAL(1, stale);
    TEST_ASSERT_EQUAL(ERR_OK, meter_reserve(1, METER_ADC));
}

static void test_frequency_rising_edges_and_cancel_lifetime(void)
{
    meter_init((HalQueue *)1);
    uint32_t values[2];
    TEST_ASSERT_EQUAL(ERR_OK, meter_measure_frequency(0, 2, 100, 12));
    TEST_ASSERT_EQUAL(MEAS_BUSY, meter_measure_frequency(1, 2, 100, 13));

    for (unsigned i = 0; i < 6; ++i)
    {
        captureBuffer[i] = (Edge){i * 500, (uint8_t)(i % 2 == 0)};
    }
    TEST_ASSERT_EQUAL(1, meter_take_result(12, ERR_OK, 6, values));
    float hz;
    memcpy(&hz, values, 4);
    TEST_ASSERT_EQUAL(ERR_OK, values[1]);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 1000, hz);
    TEST_ASSERT_EQUAL(ERR_OK, meter_measure_frequency(0, 2, 100, 14));
    meter_cancel_pt(0);
    TEST_ASSERT_TRUE(captureCanceled);
    TEST_ASSERT_EQUAL(HAL_BUSY, meter_quiescent());
    TEST_ASSERT_EQUAL(MEAS_BUSY, meter_reserve(1, METER_DIGITAL));
    TEST_ASSERT_EQUAL(1, meter_take_result(14, ERR_OK, 6, values));
    TEST_ASSERT_EQUAL(IO_TIMEOUT, values[1]);
    TEST_ASSERT_EQUAL(ERR_OK, meter_quiescent());
    TEST_ASSERT_EQUAL(ERR_OK, meter_measure_frequency(0, 2, 100, 15));
    TEST_ASSERT_EQUAL(1, meter_take_result(15, ERR_OK, 0, values));
    TEST_ASSERT_EQUAL(MEAS_OUT_OF_RANGE, values[1]);
    TEST_ASSERT_EQUAL(ERR_OK, meter_reserve(1, METER_DIGITAL));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_factory_gain_applies_once_to_mean_and_voltage_cache);
    RUN_TEST(test_frequency_rising_edges_and_cancel_lifetime);
    RUN_TEST(test_continuous_cadence_pause_stop_and_invalid_owner);
    RUN_TEST(test_continuous_failure_stops_and_invalidates_signal);
    RUN_TEST(test_eight_sample_mean_and_digital);
    RUN_TEST(test_busy_ownership_and_cancel);
    RUN_TEST(test_not_ready_and_invalid);
    RUN_TEST(test_range_and_hal_failure_release_resource);
    return UNITY_END();
}
