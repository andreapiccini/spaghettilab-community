# Backlog: SCH-01..04. No dependency from interpreter to scheduler.
include(${CMAKE_CURRENT_LIST_DIR}/../../cmake/sbb_module.cmake)
sbb_module(REQUIRES common generated platform_services interpreter internal_bus
           diagnostics row_manager io_access device_registry meter generator)
