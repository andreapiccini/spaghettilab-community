# Module mode_manager (app). Backlog: FND-01, build macro from FND-04.
include(${CMAKE_CURRENT_LIST_DIR}/../../cmake/sbb_module.cmake)
sbb_module(REQUIRES firmware_update common generated program_manager scheduler led_manager internal_bus diagnostics storage settings platform_services flow_channel safety_supervisor bus rows pin analog system health_supervisor)
