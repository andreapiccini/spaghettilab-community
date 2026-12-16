# Actual ESP GPIO/ADC/sampler code; deterministic SDK boundary, not MCU timing.
target_sources(test_adc_gpio PRIVATE
  ${CMAKE_SOURCE_DIR}/platform/esp32s3/hal_pin_esp32s3.c
  ${CMAKE_SOURCE_DIR}/platform/esp32s3/hal_analog_esp32s3.c
  ${CMAKE_SOURCE_DIR}/platform/esp32s3/hal_sampler_esp32s3.c
  ${CMAKE_SOURCE_DIR}/platform/esp32s3/hal_pwm_capture_esp32s3.c)
target_include_directories(test_adc_gpio BEFORE PRIVATE ${CMAKE_CURRENT_LIST_DIR}/fake)
target_include_directories(test_adc_gpio PRIVATE ${CMAKE_SOURCE_DIR}/platform/esp32s3)
target_link_libraries(test_adc_gpio PRIVATE backbone pin analog)
