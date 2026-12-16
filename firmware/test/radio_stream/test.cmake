target_link_libraries(test_radio_stream PRIVATE flow_channel radio)
target_include_directories(test_radio_stream PRIVATE ${CMAKE_SOURCE_DIR}/middleware/flow_channel)

# Cooperative SIM fixture owns the real TCP pump and all five firmware rounds.
# Native wall-clock context timing is checked separately, not simulated here.
if(NOT SBB_SIM_THREADS)
  add_executable(radio_tcp_peer ${CMAKE_CURRENT_LIST_DIR}/tcp_peer.c)
  target_link_libraries(radio_tcp_peer PRIVATE entry platform_sim)
  add_dependencies(radio_tcp_peer flow_python_proto program_program_manager_loader_large)
  add_test(NAME radio_tcp_client COMMAND ${Python3_EXECUTABLE}
    ${CMAKE_CURRENT_LIST_DIR}/test_tcp.py $<TARGET_FILE:radio_tcp_peer>
    ${CMAKE_BINARY_DIR}/flow-python ${CMAKE_BINARY_DIR}/test/programs/loader_large.sbp)
  set_tests_properties(radio_tcp_client PROPERTIES TIMEOUT 45)
endif()
if(NOT SBB_SIM_THREADS)
  add_executable(radio_ble_peer ${CMAKE_CURRENT_LIST_DIR}/ble_peer.c)
  target_link_libraries(radio_ble_peer PRIVATE entry platform_sim)
  add_dependencies(radio_ble_peer flow_python_proto program_program_manager_loader_large)
  add_test(NAME radio_ble_client COMMAND ${Python3_EXECUTABLE}
    ${CMAKE_CURRENT_LIST_DIR}/test_ble.py $<TARGET_FILE:radio_ble_peer>
    ${CMAKE_BINARY_DIR}/flow-python ${CMAKE_BINARY_DIR}/test/programs/loader_large.sbp)
  set_tests_properties(radio_ble_client PROPERTIES TIMEOUT 45)
endif()
if(NOT SBB_SIM_THREADS)
  add_executable(radio_network_board ${CMAKE_SOURCE_DIR}/test/can_example/board.c)
  target_compile_definitions(radio_network_board PRIVATE SBB_FIRMWARE_TEST=1 SBB_RADIO_TEST=1)
  target_link_libraries(radio_network_board PRIVATE entry platform_sim)
  add_dependencies(radio_network_board flow_python_proto program_can_example_demo_temp_a program_can_example_demo_led_b)
  foreach(scenario normal cut corrupt hang disconnect)
    set(_radio_fault)
    if(NOT scenario STREQUAL normal)
      set(_radio_fault --fault ${scenario})
    endif()
    add_test(NAME radio_can_firmware_${scenario} COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_SOURCE_DIR}/test/firmware_update/test_network.py
      --binary $<TARGET_FILE:radio_network_board>
      --proto-dir ${CMAKE_BINARY_DIR}/flow-python
      --cli-dir ${CMAKE_SOURCE_DIR}/tools
      --peer-dir ${CMAKE_BINARY_DIR}/firmware-peer
      --radio-dir ${CMAKE_CURRENT_LIST_DIR} ${_radio_fault})
    set_tests_properties(radio_can_firmware_${scenario} PROPERTIES TIMEOUT 180)
  endforeach()
endif()
if(NOT SBB_SIM_THREADS)
  add_test(NAME radio_can_application COMMAND ${Python3_EXECUTABLE}
    ${CMAKE_CURRENT_LIST_DIR}/test_can_application.py
    --binary $<TARGET_FILE:radio_network_board>
    --proto-dir ${CMAKE_BINARY_DIR}/flow-python
    --cli-dir ${CMAKE_SOURCE_DIR}/tools
    --peer-dir ${CMAKE_BINARY_DIR}/firmware-peer
    --program-a ${CMAKE_BINARY_DIR}/test/programs/demo_temp_a.sbp
    --program-b ${CMAKE_BINARY_DIR}/test/programs/demo_led_b.sbp
    --topology ${CMAKE_SOURCE_DIR}/test/programs/demo_topology.json)
  set_tests_properties(radio_can_application PROPERTIES TIMEOUT 180)
endif()

if(NOT SBB_SIM_THREADS)
  foreach(scenario normal cut corrupt hang disconnect)
    set(_ble_fault)
    if(NOT scenario STREQUAL normal)
      set(_ble_fault --fault ${scenario})
    endif()
    add_test(NAME ble_can_firmware_${scenario} COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_SOURCE_DIR}/test/firmware_update/test_network.py
      --binary $<TARGET_FILE:radio_network_board>
      --proto-dir ${CMAKE_BINARY_DIR}/flow-python
      --cli-dir ${CMAKE_SOURCE_DIR}/tools
      --peer-dir ${CMAKE_BINARY_DIR}/firmware-peer
      --radio-dir ${CMAKE_CURRENT_LIST_DIR} --radio-transport ble ${_ble_fault})
    set_tests_properties(ble_can_firmware_${scenario} PROPERTIES TIMEOUT 180)
  endforeach()
  add_test(NAME ble_can_application COMMAND ${Python3_EXECUTABLE}
    ${CMAKE_CURRENT_LIST_DIR}/test_can_application.py --ble
    --binary $<TARGET_FILE:radio_network_board>
    --proto-dir ${CMAKE_BINARY_DIR}/flow-python
    --cli-dir ${CMAKE_SOURCE_DIR}/tools
    --peer-dir ${CMAKE_BINARY_DIR}/firmware-peer
    --program-a ${CMAKE_BINARY_DIR}/test/programs/demo_temp_a.sbp
    --program-b ${CMAKE_BINARY_DIR}/test/programs/demo_led_b.sbp
    --topology ${CMAKE_SOURCE_DIR}/test/programs/demo_topology.json)
  set_tests_properties(ble_can_application PROPERTIES TIMEOUT 180)
endif()
