target_sources(test_bench_diagnostics PRIVATE
  ${CMAKE_SOURCE_DIR}/platform/esp32s3/bench/bench_pwm.c
  ${CMAKE_SOURCE_DIR}/platform/esp32s3/bench/bench_irq.c)
target_include_directories(test_bench_diagnostics PRIVATE
  ${CMAKE_SOURCE_DIR}/platform/esp32s3/bench ${CMAKE_SOURCE_DIR}/platform/esp32s3)
target_link_libraries(test_bench_diagnostics PRIVATE backbone)
