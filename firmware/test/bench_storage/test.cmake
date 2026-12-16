target_sources(test_bench_storage PRIVATE ${CMAKE_SOURCE_DIR}/platform/esp32s3/bench/bench_storage.c)
target_include_directories(test_bench_storage PRIVATE ${CMAKE_SOURCE_DIR}/platform/esp32s3/bench)
add_executable(test_bench_storage_runtime ${CMAKE_CURRENT_LIST_DIR}/runtime.c
  ${CMAKE_SOURCE_DIR}/platform/esp32s3/bench/bench_storage.c)
target_include_directories(test_bench_storage_runtime PRIVATE ${CMAKE_SOURCE_DIR}/platform/esp32s3/bench)
target_link_libraries(test_bench_storage_runtime PRIVATE unity platform_sim)
add_test(NAME bench_storage_runtime COMMAND test_bench_storage_runtime)
