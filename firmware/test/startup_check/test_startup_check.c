/** SYS-02: explicit chip presence, readback faults and live Recovery USB. */
#include <string.h>
#include "unity.h"
#include "test_support.h"
#include "entry.h"
#include "mode_manager.h"
#include "diagnostics.h"
#include "settings.h"
#include "hal_storage.h"
#include "message_codec.h"
#include "sim_control.h"
#include "system_tables.h"
#include "interpreter.h"
#include "error_codes.h"
#include "hal_rows.h"
#include "row_manager.h"
#include "generator.h"
static uint8_t power[16];
static uint8_t expanders[3][8];
static uint8_t wire[8192];
static unsigned size;
static uint16_t voltageRaw;
static sbb_Frame tx;
static sbb_Frame rx;
static uint32_t ids;
static uint32_t wanted;
static uint8_t answered;

static void pump(void)
{
    simStep(CONTEXT_COMM);
    size += simUsbTake(wire + size, sizeof wire - size);
    unsigned at = 0;

    while (at < size)
    {
        unsigned end = at;

        while (end < size && wire[end])
        {
            ++end;
        }
        if (end == size)
        {
            break;
        }
        if (end > at)
        {
            uint8_t raw[600];
            uint16_t len;
            sbb_Frame message;
            TEST_ASSERT_EQUAL(
                ERR_OK,
                message_codec_unframe(wire + at, (uint16_t)(end - at), raw, sizeof raw, &len));
            TEST_ASSERT_EQUAL(ERR_OK, message_codec_decode(raw, len, &message));
            if (message.request_id == wanted)
            {
                rx = message;
                answered = 1;
            }
        }
        at = end + 1;
    }
    memmove(wire, wire + at, size - at);
    size -= at;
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
    uint16_t len;
    uint16_t n;
    tx.request_id = wanted = ++ids;
    answered = 0;
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_encode(&tx, raw, sizeof raw, &len));
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_frame(raw, len, packet, sizeof packet, &n));
    simUsbInject(packet, n);

    for (unsigned i = 0; i < 8; ++i)
    {
        pump();
    }
    TEST_ASSERT_TRUE(answered);
}

static void boot(uint8_t present)
{
    power[4] = (uint8_t)(voltageRaw >> 8);
    power[5] = (uint8_t)voltageRaw;
    power[8] = 6;
    power[9] = 0x40;
    if (present & 1)
    {
        simAddI2cWordDevice(BUS_I2C_INTERNAL, 0x40, power, sizeof power);
    }

    for (unsigned chip = 0; chip < 3; ++chip)
    {
        if (present & (2u << chip))
        {
            simAddI2cDevice(BUS_I2C_INTERNAL, (uint16_t)(0x20 + chip), expanders[chip], 8);
        }
    }
    firmware_start();
}

static BoardMode mode(void)
{
    BoardMode value;
    mode_manager_current(&value);
    return value;
}

static void checkFault(uint8_t address)
{
    LogRecord records[32];
    uint16_t count;
    uint32_t next;
    diagnostics_read(0, records, 32, &count, &next);
    uint8_t found = 0;

    for (unsigned i = 0; i < count; ++i)
    {
        if (records[i].message_id == SYS_HARDWARE_CHECK &&
            records[i].source == LOG_SOURCE_MODE_MANAGER && records[i].arg0 == address)
        {
            found = 1;
        }
    }
    TEST_ASSERT_TRUE(found);
}

void setUp(void)
{
    test_reset_all();
    memset(power, 0, sizeof power);
    memset(expanders, 0xff, sizeof expanders);
    size = ids = 0;
    answered = 0;
    voltageRaw = 2640;
}

void tearDown(void)
{
}

static void test_healthy_start_proves_every_gate_and_creates_runtime(void)
{
    boot(15);
    TEST_ASSERT_EQUAL(BOARD_MODE_IDLE, mode());
    TEST_ASSERT_TRUE(simContextCreated(CONTEXT_RUNTIME));
    TEST_ASSERT_TRUE(simContextCreated(CONTEXT_CAN));

    for (unsigned row = 0; row < 16; ++row)
    {
        TEST_ASSERT_EQUAL(GATES_HIZ, simGetGates((RowId)row));
    }
    TEST_ASSERT_EQUAL(0, simGetSignal(SIGNAL_VPORT_EN));
    TEST_ASSERT_EQUAL(0, simGetReferenceMv());
}

static void test_missing_each_chip_is_logged_and_has_no_runtime(void)
{
    const uint8_t addresses[] = {
        0x40,
        0x20,
        0x21,
        0x22,
    };

    for (unsigned chip = 0; chip < 4; ++chip)
    {
        if (chip == 2)
        {
            continue; /* Optional U77 is covered separately below. */
        }
        setUp();
        boot((uint8_t)(15u & ~(1u << chip)));
        TEST_ASSERT_EQUAL(BOARD_MODE_RECOVERY, mode());
        checkFault(addresses[chip]);
        TEST_ASSERT_FALSE(simContextCreated(CONTEXT_RUNTIME));
        TEST_ASSERT_FALSE(simContextCreated(CONTEXT_CAN));
        TEST_ASSERT_TRUE(simContextCreated(CONTEXT_SAFETY));
        TEST_ASSERT_TRUE(simContextCreated(CONTEXT_COMM));
        TEST_ASSERT_TRUE(simContextCreated(CONTEXT_SYSTEM));
        TEST_ASSERT_EQUAL(0, simGetSignal(SIGNAL_VPORT_EN));
    }
}

static void test_optional_matrix_absent_boots_normally_and_reports_no_features(void)
{
    boot(11); /* INA226 + both gate expanders, no U77 at0x21. */
    TEST_ASSERT_EQUAL(BOARD_MODE_IDLE, mode());
    TEST_ASSERT_TRUE(simContextCreated(CONTEXT_RUNTIME));
    TEST_ASSERT_TRUE(simContextCreated(CONTEXT_CAN));
    MatrixPresence presence;
    TEST_ASSERT_EQUAL(ERR_OK, hal_matrix_presence(&presence));
    TEST_ASSERT_EQUAL(MATRIX_ABSENT, presence);
    TEST_ASSERT_EQUAL(0, simMatrixWrites(NULL, 0xffff));

    for (unsigned row = 0; row < 16; ++row)
    {
        TEST_ASSERT_EQUAL(GATES_HIZ, simGetGates(row));
    }
    LogRecord records[32];
    uint16_t count;
    uint32_t next;
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_read(0, records, 32, &count, &next));

    for (unsigned i = 0; i < count; ++i)
    {
        TEST_ASSERT_NOT_EQUAL(SYS_HARDWARE_CHECK, records[i].message_id);
    }
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_hello_tag;
    tx.body.hello.protocol_version = 1;
    send();
    TEST_ASSERT_EQUAL(sbb_Frame_info_tag, rx.which_body);
    TEST_ASSERT_TRUE(rx.body.info.optional_hardware_known);
    TEST_ASSERT_FALSE(rx.body.info.matrix_available);
    TEST_ASSERT_FALSE(rx.body.info.buffered_reference_available);
    drive(100000);
    TEST_ASSERT_EQUAL(HAL_NOT_SUPPORTED, row_manager_configure_row(0, ROW_MODE_NET, OWNER_FLOW, 0));
    TEST_ASSERT_EQUAL(HAL_NOT_SUPPORTED, generator_reference_begin(0, 0, 1.0f, 17));
    TEST_ASSERT_EQUAL(0, simGetReferenceMv());
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_set_rows_tag;
    tx.body.set_rows.rows_count = 2;
    tx.body.set_rows.rows[0].row = 0;
    tx.body.set_rows.rows[0].mode = ROW_MODE_INPUT;
    tx.body.set_rows.rows[1].row = 1;
    tx.body.set_rows.rows[1].mode = ROW_MODE_NET;
    send();
    TEST_ASSERT_EQUAL(sbb_Frame_result_tag, rx.which_body);
    TEST_ASSERT_EQUAL(HAL_NOT_SUPPORTED, rx.body.result.error);
    TEST_ASSERT_EQUAL(1, rx.body.result.position);
    drive(20000);
    RowStatus untouched;
    TEST_ASSERT_EQUAL(ERR_OK, row_manager_row_state(0, &untouched));
    TEST_ASSERT_EQUAL(ROW_MODE_FREE, untouched.mode);
    TEST_ASSERT_EQUAL(ERR_OK, row_manager_configure_row(0, ROW_MODE_INPUT, OWNER_FLOW, 0));
    drive(20000);
    RowStatus state;
    TEST_ASSERT_EQUAL(ERR_OK, row_manager_row_state(0, &state));
    TEST_ASSERT_EQUAL(ROW_MODE_INPUT, state.mode);
    TEST_ASSERT_EQUAL(ROW_STATE_CONNECTED, state.state);
    TEST_ASSERT_EQUAL(0, simMatrixWrites(NULL, 0xffff));
}

static void test_optional_matrix_present_is_advertised_to_flow(void)
{
    boot(15);
    TEST_ASSERT_EQUAL(BOARD_MODE_IDLE, mode());
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_hello_tag;
    tx.body.hello.protocol_version = 1;
    send();
    TEST_ASSERT_EQUAL(sbb_Frame_info_tag, rx.which_body);
    TEST_ASSERT_TRUE(rx.body.info.optional_hardware_known);
    TEST_ASSERT_TRUE(rx.body.info.matrix_available);
    TEST_ASSERT_TRUE(rx.body.info.buffered_reference_available);
}

static void test_optional_probe_io_and_timeout_are_faults_not_absence(void)
{
    const ErrorCode failures[] = {
        HAL_IO,
        HAL_TIMEOUT,
    };

    for (unsigned i = 0; i < 2; ++i)
    {
        setUp();
        TEST_ASSERT_EQUAL(ERR_OK, simI2cResult(BUS_I2C_INTERNAL, 0x21, failures[i]));
        boot(15);
        TEST_ASSERT_EQUAL(BOARD_MODE_RECOVERY, mode());
        checkFault(0x21);
        MatrixPresence presence;
        TEST_ASSERT_EQUAL(ERR_OK, hal_matrix_presence(&presence));
        TEST_ASSERT_EQUAL(MATRIX_UNKNOWN, presence);
        TEST_ASSERT_FALSE(simContextCreated(CONTEXT_RUNTIME));
        TEST_ASSERT_EQUAL(0, simGetSignal(SIGNAL_VPORT_EN));
    }
}

static void test_non_hiz_readback_refuses_program_even_with_all_chips(void)
{
    simOverrideGateReadback(12, GATES_VCC, 1);
    boot(15);
    TEST_ASSERT_EQUAL(BOARD_MODE_RECOVERY, mode());
    checkFault(0x22);
    TEST_ASSERT_FALSE(simContextCreated(CONTEXT_RUNTIME));
}

static void test_recovery_keeps_usb_leds_and_diagnostics_without_mutating_flash(void)
{
    uint8_t marker[64] = {0};
    uint8_t slot = 0;
    hal_storage_write(PARTITION_PKG_0, 0, marker, sizeof marker);
    hal_kv_set(SETTING_PACKAGE_ACTIVE_SLOT, &slot, 1);
    boot(7);
    TEST_ASSERT_EQUAL(BOARD_MODE_RECOVERY, mode());
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_hello_tag;
    tx.body.hello.protocol_version = 1;
    send();
    TEST_ASSERT_EQUAL(sbb_Frame_info_tag, rx.which_body);
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_status_tag;
    send();
    TEST_ASSERT_EQUAL(sbb_Frame_status_tag, rx.which_body);
    TEST_ASSERT_EQUAL(BOARD_MODE_RECOVERY, rx.body.status.board_mode);
    const unsigned blocked[] = {
        sbb_Frame_start_tag,
        sbb_Frame_stop_tag,
        sbb_Frame_delete_tag,
        sbb_Frame_capture_tag,
        sbb_Frame_factory_reset_tag,
    };

    for (unsigned i = 0; i < sizeof blocked / sizeof blocked[0]; ++i)
    {
        memset(&tx, 0, sizeof tx);
        tx.which_body = blocked[i];
        send();
        TEST_ASSERT_EQUAL(sbb_Frame_result_tag, rx.which_body);
        TEST_ASSERT_EQUAL(PRG_STATE_NOT_ALLOWED, rx.body.result.error);
    }
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_write_setting_tag;
    tx.body.write_setting.key = SETTING_VPORT_SOURCE;
    tx.body.write_setting.value.size = 1;
    send();
    TEST_ASSERT_EQUAL(PRG_STATE_NOT_ALLOWED, rx.body.result.error);
    tx.body.write_setting.key = SETTING_BOARD_NAME;
    tx.body.write_setting.value.size = 6;
    memcpy(tx.body.write_setting.value.bytes, "repair", 6);
    send();
    TEST_ASSERT_EQUAL(ERR_OK, rx.body.result.error);
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_read_setting_tag;
    tx.body.read_setting.key = SETTING_BOARD_NAME;
    send();
    TEST_ASSERT_EQUAL(sbb_Frame_read_setting_tag, rx.which_body);
    TEST_ASSERT_EQUAL(6, rx.body.read_setting.value.size);
    TEST_ASSERT_EQUAL_MEMORY("repair", rx.body.read_setting.value.bytes, 6);
    drive(50000);
    uint8_t colors[16][3];
    simGetLeds(colors);

    for (unsigned row = 0; row < 16; ++row)
    {
        TEST_ASSERT_GREATER_THAN(0, colors[row][0]);
        TEST_ASSERT_EQUAL(0, colors[row][1]);
        TEST_ASSERT_EQUAL(0, colors[row][2]);
    }
    uint8_t bytes[64];
    hal_storage_read(PARTITION_PKG_0, 0, bytes, sizeof bytes);
    TEST_ASSERT_EQUAL_MEMORY(marker, bytes, sizeof bytes);
    uint8_t count;
    interpreter_count(&count);
    TEST_ASSERT_EQUAL(0, count);
    TEST_ASSERT_EQUAL(0, simGetSignal(SIGNAL_VPORT_EN));
}

static void test_late_probe_completion_after_timeout_stays_in_recovery(void)
{
    simSetBusLatency(BUS_I2C_INTERNAL, 150000);
    boot(15);
    TEST_ASSERT_EQUAL(BOARD_MODE_RECOVERY, mode());
    checkFault(0x40);
    TEST_ASSERT_FALSE(simContextCreated(CONTEXT_RUNTIME));
    /* Original read still owns static staging. Let it complete after boot
     * returned, while real Safety/Comm/System rounds continue. */
    drive(250000);
    TEST_ASSERT_EQUAL(BOARD_MODE_RECOVERY, mode());
    TEST_ASSERT_EQUAL(0, simGetSignal(SIGNAL_VPORT_EN));
    TEST_ASSERT_EQUAL(PRG_STATE_NOT_ALLOWED, mode_manager_boot());
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_hello_tag;
    tx.body.hello.protocol_version = 1;
    send();
    TEST_ASSERT_EQUAL(sbb_Frame_info_tag, rx.which_body);
}

static void test_led_driver_failure_warns_without_blocking_healthy_firmware(void)
{
    boot(15);
    simLedFailNext();
    drive(50000);
    TEST_ASSERT_EQUAL(BOARD_MODE_IDLE, mode());
    TEST_ASSERT_TRUE(simContextCreated(CONTEXT_RUNTIME));
    LogRecord records[32];
    uint16_t count;
    uint32_t next;
    diagnostics_read(0, records, 32, &count, &next);
    uint8_t found = 0;

    for (unsigned i = 0; i < count; ++i)
    {
        if (records[i].source == LOG_SOURCE_LED_MANAGER && records[i].message_id == HAL_IO &&
            (records[i].level_boot & 3) == LOG_WARNING)
        {
            found = 1;
        }
    }
    TEST_ASSERT_TRUE(found);
}

static void test_voltage_range_and_saved_factory_gain_are_checked(void)
{
    voltageRaw = 4800;
    boot(15);
    TEST_ASSERT_EQUAL(BOARD_MODE_RECOVERY, mode());
    checkFault(0x40);
    setUp();
    voltageRaw = 4200;
    boot(15);
    TEST_ASSERT_EQUAL(BOARD_MODE_IDLE, mode()); /* 5.25 V */
    setUp();
    float gain = 1.1f;
    hal_kv_set(SETTING_CAL_VOLTAGE_GAIN, (uint8_t *)&gain, 4);
    voltageRaw = 4000;
    boot(15);
    TEST_ASSERT_EQUAL(BOARD_MODE_RECOVERY, mode());
    checkFault(0x40); /* calibrated 5.5 V */
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_voltage_range_and_saved_factory_gain_are_checked);
    RUN_TEST(test_led_driver_failure_warns_without_blocking_healthy_firmware);
    RUN_TEST(test_late_probe_completion_after_timeout_stays_in_recovery);
    RUN_TEST(test_healthy_start_proves_every_gate_and_creates_runtime);
    RUN_TEST(test_missing_each_chip_is_logged_and_has_no_runtime);
    RUN_TEST(test_non_hiz_readback_refuses_program_even_with_all_chips);
    RUN_TEST(test_recovery_keeps_usb_leds_and_diagnostics_without_mutating_flash);
    RUN_TEST(test_optional_matrix_absent_boots_normally_and_reports_no_features);
    RUN_TEST(test_optional_matrix_present_is_advertised_to_flow);
    RUN_TEST(test_optional_probe_io_and_timeout_are_faults_not_absence);
    return UNITY_END();
}
