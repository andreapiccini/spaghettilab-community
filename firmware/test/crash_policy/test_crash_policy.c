/** SYS-03: durable crash counting, RTC-driven clean resets and safe latch. */
#include <string.h>
#include "unity.h"
#include "test_support.h"
#include "entry.h"
#include "message_codec.h"
#include "mode_manager.h"
#include "settings.h"
#include "health_supervisor.h"
#include "hal_system.h"
#include "hal_storage.h"
#include "sim_control.h"
#include "system_tables.h"
#include "error_codes.h"
static uint8_t power[16];

static void chips(void)
{
    memset(power, 0, sizeof power);
    power[8] = 6;
    power[9] = 0x40;
    TEST_ASSERT_EQUAL(ERR_OK, simAddI2cWordDevice(BUS_I2C_INTERNAL, 0x40, power, sizeof power));
    TEST_ASSERT_EQUAL(ERR_OK, simAddBackboneExpanders());
}

void setUp(void)
{
    test_reset_all();
    chips();
}

void tearDown(void)
{
}

static uint8_t count(void)
{
    uint8_t value;
    uint16_t size;
    TEST_ASSERT_EQUAL(ERR_OK, settings_read(SETTING_CRASH_COUNT, &value, 1, &size));
    return value;
}

static BoardMode mode(void)
{
    BoardMode value;
    TEST_ASSERT_EQUAL(ERR_OK, mode_manager_current(&value));
    return value;
}

static void reboot(ResetReason reason)
{
    simSetResetReason(reason);
    simRestart();
    chips();
    firmware_start();
}

static void test_three_real_reboots_latch_safe_and_clean_boot_does_not_clear(void)
{
    firmware_start();
    TEST_ASSERT_EQUAL(0, count());
    reboot(RESET_CRASH);
    TEST_ASSERT_EQUAL(1, count());
    TEST_ASSERT_EQUAL(BOARD_MODE_IDLE, mode());
    reboot(RESET_WATCHDOG);
    TEST_ASSERT_EQUAL(2, count());
    reboot(RESET_CRASH);
    TEST_ASSERT_EQUAL(3, count());
    TEST_ASSERT_EQUAL(BOARD_MODE_SAFE, mode());
    /* Drive the actual System renderer with all real cooperative contexts,
     * rather than proving only that Safe was selected in the mode table. */
    uint8_t halfSecondRed = 0;

    for (unsigned phase = 0; phase < 2; phase++)
    {
        for (unsigned ms = 0; ms < 500; ms++)
        {
            simAdvanceUs(1000);
            simStep(CONTEXT_SAFETY);
            simStep(CONTEXT_RUNTIME);
            simStep(CONTEXT_COMM);
            simStep(CONTEXT_CAN);
            simStep(CONTEXT_SYSTEM);
        }
        uint8_t colors[16][3];
        simGetLeds(colors);
        TEST_ASSERT_GREATER_THAN(0, colors[0][0]);

        for (unsigned row = 0; row < 16; row++)
        {
            TEST_ASSERT_EQUAL(colors[0][0], colors[row][0]);
            TEST_ASSERT_EQUAL(0, colors[row][1]);
            TEST_ASSERT_EQUAL(0, colors[row][2]);
        }
        if (!phase)
        {
            halfSecondRed = colors[0][0];
        }
        else
        {
            TEST_ASSERT_GREATER_THAN(halfSecondRed, colors[0][0]);
        }
        TEST_ASSERT_EQUAL(BOARD_MODE_SAFE, mode());
        TEST_ASSERT_FALSE(simRestartRequested());
    }
    reboot(RESET_COMMAND);
    TEST_ASSERT_EQUAL(3, count());
    TEST_ASSERT_EQUAL(BOARD_MODE_SAFE, mode());
}

static void test_clean_restart_capsule_counts_once_and_persists_part(void)
{
    firmware_start();

    /* Simulate a Runtime failure with real rounds in every other context. */
    for (unsigned n = 0; n < 15000 && !simRestartRequested(); ++n)
    {
        simAdvanceUs(100);
        simStep(CONTEXT_SAFETY);
        simStep(CONTEXT_COMM);
        simStep(CONTEXT_CAN);
        simStep(CONTEXT_SYSTEM);
    }
    TEST_ASSERT_TRUE(simRestartRequested());
    simRestart();
    chips();
    firmware_start();
    TEST_ASSERT_EQUAL(1, count());
    HealthResetCause capsule;
    TEST_ASSERT_EQUAL(HAL_EMPTY, health_supervisor_peek_reset(&capsule));
    reboot(RESET_COMMAND);
    TEST_ASSERT_EQUAL(1, count());
}

static void test_counter_saturates_and_power_on_retains_history(void)
{
    uint8_t value = 255;
    TEST_ASSERT_EQUAL(ERR_OK, settings_write(SETTING_CRASH_COUNT, &value, 1, LOG_SOURCE_SYSTEM));
    simSetResetReason(RESET_CRASH);
    firmware_start();
    TEST_ASSERT_EQUAL(255, count());
    TEST_ASSERT_EQUAL(BOARD_MODE_SAFE, mode());
    reboot(RESET_POWER_ON);
    TEST_ASSERT_EQUAL(255, count());
    TEST_ASSERT_EQUAL(BOARD_MODE_SAFE, mode());
}

static ErrorCode exitSafeRequest(uint8_t confirm, uint32_t id)
{
    sbb_Frame tx = sbb_Frame_init_zero;
    tx.which_body = sbb_Frame_exit_safe_mode_tag;
    tx.request_id = id;
    tx.body.exit_safe_mode.confirm = confirm;
    uint8_t raw[600];
    uint8_t wire[8192];
    uint16_t len;
    uint16_t size;
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_encode(&tx, raw, sizeof raw, &len));
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_frame(raw, len, wire, sizeof wire, &size));
    unsigned used = 0;
    if (id == 1)
    {
        sbb_Frame hello = sbb_Frame_init_zero;
        hello.which_body = sbb_Frame_hello_tag;
        hello.request_id = 1000;
        hello.body.hello.protocol_version = 1;
        uint8_t greeting[600];
        uint16_t helloLen;
        uint16_t helloSize;
        message_codec_encode(&hello, raw, sizeof raw, &helloLen);
        message_codec_frame(raw, helloLen, greeting, sizeof greeting, &helloSize);
        simUsbInject(greeting, helloSize);

        for (unsigned n = 0; n < 20; ++n)
        {
            simStep(CONTEXT_COMM);
            (void)simUsbTake(greeting, sizeof greeting);
        }
        message_codec_encode(&tx, raw, sizeof raw, &len);
        message_codec_frame(raw, len, wire, sizeof wire, &size);
    }
    simUsbInject(wire, size);

    for (unsigned n = 0; n < 40; ++n)
    {
        simStep(CONTEXT_COMM);
        used += simUsbTake(wire + used, sizeof wire - used);
        unsigned at = 0;

        while (at < used)
        {
            unsigned end = at;

            while (end < used && wire[end])
            {
                ++end;
            }
            if (end == used)
            {
                break;
            }
            sbb_Frame rx;
            TEST_ASSERT_EQUAL(ERR_OK,
                              message_codec_unframe(wire + at, end - at, raw, sizeof raw, &len));
            TEST_ASSERT_EQUAL(ERR_OK, message_codec_decode(raw, len, &rx));
            if (rx.request_id == id && rx.which_body == sbb_Frame_result_tag)
            {
                return rx.body.result.error;
            }
            at = end + 1;
        }
        memmove(wire, wire + at, used - at);
        used -= at;
    }
    TEST_FAIL_MESSAGE("No ExitSafeMode reply");
    return HAL_TIMEOUT;
}

static void test_flow_requires_confirmation_and_clears_crash_latch(void)
{
    uint8_t value = 3;
    settings_write(SETTING_CRASH_COUNT, &value, 1, LOG_SOURCE_SYSTEM);
    firmware_start();
    TEST_ASSERT_EQUAL(BOARD_MODE_SAFE, mode());
    TEST_ASSERT_EQUAL(PRG_STATE_NOT_ALLOWED, exitSafeRequest(0, 1));
    TEST_ASSERT_EQUAL(3, count());
    TEST_ASSERT_EQUAL(ERR_OK, exitSafeRequest(1, 2));
    TEST_ASSERT_EQUAL(0, count());
    TEST_ASSERT_EQUAL(BOARD_MODE_STANDBY, mode());

    for (unsigned n = 0; n < 3; n++)
    {
        TEST_ASSERT_EQUAL(ERR_OK, mode_manager_round());
        TEST_ASSERT_EQUAL(BOARD_MODE_STANDBY, mode());
    }
    TEST_ASSERT_EQUAL(PRG_STATE_NOT_ALLOWED, exitSafeRequest(1, 3));
    reboot(RESET_COMMAND);
    TEST_ASSERT_EQUAL(BOARD_MODE_IDLE, mode());
    TEST_ASSERT_EQUAL(0, count());
}

static void test_corrupt_persistent_count_cannot_masquerade_as_zero(void)
{
    uint8_t invalid[2] = {
        0,
        0,
    };
    TEST_ASSERT_EQUAL(ERR_OK, hal_kv_set(SETTING_CRASH_COUNT, invalid, sizeof invalid));
    firmware_start();
    TEST_ASSERT_EQUAL(BOARD_MODE_SAFE, mode());
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, settings_read_state(SETTING_CRASH_COUNT));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_corrupt_persistent_count_cannot_masquerade_as_zero);
    RUN_TEST(test_flow_requires_confirmation_and_clears_crash_latch);
    RUN_TEST(test_three_real_reboots_latch_safe_and_clean_boot_does_not_clear);
    RUN_TEST(test_clean_restart_capsule_counts_once_and_persists_part);
    RUN_TEST(test_counter_saturates_and_power_on_retains_history);
    return UNITY_END();
}
