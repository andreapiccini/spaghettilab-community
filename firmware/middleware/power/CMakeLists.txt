# Backlog: PWR-01.
include(${CMAKE_CURRENT_LIST_DIR}/../../cmake/sbb_module.cmake)
sbb_module(REQUIRES can_bridge flow_channel diagnostics settings common bus storage platform_services internal_bus generated)
