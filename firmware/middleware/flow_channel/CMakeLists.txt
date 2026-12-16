# Backlog COM-02..06: handlers register from app, no upward dependencies.
include(${CMAKE_CURRENT_LIST_DIR}/../../cmake/sbb_module.cmake)
sbb_module(REQUIRES common generated message_codec internal_bus diagnostics comm rows
           platform_services system radio checksum DEFINES FW_VERSION="${FW_VERSION}")
