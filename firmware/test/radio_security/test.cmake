target_link_libraries(test_radio_security PRIVATE flow_channel)
target_include_directories(test_radio_security PRIVATE ${CMAKE_SOURCE_DIR}/middleware/flow_channel)
add_test(NAME radio_auth_client COMMAND ${Python3_EXECUTABLE}
  ${CMAKE_CURRENT_LIST_DIR}/test_client.py ${CMAKE_BINARY_DIR}/flow-python)
add_executable(radio_security_peer ${CMAKE_CURRENT_LIST_DIR}/peer.c)
target_link_libraries(radio_security_peer PRIVATE flow_channel)
target_include_directories(radio_security_peer PRIVATE ${CMAKE_SOURCE_DIR}/middleware/flow_channel)
add_dependencies(radio_security_peer flow_python_proto)
add_test(NAME radio_auth_cross_language COMMAND ${Python3_EXECUTABLE}
  ${CMAKE_CURRENT_LIST_DIR}/test_cross_language.py $<TARGET_FILE:radio_security_peer>
  ${CMAKE_BINARY_DIR}/flow-python)
set_tests_properties(radio_auth_cross_language PROPERTIES TIMEOUT 10)
