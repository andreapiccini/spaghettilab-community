#include "unity.h"
void test_embedded_fixture_uses_driver_binding_path(void);
void test_temperature_conversion_application_and_unplug(void);

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_embedded_fixture_uses_driver_binding_path);
    RUN_TEST(test_temperature_conversion_application_and_unplug);
    return UNITY_END();
}
