# Backlog: SCH-01..04. No dependency from interpreter to scheduler.
include(${CMAKE_CURRENT_LIST_DIR}/../../cmake/sbb_module.cmake)
set(_row_admission_defines)
if(SBB_EXPERIMENT_ROW_ADMISSION_SNAPSHOT)
  list(APPEND _row_admission_defines SBB_EXPERIMENT_ROW_ADMISSION_SNAPSHOT=1)
endif()
if(SBB_EXPERIMENT_DEADLINE_BURST_BUDGET)
  list(APPEND _row_admission_defines SBB_EXPERIMENT_DEADLINE_BURST_BUDGET=1
       SBB_DEADLINE_URGENT_INSTRUCTIONS=${SBB_DEADLINE_URGENT_INSTRUCTIONS})
endif()
sbb_module(REQUIRES runtime_services common generated platform_services interpreter internal_bus
           diagnostics row_manager io_access device_registry meter generator DEFINES ${_row_admission_defines})
