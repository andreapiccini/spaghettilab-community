# Execute the actual production platform source against a restricted SDK API.
# Full SDK compilation is a separate gate; no fake implementation ships.
target_link_libraries(test_radio_ble PRIVATE flow_channel radio)
target_include_directories(test_radio_ble PRIVATE ${CMAKE_CURRENT_LIST_DIR}/sdk)
target_compile_options(test_radio_ble PRIVATE -Werror)
add_test(NAME radio_ble_client_profile COMMAND ${Python3_EXECUTABLE}
  ${CMAKE_CURRENT_LIST_DIR}/test_profile.py ${CMAKE_BINARY_DIR}/flow-python)
add_test(NAME radio_ble_transport COMMAND ${Python3_EXECUTABLE}
  ${CMAKE_CURRENT_LIST_DIR}/test_transport.py)
set_tests_properties(radio_ble_transport PROPERTIES TIMEOUT 20)
