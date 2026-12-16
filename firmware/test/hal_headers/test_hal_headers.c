/**
 * @file test_hal_headers.c
 * @brief All HAL headers compile together. Backlog: HAL-01.
 */
#include "unity.h"
#include "test_support.h"

#include "hal_analog.h"
#include "hal_bus.h"
#include "hal_comm.h"
#include "hal_led_strip.h"
#include "hal_pin.h"
#include "hal_platform_services.h"
#include "hal_pulse.h"
#include "hal_pwm_capture.h"
#include "hal_radio.h"
#include "hal_rows.h"
#include "hal_storage.h"
#include "hal_system.h"

void setUp(void)
{
    test_reset_all();
}

void tearDown(void)
{
}

/* Backlog: HAL-01. */
static void test_headers_compile(void)
{
    TEST_PASS();
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_headers_compile);
    return UNITY_END();
}
