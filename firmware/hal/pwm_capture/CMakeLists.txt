# HAL family pwm_capture (header only). Backlog: FND-01, HAL-01.
# The functions are implemented by platform/sim and platform/<micro>.
include(${CMAKE_CURRENT_LIST_DIR}/../../cmake/sbb_module.cmake)
sbb_module(REQUIRES common platform_services)
