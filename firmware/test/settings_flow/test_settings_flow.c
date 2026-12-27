/** SET-01: actual USB codec -> Comm -> hardware controller -> persisted reply. */
#include <string.h>
#include "unity.h"
#include "test_support.h"
#include "entry.h"
#include "interpreter.h"
#include "capture_fixture_sbp.h"
#include "settings.h"
#include "generator.h"
#include "meter.h"
#include "row_manager.h"
#include "safety_supervisor.h"
#include "flow_channel.h"
#include "message_codec.h"
#include "hal_storage.h"
#include "sim_control.h"
#include "system_tables.h"
#include "error_codes.h"
static sbb_Frame tx;
static sbb_Frame rx;
static uint8_t powerRegs[16];
static uint8_t wire[8192];
static uint8_t setting[32];
static unsigned length;
static unsigned settingLen;
static uint32_t ids;
static uint32_t wanted;
static uint32_t result;
static uint8_t answered;
static uint8_t readReply;

static void pump(void)
{
    simStep(CONTEXT_COMM);
    length += simUsbTake(wire + length, sizeof wire - length);
    unsigned at = 0;

    while (at < length)
    {
        unsigned end = at;

        while (end < length && wire[end])
        {
            ++end;
        }
        if (end == length)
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
            if (rx.request_id == wanted)
            {
                if (rx.which_body == sbb_Frame_result_tag)
                {
                    answered = 1;
                    result = rx.body.result.error;
                }
                if (rx.which_body == sbb_Frame_error_tag)
                {
                    answered = 1;
                    result = rx.body.error.code;
                }
                if (rx.which_body == sbb_Frame_read_setting_tag)
                {
                    readReply = 1;
                    settingLen = rx.body.read_setting.value.size;
                    memcpy(setting, rx.body.read_setting.value.bytes, settingLen);
                }
            }
        }
        at = end + 1;
    }
    memmove(wire, wire + at, length - at);
    length -= at;
}

static void drive(unsigned us)
{
    for (unsigned n = 0; n < us; n += 100)
    {
        simAdvanceUs(100);
        simStep(CONTEXT_SAFETY);
        simStep(CONTEXT_RUNTIME);
        simStep(CONTEXT_SYSTEM);
        pump();
    }
}

static void send(void)
{
    uint8_t raw[600];
    uint8_t packet[600];
    uint16_t size;
    uint16_t n;
    tx.request_id = wanted = ++ids;
    answered = readReply = 0;
    result = 0xffffffff;
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_encode(&tx, raw, sizeof raw, &size));
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_frame(raw, size, packet, sizeof packet, &n));
    simUsbInject(packet, n);

    for (unsigned i = 0; i < 8; ++i)
    {
        pump();
    }
}

static void write(uint16_t key, const uint8_t *bytes, unsigned size)
{
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_write_setting_tag;
    tx.body.write_setting.key = key;
    tx.body.write_setting.value.size = (pb_size_t)size;
    memcpy(tx.body.write_setting.value.bytes, bytes, size);
    send();
}

void setUp(void)
{
    test_reset_all();
    length = ids = 0;
    answered = readReply = 0;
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
}

void tearDown(void)
{
}

static void test_read_default_write_live_led_and_reject_calibration(void)
{
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_read_setting_tag;
    tx.body.read_setting.key = SETTING_LED_BRIGHTNESS_PCT;
    send();
    TEST_ASSERT_TRUE(readReply);
    TEST_ASSERT_EQUAL(1, settingLen);
    TEST_ASSERT_EQUAL(10, setting[0]);
    row_manager_configure_row(2, ROW_MODE_INPUT, OWNER_FLOW, 0);
    drive(20000);
    uint8_t brightness = 1;
    write(SETTING_LED_BRIGHTNESS_PCT, &brightness, 1);
    TEST_ASSERT_TRUE(answered);
    TEST_ASSERT_EQUAL(ERR_OK, result);
    drive(25000);
    uint8_t colors[16][3];
    simGetLeds(colors);
    TEST_ASSERT_EQUAL(2, colors[2][1]);
    brightness = 10;
    write(SETTING_LED_BRIGHTNESS_PCT, &brightness, 1);
    TEST_ASSERT_EQUAL(ERR_OK, result);
    drive(25000);
    simGetLeds(colors);
    TEST_ASSERT_EQUAL(25, colors[2][1]); /* normalized0.1 =10percent */
    brightness = 0;
    write(SETTING_LED_BRIGHTNESS_PCT, &brightness, 1);
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, result);
    float gain = 1;
    write(SETTING_CAL_CURRENT_GAIN, (uint8_t *)&gain, 4);
    TEST_ASSERT_EQUAL(SYS_KEY_NOT_ALLOWED, result);
}

static void test_current_limit_only_replies_after_hardware_and_nvs(void)
{
    uint8_t limit[2] = {
        200,
        0,
    };
    write(SETTING_USER_CURRENT_LIMIT_MA, limit, 2);
    TEST_ASSERT_FALSE(answered);
    drive(10000);
    TEST_ASSERT_TRUE(answered);
    TEST_ASSERT_EQUAL(ERR_OK, result);
    TEST_ASSERT_EQUAL(4160, ((unsigned)powerRegs[14] << 8) | powerRegs[15]);
    uint16_t stored;
    uint16_t n;
    TEST_ASSERT_EQUAL(ERR_OK, hal_kv_get(SETTING_USER_CURRENT_LIMIT_MA, (uint8_t *)&stored, 2, &n));
    TEST_ASSERT_EQUAL(200, stored);
}

static void test_current_limit_persist_failure_rolls_back(void)
{
    uint8_t limit[2] = {
        200,
        0,
    };
    simStorageFailNext(0, 0, 1);
    write(SETTING_USER_CURRENT_LIMIT_MA, limit, 2);
    drive(15000);
    TEST_ASSERT_TRUE(answered);
    TEST_ASSERT_EQUAL(HAL_IO, result);
    uint16_t current;
    TEST_ASSERT_EQUAL(HAL_IO, safety_supervisor_limit_state(&current));
    TEST_ASSERT_EQUAL(300, current);
    TEST_ASSERT_EQUAL(6240, ((unsigned)powerRegs[14] << 8) | powerRegs[15]);
}

static void test_vport_request_runs_in_runtime_and_preserves_enable(void)
{
    uint8_t source = 1;
    write(SETTING_VPORT_SOURCE, &source, 1);
    TEST_ASSERT_FALSE(answered);
    drive(30000);
    TEST_ASSERT_TRUE(answered);
    TEST_ASSERT_EQUAL(ERR_OK, result);
    TEST_ASSERT_EQUAL(1, simGetSignal(SIGNAL_VPORT_SEL));
    TEST_ASSERT_EQUAL(0, simGetSignal(SIGNAL_VPORT_EN));
    uint8_t stored;
    uint16_t n;
    TEST_ASSERT_EQUAL(ERR_OK, settings_read(SETTING_VPORT_SOURCE, &stored, 1, &n));
    TEST_ASSERT_EQUAL(1, stored);
    row_manager_configure_row(2, ROW_MODE_INPUT, OWNER_FLOW, 0);
    drive(20000);
    source = 0;
    write(SETTING_VPORT_SOURCE, &source, 1);
    drive(3000);
    TEST_ASSERT_TRUE(answered);
    TEST_ASSERT_EQUAL(ROW_FORBIDDEN, result);
    settings_read(SETTING_VPORT_SOURCE, &stored, 1, &n);
    TEST_ASSERT_EQUAL(1, stored);
}

static void test_factory_preserves_all_calibration_stops_vm_and_erases_packages(void)
{
    /* Real autostart PT configures INPUT, then remains loaded during reset. */
    test_reset_all();
    length = ids = 0;
    answered = readReply = 0;
    simAddI2cWordDevice(BUS_I2C_INTERNAL, 0x40, powerRegs, sizeof powerRegs);
    simAddBackboneExpanders();
    firmware_start_package(capture_fixture_sbp, sizeof capture_fixture_sbp);
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_hello_tag;
    tx.body.hello.protocol_version = 1;
    send();
    drive(150000);
    uint8_t contexts = 0;
    interpreter_count(&contexts);
    TEST_ASSERT_EQUAL(1, contexts);
    float gain = .95f;
    TEST_ASSERT_EQUAL(
        ERR_OK,
        settings_write(SETTING_CAL_CURRENT_GAIN, (uint8_t *)&gain, 4, SETTINGS_FACTORY_OWNER));
    uint8_t extra[3] = {
        12,
        34,
        56,
    };
    hal_kv_set(0x6f, extra, 3);
    uint8_t marker[64] = {0};

    for (PartitionId p = PARTITION_PKG_0; p <= PARTITION_BLACKBOX; ++p)
    {
        hal_storage_write(p, 0, marker, sizeof marker);
    }
    row_manager_configure_row(4, ROW_MODE_NET, OWNER_FLOW, 0);
    drive(20000);
    simSetRowMv(4, 1000);
    TEST_ASSERT_EQUAL(ERR_OK, generator_reference_begin(0, 4, 1, 77));
    drive(10000);
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_factory_reset_tag;
    send();
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, result);
    TEST_ASSERT_FALSE(simRestartRequested());
    tx.body.factory_reset.confirm = 1;
    send();
    TEST_ASSERT_FALSE(answered);
    drive(200000);
    TEST_ASSERT_TRUE(answered);
    TEST_ASSERT_EQUAL(ERR_OK, result);
    TEST_ASSERT_TRUE(simRestartRequested());
    TEST_ASSERT_EQUAL(0, simGetReferenceMv());
    interpreter_count(&contexts);
    TEST_ASSERT_EQUAL(0, contexts);
    uint8_t bytes[64];
    uint16_t n;
    TEST_ASSERT_EQUAL(ERR_OK, hal_kv_get(0x6f, bytes, sizeof bytes, &n));
    TEST_ASSERT_EQUAL(3, n);
    TEST_ASSERT_EQUAL_MEMORY(extra, bytes, 3);
    float got;
    hal_kv_get(SETTING_CAL_CURRENT_GAIN, (uint8_t *)&got, 4, &n);
    TEST_ASSERT_FLOAT_WITHIN(.0001f, gain, got);

    for (PartitionId p = PARTITION_PKG_0; p <= PARTITION_BLACKBOX; ++p)
    {
        TEST_ASSERT_EQUAL(ERR_OK, hal_storage_read(p, 0, bytes, sizeof bytes));

        for (unsigned i = 0; i < sizeof bytes; ++i)
        {
            TEST_ASSERT_EQUAL(255, bytes[i]);
        }
    }
    settings_read(SETTING_LED_BRIGHTNESS_PCT, bytes, sizeof bytes, &n);
    TEST_ASSERT_EQUAL(10, bytes[0]);
    /* Recreate the actual firmware after modeled restart: persisted values,
     * not the reset operation's old RAM cache, must retain calibration. */
    simRestart();
    length = ids = 0;
    answered = readReply = 0;
    TEST_ASSERT_EQUAL(ERR_OK,
                      simAddI2cWordDevice(BUS_I2C_INTERNAL, 0x40, powerRegs, sizeof powerRegs));
    TEST_ASSERT_EQUAL(ERR_OK, simAddBackboneExpanders());
    firmware_start();
    drive(150000);
    TEST_ASSERT_EQUAL(ERR_OK, settings_read(SETTING_LED_BRIGHTNESS_PCT, bytes, sizeof bytes, &n));
    TEST_ASSERT_EQUAL(10, bytes[0]);
    TEST_ASSERT_EQUAL(ERR_OK, settings_read(SETTING_CAL_CURRENT_GAIN, (uint8_t *)&got, 4, &n));
    TEST_ASSERT_FLOAT_WITHIN(.0001f, gain, got);
    TEST_ASSERT_EQUAL(ERR_OK, hal_kv_get(0x6f, bytes, sizeof bytes, &n));
    TEST_ASSERT_EQUAL(3, n);
    TEST_ASSERT_EQUAL_MEMORY(extra, bytes, 3);
    TEST_ASSERT_EQUAL(ERR_OK, interpreter_count(&contexts));
    TEST_ASSERT_EQUAL(0, contexts);
}

static void test_vport_busy_is_not_a_successful_commit(void)
{
    row_manager_detach_all();
    uint8_t source = 1;
    write(SETTING_VPORT_SOURCE, &source, 1);
    TEST_ASSERT_TRUE(answered);
    TEST_ASSERT_EQUAL(HAL_BUSY, result);
    drive(20000);
    uint8_t stored = 99;
    uint16_t size;
    TEST_ASSERT_EQUAL(ERR_OK, settings_read(SETTING_VPORT_SOURCE, &stored, 1, &size));
    TEST_ASSERT_EQUAL(0, stored);
}

static void test_factory_erase_failure_reports_error_and_allows_retry(void)
{
    uint8_t brightness = 70;
    write(SETTING_LED_BRIGHTNESS_PCT, &brightness, 1);
    TEST_ASSERT_EQUAL(ERR_OK, result);
    uint8_t extra[3] = {
        12,
        34,
        56,
    };
    hal_kv_set(0x6f, extra, 3);
    simStorageFailNext(0, 1, 0);
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_factory_reset_tag;
    tx.body.factory_reset.confirm = 1;
    send();
    drive(100000);
    TEST_ASSERT_TRUE(answered);
    TEST_ASSERT_EQUAL(HAL_IO, result);
    TEST_ASSERT_FALSE(simRestartRequested());
    uint8_t bytes[32];
    uint16_t n;
    TEST_ASSERT_EQUAL(ERR_OK, hal_kv_get(0x6f, bytes, sizeof bytes, &n));
    TEST_ASSERT_EQUAL_MEMORY(extra, bytes, 3);
    settings_read(SETTING_LED_BRIGHTNESS_PCT, bytes, sizeof bytes, &n);
    TEST_ASSERT_EQUAL(70, bytes[0]);
    send();
    drive(150000);
    TEST_ASSERT_TRUE(answered);
    TEST_ASSERT_EQUAL(ERR_OK, result);
    TEST_ASSERT_TRUE(simRestartRequested());
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_vport_busy_is_not_a_successful_commit);
    RUN_TEST(test_factory_erase_failure_reports_error_and_allows_retry);
    RUN_TEST(test_read_default_write_live_led_and_reject_calibration);
    RUN_TEST(test_current_limit_only_replies_after_hardware_and_nvs);
    RUN_TEST(test_current_limit_persist_failure_rolls_back);
    RUN_TEST(test_vport_request_runs_in_runtime_and_preserves_enable);
    RUN_TEST(test_factory_preserves_all_calibration_stops_vm_and_erases_packages);
    return UNITY_END();
}
