target_sources(test_bench_timer PRIVATE ${CMAKE_SOURCE_DIR}/platform/esp32s3/bench/bench_system.c)
target_include_directories(test_bench_timer BEFORE PRIVATE ${CMAKE_CURRENT_LIST_DIR}/fake)
target_include_directories(test_bench_timer PRIVATE ${CMAKE_SOURCE_DIR}/platform/esp32s3/bench)
