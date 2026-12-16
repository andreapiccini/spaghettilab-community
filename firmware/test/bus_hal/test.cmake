# Actual ESP worker/admission source; SDK resource and I/O effects modeled.
target_sources(test_bus_hal PRIVATE ${CMAKE_SOURCE_DIR}/platform/esp32s3/hal_bus_esp32s3.c)
target_include_directories(test_bus_hal BEFORE PRIVATE ${CMAKE_CURRENT_LIST_DIR}/fake)
target_link_libraries(test_bus_hal PRIVATE backbone)
# Also exercise a clean boot, rather than only an already warmed worker/cache.
add_test(NAME bus_hal_i2c_cache COMMAND test_bus_hal --cache-regression)
