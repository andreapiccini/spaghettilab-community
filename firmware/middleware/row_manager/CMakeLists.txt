# Backlog: ROW-02.
include(${CMAKE_CURRENT_LIST_DIR}/../../cmake/sbb_module.cmake)
sbb_module(REQUIRES flow_channel settings common generated safety_supervisor internal_bus pin pulse analog rows power storage platform_services diagnostics row_adc)
