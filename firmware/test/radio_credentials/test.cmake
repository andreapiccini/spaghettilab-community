target_link_libraries(test_radio_credentials PRIVATE radio storage)
# Actual platform code, isolated from the SIM secret implementation.
add_executable(test_radio_sdk_policy ${CMAKE_CURRENT_LIST_DIR}/test_sdk_policy.c
  ${CMAKE_SOURCE_DIR}/platform/esp32s3/hal_radio_secret_esp32s3.c)
target_include_directories(test_radio_sdk_policy PRIVATE
  ${CMAKE_CURRENT_LIST_DIR}/sdk ${CMAKE_SOURCE_DIR}/hal/radio/include)
target_link_libraries(test_radio_sdk_policy PRIVATE unity checksum generated)
add_test(NAME radio_sdk_policy COMMAND test_radio_sdk_policy)
