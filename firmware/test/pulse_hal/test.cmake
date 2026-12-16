# Actual target source under a modeled SDK; not a physical timing proof.
target_include_directories(test_pulse_hal BEFORE PRIVATE ${CMAKE_CURRENT_LIST_DIR}/fake)
target_include_directories(test_pulse_hal PRIVATE ${CMAKE_SOURCE_DIR}/platform/esp32s3)
target_sources(test_pulse_hal PRIVATE ${CMAKE_SOURCE_DIR}/platform/esp32s3/pulse_symbols.c)
target_link_libraries(test_pulse_hal PRIVATE backbone)
