target_link_libraries(test_radio_pairing PRIVATE flow_channel radio storage system)
target_include_directories(test_radio_pairing PRIVATE ${CMAKE_SOURCE_DIR}/middleware/flow_channel)
add_test(NAME radio_pairing_client COMMAND ${Python3_EXECUTABLE}
  ${CMAKE_CURRENT_LIST_DIR}/test_client.py ${CMAKE_BINARY_DIR}/flow-python)
add_executable(radio_pairing_peer ${CMAKE_CURRENT_LIST_DIR}/peer.c)
target_link_libraries(radio_pairing_peer PRIVATE flow_channel platform_sim)
target_include_directories(radio_pairing_peer PRIVATE ${CMAKE_SOURCE_DIR}/middleware/flow_channel)
add_dependencies(radio_pairing_peer flow_python_proto)
add_test(NAME radio_pairing_cross_language COMMAND ${Python3_EXECUTABLE}
  ${CMAKE_CURRENT_LIST_DIR}/test_cross_language.py $<TARGET_FILE:radio_pairing_peer>
  ${CMAKE_BINARY_DIR}/flow-python)
set_tests_properties(radio_pairing_cross_language PROPERTIES TIMEOUT 10)
