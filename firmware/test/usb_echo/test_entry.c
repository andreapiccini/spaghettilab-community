/** Actual ESP app_main, diagnostic build; only HAL/RTOS boundaries modeled. */
#include "unity.h"
#include "hal_system.h"
#include "hal_pin.h"
#include "hal_analog.h"
#include "hal_platform_services.h"
#include "error_codes.h"
#include "freertos/task.h"

void app_main(void);

enum
{
    FAIL_NONE,
    FAIL_VPORT,
    FAIL_GENERATOR,
    FAIL_ROW,
    FAIL_QUEUE,
    FAIL_ARM,
    FAIL_INHIBIT,
    FAIL_START,
    FAIL_GUARD
};

static unsigned failure;
static unsigned stage;
static unsigned pins;
static unsigned armed;
static unsigned inhibited;
static unsigned starts;
static unsigned rounds;
static unsigned delays;
static unsigned restarts;
static unsigned allocations;
static int alertToken;

void setUp(void)
{
    failure = FAIL_NONE;
    stage = pins = armed = inhibited = starts = rounds = delays = 0;
    restarts = allocations = 0;
}

void tearDown(void)
{
}

ErrorCode hal_boot_guard_start(uint32_t ms)
{
    TEST_ASSERT_EQUAL(0, stage);
    TEST_ASSERT_EQUAL(30000, ms);
    stage = 1;
    if (failure == FAIL_GUARD)
    {
        return HAL_IO;
    }
    else
    {
        return ERR_OK;
    }
}

ErrorCode hal_restart(void)
{
    ++restarts;
    return ERR_OK;
}

ErrorCode hal_signal_write(SignalId signal, uint8_t level)
{
    TEST_ASSERT_EQUAL(1, stage);
    TEST_ASSERT_EQUAL(SIGNAL_VPORT_EN, signal);
    TEST_ASSERT_EQUAL(0, level);
    stage = 2;
    if (failure == FAIL_VPORT)
    {
        return HAL_IO;
    }
    else
    {
        return ERR_OK;
    }
}

ErrorCode hal_analog_write(SignalId signal, uint16_t mv)
{
    TEST_ASSERT_EQUAL(2, stage);
    TEST_ASSERT_EQUAL(SIGNAL_GEN_PWM, signal);
    TEST_ASSERT_EQUAL(0, mv);
    stage = 3;
    if (failure == FAIL_GENERATOR)
    {
        return HAL_IO;
    }
    else
    {
        return ERR_OK;
    }
}

ErrorCode hal_pin_mode(RowId row, PinMode mode)
{
    TEST_ASSERT_EQUAL(3, stage);
    TEST_ASSERT_EQUAL(pins, row);
    TEST_ASSERT_EQUAL(PIN_INPUT, mode);
    ++pins;
    if (failure == FAIL_ROW && row == 5)
    {
        return HAL_IO;
    }
    else
    {
        return ERR_OK;
    }
}

ErrorCode hal_queue_create(uint16_t slots, uint16_t size, HalQueue **queue)
{
    TEST_ASSERT_EQUAL(16, pins);
    TEST_ASSERT_EQUAL(4, slots);
    TEST_ASSERT_EQUAL(sizeof(HalCompletion), size);
    ++allocations;
    if (failure == FAIL_QUEUE)
    {
        return SYS_OUT_OF_MEMORY;
    }
    *queue = (HalQueue *)&alertToken;
    return ERR_OK;
}

ErrorCode hal_safety_alert_arm(HalQueue *queue)
{
    TEST_ASSERT_EQUAL(16, pins);
    TEST_ASSERT_EQUAL_PTR(&alertToken, queue);
    if (failure == FAIL_ARM)
    {
        return HAL_IO;
    }
    armed = 1;
    stage = 4;
    return ERR_OK;
}

ErrorCode hal_safety_output_inhibit(void)
{
    if (failure == FAIL_GUARD)
    {
        return HAL_INVALID_PARAM;
    }
    /* Real cold-boot contract, unlike an unconditional-success fake. */
    if (!armed)
    {
        return HAL_INVALID_PARAM;
    }
    TEST_ASSERT_EQUAL(4, stage);
    if (failure == FAIL_INHIBIT)
    {
        return HAL_IO;
    }
    inhibited = 1;
    stage = 5;
    return ERR_OK;
}

ErrorCode usbEchoStart(void)
{
    ++starts;
    TEST_ASSERT_TRUE(armed);
    TEST_ASSERT_TRUE(inhibited);
    TEST_ASSERT_EQUAL(5, stage);
    if (failure == FAIL_START)
    {
        return HAL_IO;
    }
    else
    {
        return ERR_OK;
    }
}

ErrorCode usbEchoRound(void)
{
    ++rounds;
    TEST_ASSERT_TRUE(inhibited);
    if (rounds == 1)
    {
        return ERR_OK;
    }
    else
    {
        return HAL_IO;
    }
}

void vTaskDelay(TickType_t ticks)
{
    TEST_ASSERT_EQUAL(1, ticks);
    ++delays;
}

static void noEchoAfterFailure(unsigned which)
{
    failure = which;
    app_main();
    TEST_ASSERT_EQUAL(16, pins);
    TEST_ASSERT_EQUAL(0, starts);
    TEST_ASSERT_EQUAL(0, rounds);
    TEST_ASSERT_EQUAL(0, delays);
}

/* Queue failure must precede the first successful initialization, since the
 * actual entry deliberately retains its one diagnostic queue across retries. */
static void test_queue_failure_cannot_start_usb(void)
{
    noEchoAfterFailure(FAIL_QUEUE);
    TEST_ASSERT_EQUAL(1, allocations);
}

static void test_safe_outputs_arm_inhibit_then_echo(void)
{
    app_main();
    TEST_ASSERT_EQUAL(16, pins);
    TEST_ASSERT_EQUAL(1, allocations);
    TEST_ASSERT_EQUAL(1, starts);
    TEST_ASSERT_EQUAL(2, rounds);
    TEST_ASSERT_EQUAL(1, delays);
    TEST_ASSERT_EQUAL(0, restarts);
}

static void test_vport_failure_still_attempts_all_safe_defaults(void)
{
    noEchoAfterFailure(FAIL_VPORT);
    TEST_ASSERT_EQUAL(0, armed);
}

static void test_generator_failure_still_sets_all_rows_input(void)
{
    noEchoAfterFailure(FAIL_GENERATOR);
    TEST_ASSERT_EQUAL(0, armed);
}

static void test_row_failure_does_not_skip_other_rows(void)
{
    noEchoAfterFailure(FAIL_ROW);
    TEST_ASSERT_EQUAL(0, armed);
}

static void test_arm_failure_cannot_start_usb(void)
{
    noEchoAfterFailure(FAIL_ARM);
    TEST_ASSERT_EQUAL(0, inhibited);
}

static void test_inhibit_failure_cannot_start_usb(void)
{
    noEchoAfterFailure(FAIL_INHIBIT);
    TEST_ASSERT_EQUAL(1, armed);
}

static void test_usb_start_error_does_not_enter_echo_loop(void)
{
    failure = FAIL_START;
    app_main();
    TEST_ASSERT_EQUAL(1, starts);
    TEST_ASSERT_EQUAL(0, rounds);
}

static void test_guard_error_restarts_without_starting_usb(void)
{
    failure = FAIL_GUARD;
    app_main();
    TEST_ASSERT_EQUAL(1, restarts);
    TEST_ASSERT_EQUAL(0, pins);
    TEST_ASSERT_EQUAL(0, starts);
}

static void test_reentry_reuses_alert_queue_and_reinitializes_safe_defaults(void)
{
    app_main();
    TEST_ASSERT_EQUAL(0, allocations);
    TEST_ASSERT_EQUAL(16, pins);
    TEST_ASSERT_EQUAL(1, starts);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_queue_failure_cannot_start_usb);
    RUN_TEST(test_safe_outputs_arm_inhibit_then_echo);
    RUN_TEST(test_vport_failure_still_attempts_all_safe_defaults);
    RUN_TEST(test_generator_failure_still_sets_all_rows_input);
    RUN_TEST(test_row_failure_does_not_skip_other_rows);
    RUN_TEST(test_arm_failure_cannot_start_usb);
    RUN_TEST(test_inhibit_failure_cannot_start_usb);
    RUN_TEST(test_usb_start_error_does_not_enter_echo_loop);
    RUN_TEST(test_guard_error_restarts_without_starting_usb);
    RUN_TEST(test_reentry_reuses_alert_queue_and_reinitializes_safe_defaults);
    return UNITY_END();
}
