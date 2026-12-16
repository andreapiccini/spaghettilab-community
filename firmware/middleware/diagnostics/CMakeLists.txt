# Module diagnostics (middleware). Backlog: FND-01, LOG-01.
# Leaf module: it must depend on nothing else, so every module can log.
include(${CMAKE_CURRENT_LIST_DIR}/../../cmake/sbb_module.cmake)
sbb_module(REQUIRES common generated platform_services storage system checksum)
