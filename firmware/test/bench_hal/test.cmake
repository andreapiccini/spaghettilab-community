# Actual final-bench commands; model only the HAL boundary, not the command body.
target_sources(test_bench_hal PRIVATE
  ${CMAKE_SOURCE_DIR}/platform/esp32s3/bench/bench_pin.c
  ${CMAKE_SOURCE_DIR}/platform/esp32s3/bench/bench_pulse.c)
target_include_directories(test_bench_hal PRIVATE ${CMAKE_SOURCE_DIR}/platform/esp32s3/bench)
target_link_libraries(test_bench_hal PRIVATE backbone)
