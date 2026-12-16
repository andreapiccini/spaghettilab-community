target_sources(test_bench_can PRIVATE ${CMAKE_SOURCE_DIR}/platform/esp32s3/bench/bench_can.c)
target_include_directories(test_bench_can BEFORE PRIVATE ${CMAKE_CURRENT_LIST_DIR}/fake)
target_include_directories(test_bench_can PRIVATE ${CMAKE_SOURCE_DIR}/platform/esp32s3/bench)

add_test(NAME bench_can_receiver_error COMMAND test_bench_can --receiver-error)
