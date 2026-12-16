# Actual loop/table. Only character transport, idle scheduling and HAL command
# callbacks are modeled; hello and dispatch/help remain the production bodies.
target_sources(test_bench_console PRIVATE ${CMAKE_CURRENT_LIST_DIR}/handlers.c
  ${CMAKE_SOURCE_DIR}/platform/esp32s3/bench/bench_main.c
  ${CMAKE_SOURCE_DIR}/platform/esp32s3/bench/bench_table.c)
target_include_directories(test_bench_console BEFORE PRIVATE ${CMAKE_CURRENT_LIST_DIR}/fake)
target_include_directories(test_bench_console PRIVATE ${CMAKE_SOURCE_DIR}/platform/esp32s3/bench)
target_compile_definitions(test_bench_console PRIVATE fgetc=fixture_fgetc fgets=fixture_fgets clearerr=fixture_clearerr)
