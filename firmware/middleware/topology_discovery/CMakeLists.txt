# Module topology_discovery (middleware). Backlog: FND-01, build macro from FND-04.
include(${CMAKE_CURRENT_LIST_DIR}/../../cmake/sbb_module.cmake)
sbb_module(REQUIRES common generated can_bridge internal_bus flow_channel device_registry storage settings checksum system platform_services diagnostics message_codec
           DEFINES FW_VERSION="${FW_VERSION}")
