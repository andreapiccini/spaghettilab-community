# Module can_bridge (middleware). Backlog: FND-01, build macro from FND-04.
include(${CMAKE_CURRENT_LIST_DIR}/../../cmake/sbb_module.cmake)
sbb_module(REQUIRES flow_channel message_codec common generated libcanard o1heap comm platform_services system internal_bus diagnostics settings checksum DEFINES FW_VERSION="${FW_VERSION}")
