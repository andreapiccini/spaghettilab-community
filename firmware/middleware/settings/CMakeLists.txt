# Module settings (middleware). Backlog: FND-01, build macro from FND-04.
include(${CMAKE_CURRENT_LIST_DIR}/../../cmake/sbb_module.cmake)
sbb_module(REQUIRES common generated storage internal_bus flow_channel platform_services system diagnostics health_supervisor)
