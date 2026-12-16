# Module io_access (middleware). Backlog: FND-01, build macro from FND-04.
include(${CMAKE_CURRENT_LIST_DIR}/../../cmake/sbb_module.cmake)
sbb_module(REQUIRES common generated row_manager pin analog bus pulse system platform_services diagnostics row_adc)
