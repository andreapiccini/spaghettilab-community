/** CAN-05: both real packages pass the firmware's typed verifier. */
#include "unity.h"
#include <stdio.h>
#include "test_support.h"
#include "internal_bus.h"
#include "device_registry.h"
#include "program_manager.h"
#include "../../app/program_manager/verify_devices.h"
#include "demo_temp_a_sbp.h"
#include "demo_led_b_sbp.h"

void setUp(void)
{
    test_reset_all();
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_init());
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_init());
    DeviceDescription led = {.device_id = 13,
                             .class_id = 2,
                             .board = 2,
                             .driver_chapter = 0xffff,
                             .bus = 0xff,
                             .address = 0xffff,
                             .rows = {2, 0xff, 0xff}};
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_build(&led, 1, 1));
}

void tearDown(void)
{
}

static void test_both_demo_packages_pass_typed_and_device_reference_checks(void)
{
    uint32_t at = 0;
    uint16_t ids[] = {7, 13};
    TEST_ASSERT_EQUAL(ERR_OK, program_manager_verify(demo_temp_a_sbp, sizeof demo_temp_a_sbp, &at));
    ErrorCode error = program_manager_verify(demo_led_b_sbp, sizeof demo_led_b_sbp, &at);
    if (error != ERR_OK)
    {
        printf("LED package verification: error=0x%04x position=%u\n", error, (unsigned)at);
    }
    TEST_ASSERT_EQUAL(ERR_OK, error);
    TEST_ASSERT_EQUAL(ERR_OK, program_package_check_devices(demo_temp_a_sbp, sizeof demo_temp_a_sbp,
                                                            ids, 2, &at));
    TEST_ASSERT_EQUAL(
        ERR_OK, program_package_check_devices(demo_led_b_sbp, sizeof demo_led_b_sbp, ids, 2, &at));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_both_demo_packages_pass_typed_and_device_reference_checks);
    return UNITY_END();
}
