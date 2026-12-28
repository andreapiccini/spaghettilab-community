# PRG-01..05: application registers handlers, never a dependency of scheduler.
include(${CMAKE_CURRENT_LIST_DIR}/../../cmake/sbb_module.cmake)
sbb_module(REQUIRES can_bridge runtime_services common generated flow_channel storage checksum diagnostics
           topology_discovery scheduler interpreter internal_bus row_manager io_access device_registry meter generator settings platform_services health_supervisor safety_supervisor system)

# SYS-03: deliberately blocking test service exists only in embedded demos.
if(SBB_DEMO_PACKAGE AND NOT CMAKE_BUILD_EARLY_EXPANSION)
  if(ESP_PLATFORM)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE SBB_DEMO_TEST_SERVICES=1)
  else()
    target_compile_definitions(program_manager PRIVATE SBB_DEMO_TEST_SERVICES=1)
  endif()
endif()
