/** MEAS-03: real USB codec -> Runtime sampler/ring -> ordered Flow Samples. */
#include <string.h>
#include "unity.h"
#include "test_support.h"
#include "entry.h"
#include "meter.h"
#include "row_manager.h"
#include "flow_channel.h"
#include "message_codec.h"
#include "sim_control.h"
#include "hal_sampler.h"
#include "error_codes.h"
#include "settings.h"
#include "system_tables.h"
static sbb_Frame tx;
static sbb_Frame rx;
static uint8_t powerRegs[16];
static uint8_t wire[8192];
static unsigned wireLen;
static uint32_t ids;
static uint32_t results[128];
static uint32_t captureRequest;
static uint32_t capture_id;
static uint32_t chunk_count;
static uint32_t total;
static uint32_t trigger;
static uint16_t samples[262144];
static uint8_t complete;

static void pump(void)
{
    for (unsigned i = 0; i < 8; ++i)
    {
        simStep(CONTEXT_COMM);
    }
    wireLen += simUsbTake(wire + wireLen, sizeof wire - wireLen);
    unsigned at = 0;

    while (at < wireLen)
    {
        unsigned end = at;

        while (end < wireLen && wire[end])
        {
            ++end;
        }
        if (end == wireLen)
        {
            break;
        }
        if (end > at)
        {
            uint8_t raw[600];
            uint16_t size;
            TEST_ASSERT_EQUAL(
                ERR_OK,
                message_codec_unframe(wire + at, (uint16_t)(end - at), raw, sizeof raw, &size));
            TEST_ASSERT_EQUAL(ERR_OK, message_codec_decode(raw, size, &rx));
            if (rx.which_body == sbb_Frame_result_tag && rx.request_id < 128)
            {
                results[rx.request_id] = rx.body.result.error;
            }
            if (rx.which_body == sbb_Frame_samples_tag && rx.request_id == captureRequest)
            {
                sbb_Samples *data = &rx.body.samples;
                TEST_ASSERT_EQUAL(chunk_count, data->index);
                if (!chunk_count)
                {
                    capture_id = data->capture_id;
                    trigger = data->trigger_sample;
                }
                TEST_ASSERT_EQUAL(capture_id, data->capture_id);
                TEST_ASSERT_EQUAL(trigger, data->trigger_sample);
                TEST_ASSERT_EQUAL(0, data->data.size % 2);
                TEST_ASSERT_LESS_OR_EQUAL(512, data->data.size);

                for (unsigned i = 0; i < data->data.size; i += 2)
                {
                    samples[total++] =
                        (uint16_t)(data->data.bytes[i] | ((uint16_t)data->data.bytes[i + 1] << 8));
                }
                ++chunk_count;
                complete = data->last;
            }
        }
        at = end + 1;
    }
    memmove(wire, wire + at, wireLen - at);
    wireLen -= at;
}

static uint32_t send(void)
{
    uint8_t raw[600];
    uint8_t packet[600];
    uint16_t size;
    uint16_t length;
    tx.request_id = ++ids;
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_encode(&tx, raw, sizeof raw, &size));
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_frame(raw, size, packet, sizeof packet, &length));
    simUsbInject(packet, length);
    pump();
    return ids;
}

static void drive(unsigned us)
{
    for (unsigned elapsed = 0; elapsed < us; elapsed += 100)
    {
        simAdvanceUs(100);
        simStep(CONTEXT_SAFETY);
        simStep(CONTEXT_RUNTIME);
        simStep(CONTEXT_SYSTEM);
        pump();
    }
}

void setUp(void)
{
    test_reset_all();
    wireLen = ids = captureRequest = capture_id = chunk_count = total = trigger = complete = 0;

    for (unsigned i = 0; i < 128; ++i)
    {
        results[i] = 0xffffffffu;
    }
    memset(powerRegs, 0, sizeof powerRegs);
    powerRegs[4] = 0x0a;
    powerRegs[5] = 0x50;
    powerRegs[8] = 6;
    powerRegs[9] = 0x40;
    simAddI2cWordDevice(BUS_I2C_INTERNAL, 0x40, powerRegs, sizeof powerRegs);
    simAddBackboneExpanders();
    firmware_start();
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_hello_tag;
    tx.body.hello.protocol_version = 1;
    send();
    drive(150000);
    row_manager_configure_row(2, ROW_MODE_INPUT, OWNER_FLOW, 0);
    drive(20000);
    RowStatus status;
    row_manager_row_state(2, &status);
    TEST_ASSERT_EQUAL(ROW_STATE_CONNECTED, status.state);
}

void tearDown(void)
{
    meter_capture_cancel();
    drive(1000);
}

static uint32_t capture(uint8_t analog, uint32_t rate, uint32_t ms, uint8_t kind, uint8_t pre)
{
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_capture_tag;
    tx.body.capture = (sbb_Capture){.rows = 4,
                                    .analog = analog,
                                    .rate_hz = rate,
                                    .duration_ms = ms,
                                    .trigger_row = 2,
                                    .trigger_kind = kind,
                                    .trigger_level = 1.5f,
                                    .pre_percent = pre};
    uint32_t id = send();
    captureRequest = id;
    simStep(CONTEXT_RUNTIME);
    pump();
    return id;
}

static void test_rising_edge_twenty_percent_and_busy(void)
{
    uint32_t first = capture(0, 1000000, 10, 1, 20);
    TEST_ASSERT_EQUAL(ERR_OK, results[first]);
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_capture_tag;
    tx.body.capture = (sbb_Capture){.rows = 4, .rate_hz = 1000, .duration_ms = 10};
    uint32_t second = send();
    TEST_ASSERT_EQUAL(MEAS_BUSY, results[second]);
    drive(5000);
    simSetRowLevel(2, 1);
    drive(30000);
    TEST_ASSERT_TRUE(complete);
    TEST_ASSERT_EQUAL(10000, total);
    TEST_ASSERT_EQUAL(2000, trigger);
    TEST_ASSERT_EQUAL(40, chunk_count);

    for (unsigned i = 0; i < total; ++i)
    {
        UNITY_INT selectedExpected;
        if (i < 2000)
        {
            selectedExpected = 0;
        }
        else
        {
            selectedExpected = 4;
        }
        TEST_ASSERT_EQUAL(selectedExpected, samples[i]);
    }
    TEST_ASSERT_EQUAL(ERR_OK, meter_quiescent());
}

static void test_analog_capture_keeps_temporal_values(void)
{
    simSetRowMv(2, 1200);
    uint32_t id = capture(1, 1000, 10, 0, 0);
    TEST_ASSERT_EQUAL(ERR_OK, results[id]);
    drive(5000);
    simSetRowMv(2, 2400);
    drive(15000);
    TEST_ASSERT_TRUE(complete);
    TEST_ASSERT_EQUAL(10, total);

    for (unsigned i = 0; i < 10; ++i)
    {
        UNITY_INT selectedExpected2;
        if (i < 5)
        {
            selectedExpected2 = 1200;
        }
        else
        {
            selectedExpected2 = 2400;
        }
        TEST_ASSERT_EQUAL(selectedExpected2, samples[i]);
    }
}

static void test_analog_trigger_and_payload_share_one_factory_gain_snapshot(void)
{
    float gain = 1.1f;
    TEST_ASSERT_EQUAL(
        ERR_OK,
        settings_write(
            SETTING_CAL_ROW_ADC_GAIN, (const uint8_t *)&gain, 4, SETTINGS_FACTORY_OWNER));
    simSetRowMv(2, 1000);
    capture(1, 1000, 10, 1, 20);
    drive(5000);
    gain = .9f;
    TEST_ASSERT_EQUAL(
        ERR_OK,
        settings_write(
            SETTING_CAL_ROW_ADC_GAIN, (const uint8_t *)&gain, 4, SETTINGS_FACTORY_OWNER));
    simSetRowMv(2, 1400);
    drive(20000);
    TEST_ASSERT_TRUE(complete);
    TEST_ASSERT_EQUAL(10, total);
    TEST_ASSERT_EQUAL(2, trigger);

    for (unsigned i = 0; i < total; i++)
    {
        UNITY_INT selectedExpected3;
        if (i < 2)
        {
            selectedExpected3 = 1100;
        }
        else
        {
            selectedExpected3 = 1540;
        }
        TEST_ASSERT_EQUAL(selectedExpected3, samples[i]);
    }
    drive(1000);
    capture_id = chunk_count = total = trigger = complete = 0;
    capture(1, 1000, 10, 0, 0);
    drive(15000);
    TEST_ASSERT_TRUE(complete);
    TEST_ASSERT_EQUAL(10, total);

    for (unsigned i = 0; i < total; i++)
    {
        TEST_ASSERT_EQUAL(1260, samples[i]);
    }
}

static void test_sampler_overrun_aborts_instead_of_sending_incomplete_data(void)
{
    uint32_t id = capture(0, 1000000, 20, 0, 0);
    TEST_ASSERT_EQUAL(ERR_OK, results[id]);
    simAdvanceUs(10000);
    drive(10000);
    TEST_ASSERT_EQUAL(HAL_IO, results[id]);
    TEST_ASSERT_FALSE(complete);
    TEST_ASSERT_EQUAL(0, total);
    TEST_ASSERT_EQUAL(ERR_OK, meter_quiescent());
}

static void test_disconnect_cancels_and_cannot_enqueue_into_new_session(void)
{
    uint32_t oldEpoch = flow_channel_epoch();
    capture(0, 1000, 10, 1, 20);
    drive(5000);
    simUsbConnect(0);
    pump();
    drive(1000);
    TEST_ASSERT_EQUAL(ERR_OK, meter_quiescent());
    TEST_ASSERT_NOT_EQUAL(oldEpoch, flow_channel_epoch());
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_samples_tag;
    tx.body.samples.data.size = 2;
    TEST_ASSERT_EQUAL(COM_INVALID_MESSAGE,
                      flow_channel_send_session(CHANNEL_USB, &tx, PRIORITY_VALUES, oldEpoch, 1));
    simUsbConnect(1);
    pump();
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_hello_tag;
    tx.body.hello.protocol_version = 1;
    send();
    complete = total = chunk_count = 0;
    capture(0, 1000, 10, 0, 0);
    drive(20000);
    TEST_ASSERT_TRUE(complete);
}

static void test_invalid_parameters_and_row_change_release_resource(void)
{
    uint32_t bad = capture(0, 1000001, 10, 0, 0);
    TEST_ASSERT_EQUAL(MEAS_OUT_OF_RANGE, results[bad]);
    uint32_t id = capture(0, 1000, 10, 1, 20);
    TEST_ASSERT_EQUAL(ERR_OK, results[id]);
    row_manager_configure_row(2, ROW_MODE_FREE, OWNER_FLOW, 0);
    drive(20000);
    TEST_ASSERT_EQUAL(MEAS_ROW_NOT_READY, results[id]);
    TEST_ASSERT_EQUAL(ERR_OK, meter_quiescent());
}

static void test_reply_pressure_cannot_evict_samples_and_transmission_recovers(void)
{
    uint32_t id = capture(0, 1000000, 10, 0, 0);
    TEST_ASSERT_EQUAL(ERR_OK, results[id]);
    simUsbSetSendLimit(0);

    drive(15000); /* acquisition completes, one retained chunk waits */
    for (unsigned i = 0; i < 80; ++i)
    {
        memset(&tx, 0, sizeof tx);
        tx.which_body = sbb_Frame_ping_tag;
        send();
    }
    TEST_ASSERT_FALSE(complete);
    simUsbSetSendLimit(7);
    drive(100000);
    TEST_ASSERT_TRUE(complete);
    TEST_ASSERT_EQUAL(10000, total);
    TEST_ASSERT_EQUAL(40, chunk_count);

    for (unsigned i = 0; i < total; ++i)
    {
        TEST_ASSERT_EQUAL(0, samples[i]);
    }
}

static void test_separate_trigger_row_is_not_leaked_in_payload(void)
{
    row_manager_configure_row(3, ROW_MODE_INPUT, OWNER_FLOW, 0);
    drive(20000);
    simSetRowLevel(2, 1);
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_capture_tag;
    tx.body.capture = (sbb_Capture){.rows = 4,
                                    .rate_hz = 1000,
                                    .duration_ms = 10,
                                    .trigger_row = 3,
                                    .trigger_kind = 1,
                                    .pre_percent = 20};
    captureRequest = send();
    simStep(CONTEXT_RUNTIME);
    pump();
    drive(5000);
    simSetRowLevel(3, 1);
    drive(20000);
    TEST_ASSERT_TRUE(complete);
    TEST_ASSERT_EQUAL(10, total);
    TEST_ASSERT_EQUAL(2, trigger);

    for (unsigned i = 0; i < total; ++i)
    {
        TEST_ASSERT_EQUAL(4, samples[i]);
    }
}

static void test_idle_rejects_claimed_capture_before_runtime_reserves_sampler(void)
{
    TEST_ASSERT_TRUE(meter_runtime_idle());
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_capture_tag;
    tx.body.capture = (sbb_Capture){.rows = 0, .rate_hz = 1000, .duration_ms = 10};
    uint32_t id = send();
    captureRequest = id;
    TEST_ASSERT_EQUAL(0xffffffffu, results[id]);
    TEST_ASSERT_EQUAL(ERR_OK, meter_quiescent()); /* no sampler reservation yet */
    TEST_ASSERT_FALSE(meter_runtime_idle());      /* mailbox already owns the request */
    simStep(CONTEXT_RUNTIME);
    pump();
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, results[id]);
    TEST_ASSERT_TRUE(meter_runtime_idle());
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_idle_rejects_claimed_capture_before_runtime_reserves_sampler);
    RUN_TEST(test_analog_trigger_and_payload_share_one_factory_gain_snapshot);
    RUN_TEST(test_separate_trigger_row_is_not_leaked_in_payload);
    RUN_TEST(test_reply_pressure_cannot_evict_samples_and_transmission_recovers);
    RUN_TEST(test_rising_edge_twenty_percent_and_busy);
    RUN_TEST(test_analog_capture_keeps_temporal_values);
    RUN_TEST(test_sampler_overrun_aborts_instead_of_sending_incomplete_data);
    RUN_TEST(test_disconnect_cancels_and_cannot_enqueue_into_new_session);
    RUN_TEST(test_invalid_parameters_and_row_change_release_resource);
    return UNITY_END();
}
