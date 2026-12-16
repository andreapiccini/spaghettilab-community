# The conversion has no SDK code: compile it directly into the PC test.
target_sources(test_pulse_symbols PRIVATE
               ${CMAKE_SOURCE_DIR}/platform/esp32s3/pulse_symbols.c)
target_include_directories(test_pulse_symbols PRIVATE
                           ${CMAKE_SOURCE_DIR}/platform/esp32s3)
