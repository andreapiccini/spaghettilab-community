# Module firmware_update (middleware). Backlog: FND-01, build macro from FND-04.
include(${CMAKE_CURRENT_LIST_DIR}/../../cmake/sbb_module.cmake)
sbb_module(REQUIRES can_bridge common generated flow_channel storage checksum led_manager internal_bus system platform_services health_supervisor diagnostics)
