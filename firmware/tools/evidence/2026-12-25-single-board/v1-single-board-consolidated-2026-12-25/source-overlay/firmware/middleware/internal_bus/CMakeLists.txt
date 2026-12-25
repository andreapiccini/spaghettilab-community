# Module internal_bus (middleware). Backlog: FND-01, BUS-01, BUS-04 (system).
include(${CMAKE_CURRENT_LIST_DIR}/../../cmake/sbb_module.cmake)
set(_bus_quality_defines)
if(SBB_EXPERIMENT_BUS_QUALITY_SCAN_INDEX)
  list(APPEND _bus_quality_defines SBB_EXPERIMENT_BUS_QUALITY_SCAN_INDEX=1)
endif()
sbb_module(DEFINES ${_bus_quality_defines} REQUIRES common generated platform_services system diagnostics)
