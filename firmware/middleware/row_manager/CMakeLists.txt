# Backlog: ROW-02.
include(${CMAKE_CURRENT_LIST_DIR}/../../cmake/sbb_module.cmake)
set(_row_admission_defines)
if(SBB_EXPERIMENT_ROW_ADMISSION_SNAPSHOT)
  list(APPEND _row_admission_defines SBB_EXPERIMENT_ROW_ADMISSION_SNAPSHOT=1)
endif()
sbb_module(REQUIRES flow_channel settings common generated safety_supervisor internal_bus pin pulse analog rows power storage platform_services diagnostics row_adc DEFINES ${_row_admission_defines})
