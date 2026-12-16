# Module internal_bus (middleware). Backlog: FND-01, BUS-01, BUS-04 (system).
include(${CMAKE_CURRENT_LIST_DIR}/../../cmake/sbb_module.cmake)
sbb_module(REQUIRES common generated platform_services system diagnostics)
