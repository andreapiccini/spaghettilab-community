# DBG-01: no Interpreter -> DebugControl dependency; hook points outward.
include(${CMAKE_CURRENT_LIST_DIR}/../../cmake/sbb_module.cmake)
sbb_module(REQUIRES common generated interpreter scheduler flow_channel internal_bus diagnostics platform_services meter)
