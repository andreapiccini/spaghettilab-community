# Actual ESP32S3 backend compiled with deterministic SDK boundaries, not timing evidence.
target_include_directories(test_deadline_clock_hal BEFORE PRIVATE ${CMAKE_CURRENT_LIST_DIR}/fake)
# Buildable negative oracle: not a passing CTest and never firmware.
add_executable(test_deadline_clock_hal_legacy ${CMAKE_CURRENT_LIST_DIR}/test_deadline_clock_hal.c)
target_include_directories(test_deadline_clock_hal_legacy BEFORE PRIVATE ${CMAKE_CURRENT_LIST_DIR}/fake)
target_compile_definitions(test_deadline_clock_hal_legacy PRIVATE SBB_TEST_LEGACY_CLOCK=1)
target_link_libraries(test_deadline_clock_hal_legacy PRIVATE unity test_support)
