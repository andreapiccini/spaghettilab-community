# Module generator (middleware). Backlog: FND-01, build macro from FND-04.
include(${CMAKE_CURRENT_LIST_DIR}/../../cmake/sbb_module.cmake)
sbb_module(REQUIRES common generated row_manager rows analog system internal_bus platform_services meter diagnostics pwm_capture health_supervisor row_adc)
