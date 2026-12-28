# Start-up module. Backlog: FND-01, FND-05 (version), CTX-01 (contexts),
# LOG-01 (diagnostics), BUS-01/BUS-04 (internal_bus), VM-01 (interpreter).
# Only module of app/ allowed to use the HAL (queues, timers, contexts).
include(${CMAKE_CURRENT_LIST_DIR}/../../cmake/sbb_module.cmake)
set(_deadline_burst_defines)
if(SBB_EXPERIMENT_DEADLINE_BURST_BUDGET)
  list(APPEND _deadline_burst_defines SBB_EXPERIMENT_DEADLINE_BURST_BUDGET=1)
endif()
if(SBB_EXPERIMENT_METER_CAPTURE_BOUNDARY)
  list(APPEND _deadline_burst_defines SBB_EXPERIMENT_METER_CAPTURE_BOUNDARY=1)
endif()
sbb_module(REQUIRES runtime_services common generated platform_services comm system radio diagnostics
           firmware_update internal_bus interpreter scheduler flow_channel program_manager power safety_supervisor row_manager led_manager io_access device_registry meter generator settings mode_manager health_supervisor debug_control can_bridge topology_discovery
           DEFINES FW_VERSION="${FW_VERSION}" ${_deadline_burst_defines})

# VM-07: compile the embedded array only in demo firmware.
if(SBB_DEMO_PACKAGE AND NOT CMAKE_BUILD_EARLY_EXPANSION)
  if(ESP_PLATFORM)
    target_include_directories(${COMPONENT_LIB} PRIVATE ${SBB_DEMO_INCLUDE})
    target_compile_definitions(${COMPONENT_LIB} PRIVATE SBB_DEMO_PACKAGE=1)
  else()
    target_include_directories(entry PRIVATE ${SBB_DEMO_INCLUDE})
    target_compile_definitions(entry PRIVATE SBB_DEMO_PACKAGE=1)
  endif()
endif()

if(SBB_DEMO_TOPOLOGY AND NOT CMAKE_BUILD_EARLY_EXPANSION)
  if(ESP_PLATFORM)
    set(_entry_target ${COMPONENT_LIB})
  else()
    set(_entry_target entry)
  endif()
  get_filename_component(_topology "${SBB_DEMO_TOPOLOGY}" ABSOLUTE
    BASE_DIR "${CMAKE_CURRENT_LIST_DIR}/../..")
  target_sources(${_entry_target} PRIVATE "${_topology}")
  target_compile_definitions(${_entry_target} PRIVATE SBB_DEMO_TOPOLOGY=1)
endif()
