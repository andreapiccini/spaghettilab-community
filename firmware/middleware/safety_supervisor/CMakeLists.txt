# Backlog: SAF-01.
include(${CMAKE_CURRENT_LIST_DIR}/../../cmake/sbb_module.cmake)
sbb_module(REQUIRES settings common generated power internal_bus storage system pin rows platform_services diagnostics bus analog pwm_capture)
