target_link_libraries(test_can_clock_network PRIVATE can_bridge flow_channel message_codec)
if(NOT SBB_SIM_THREADS)
  add_test(NAME can_clock_network_processes COMMAND ${Python3_EXECUTABLE}
    ${CMAKE_CURRENT_LIST_DIR}/test_network.py
    --binary $<TARGET_FILE:firmware_network_board>
    --proto-dir ${CMAKE_BINARY_DIR}/flow-python
    --cli-dir ${CMAKE_SOURCE_DIR}/tools
    --peer-dir ${CMAKE_BINARY_DIR}/firmware-peer
    --firmware-dir ${CMAKE_SOURCE_DIR}/test/firmware_update)
  # Acceptance gate: a fresh gateway cannot replace the epoch retained by
  # surviving peers when it reconnects after an initially unseen partition.
  add_test(NAME can_clock_isolated_reboot COMMAND ${Python3_EXECUTABLE}
    ${CMAKE_CURRENT_LIST_DIR}/test_isolated_reboot.py
    --binary $<TARGET_FILE:firmware_network_board>
    --proto-dir ${CMAKE_BINARY_DIR}/flow-python
    --cli-dir ${CMAKE_SOURCE_DIR}/tools
    --peer-dir ${CMAKE_BINARY_DIR}/firmware-peer
    --firmware-dir ${CMAKE_SOURCE_DIR}/test/firmware_update)
  add_test(NAME can_clock_independent_domains COMMAND ${Python3_EXECUTABLE}
    ${CMAKE_CURRENT_LIST_DIR}/test_isolated_reboot.py --independent-owners
    --binary $<TARGET_FILE:firmware_network_board>
    --proto-dir ${CMAKE_BINARY_DIR}/flow-python
    --cli-dir ${CMAKE_SOURCE_DIR}/tools
    --peer-dir ${CMAKE_BINARY_DIR}/firmware-peer
    --firmware-dir ${CMAKE_SOURCE_DIR}/test/firmware_update)
  set_tests_properties(can_clock_independent_domains PROPERTIES TIMEOUT 180)
  set_tests_properties(can_clock_isolated_reboot PROPERTIES TIMEOUT 180)
  set_tests_properties(can_clock_network_processes PROPERTIES TIMEOUT 180)
endif()

target_include_directories(test_can_clock_network PRIVATE ${CMAKE_SOURCE_DIR}/middleware/can_bridge)

if(NOT SBB_SIM_THREADS)
  foreach(fault proof reverse partition)
    add_test(NAME can_clock_data_${fault} COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_LIST_DIR}/test_data_isolation.py --fault ${fault}
      --binary $<TARGET_FILE:firmware_network_board>
      --proto-dir ${CMAKE_BINARY_DIR}/flow-python
      --cli-dir ${CMAKE_SOURCE_DIR}/tools
      --peer-dir ${CMAKE_BINARY_DIR}/firmware-peer
      --program-a ${CMAKE_BINARY_DIR}/test/programs/demo_temp_a.sbp
      --program-b ${CMAKE_BINARY_DIR}/test/programs/demo_led_b.sbp
      --topology ${CMAKE_SOURCE_DIR}/test/programs/demo_topology.json)
    set_tests_properties(can_clock_data_${fault} PROPERTIES TIMEOUT 180)
  endforeach()
endif()

if(NOT SBB_SIM_THREADS)
  add_test(NAME can_clock_independent_data COMMAND ${Python3_EXECUTABLE}
    ${CMAKE_CURRENT_LIST_DIR}/test_independent_data.py
    --binary $<TARGET_FILE:firmware_network_board>
    --proto-dir ${CMAKE_BINARY_DIR}/flow-python
    --cli-dir ${CMAKE_SOURCE_DIR}/tools
    --peer-dir ${CMAKE_BINARY_DIR}/firmware-peer
    --program-a ${CMAKE_BINARY_DIR}/test/programs/demo_temp_a.sbp
    --program-b ${CMAKE_BINARY_DIR}/test/programs/demo_led_b.sbp
    --topology ${CMAKE_SOURCE_DIR}/test/programs/demo_topology.json)
  set_tests_properties(can_clock_independent_data PROPERTIES TIMEOUT 180)
endif()

if(NOT SBB_SIM_THREADS)
  sbb_test_program(can_clock_network test/programs/clock_mixed_a.sbs ${CMAKE_SOURCE_DIR}/test/programs/tmp102_driver.sbs)
  sbb_test_program(can_clock_network test/programs/clock_mixed_b.sbs)
  # The shared process target is declared later by firmware_update/test.cmake.
  cmake_language(DEFER CALL add_dependencies firmware_network_board
    program_can_clock_network_clock_mixed_a program_can_clock_network_clock_mixed_b)
  add_test(NAME can_clock_independent_mixed_data COMMAND ${Python3_EXECUTABLE}
    ${CMAKE_CURRENT_LIST_DIR}/test_independent_data.py --mixed
    --binary $<TARGET_FILE:firmware_network_board>
    --proto-dir ${CMAKE_BINARY_DIR}/flow-python
    --cli-dir ${CMAKE_SOURCE_DIR}/tools
    --peer-dir ${CMAKE_BINARY_DIR}/firmware-peer
    --program-a ${CMAKE_BINARY_DIR}/test/programs/clock_mixed_a.sbp
    --program-b ${CMAKE_BINARY_DIR}/test/programs/clock_mixed_b.sbp
    --topology ${CMAKE_SOURCE_DIR}/test/programs/demo_topology.json)
  set_tests_properties(can_clock_independent_mixed_data PROPERTIES TIMEOUT 180)
endif()

if(NOT SBB_SIM_THREADS)
  foreach(fault proof reverse partition source_reboot)
    add_test(NAME can_clock_mixed_${fault} COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_LIST_DIR}/test_data_isolation.py --mixed --fault ${fault}
      --binary $<TARGET_FILE:firmware_network_board>
      --proto-dir ${CMAKE_BINARY_DIR}/flow-python
      --cli-dir ${CMAKE_SOURCE_DIR}/tools
      --peer-dir ${CMAKE_BINARY_DIR}/firmware-peer
      --program-a ${CMAKE_BINARY_DIR}/test/programs/clock_mixed_a.sbp
      --program-b ${CMAKE_BINARY_DIR}/test/programs/clock_mixed_b.sbp
      --topology ${CMAKE_SOURCE_DIR}/test/programs/demo_topology.json)
    set_tests_properties(can_clock_mixed_${fault} PROPERTIES TIMEOUT 180)
  endforeach()
endif()
