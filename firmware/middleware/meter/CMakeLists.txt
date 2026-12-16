# Module meter (middleware). Backlog: FND-01, build macro from FND-04.
include(${CMAKE_CURRENT_LIST_DIR}/../../cmake/sbb_module.cmake)
sbb_module(REQUIRES common generated row_manager analog pin pwm_capture internal_bus platform_services flow_channel row_adc)
