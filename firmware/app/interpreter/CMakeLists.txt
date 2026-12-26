# Module interpreter (app). Backlog: FND-01, VM-01, VM-05 (services), VM-06 (diagnostics).
include(${CMAKE_CURRENT_LIST_DIR}/../../cmake/sbb_module.cmake)
set(_sbb_publish_worker_deps)
if(SBB_EXPERIMENT_VM_PUBLISH_WORKER)
  list(APPEND _sbb_publish_worker_deps runtime_services)
endif()
sbb_module(REQUIRES ${_sbb_publish_worker_deps} common generated platform_services internal_bus diagnostics row_manager safety_supervisor io_access device_registry meter generator)

# SYS-03: deliberately blocking test service exists only in embedded demos.
if(SBB_DEMO_PACKAGE AND NOT CMAKE_BUILD_EARLY_EXPANSION)
  if(ESP_PLATFORM)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE SBB_DEMO_TEST_SERVICES=1)
  else()
    target_compile_definitions(interpreter PRIVATE SBB_DEMO_TEST_SERVICES=1)
  endif()
endif()
