target_link_libraries(test_can_example PRIVATE program_manager device_registry)
sbb_test_program(can_example test/programs/demo_temp_a.sbs ${CMAKE_SOURCE_DIR}/test/programs/tmp102_driver.sbs)
sbb_test_program(can_example test/programs/demo_led_b.sbs)
if(NOT SBB_SIM_THREADS)
  add_executable(can_example_board ${CMAKE_CURRENT_LIST_DIR}/board.c)
  target_link_libraries(can_example_board PRIVATE entry platform_sim)
  add_dependencies(can_example_board program_can_example_demo_temp_a program_can_example_demo_led_b)
endif()
if(NOT SBB_SIM_THREADS)
  add_dependencies(can_example_board flow_python_proto)
  add_test(NAME can_example_network COMMAND ${Python3_EXECUTABLE}
    ${CMAKE_CURRENT_LIST_DIR}/test_network.py
    --binary $<TARGET_FILE:can_example_board>
    --program-a ${CMAKE_BINARY_DIR}/test/programs/demo_temp_a.sbp
    --program-b ${CMAKE_BINARY_DIR}/test/programs/demo_led_b.sbp
    --topology ${CMAKE_SOURCE_DIR}/test/programs/demo_topology.json
    --proto-dir ${CMAKE_BINARY_DIR}/flow-python
    --cli-dir ${CMAKE_SOURCE_DIR}/tools)
  set_tests_properties(can_example_network PROPERTIES TIMEOUT 180)
endif()

# Original DEV-04 acceptance: A's VM commands the actual B bytecode LED driver.
sbb_test_program(can_example test/programs/remote_led_a.sbs ${CMAKE_SOURCE_DIR}/test/programs/tmp102_driver.sbs)
sbb_test_program(can_example test/programs/remote_led_b.sbs)
if(NOT SBB_SIM_THREADS)
  add_dependencies(can_example_board program_can_example_remote_led_a program_can_example_remote_led_b)
  add_test(NAME remote_led_network COMMAND ${Python3_EXECUTABLE}
    ${CMAKE_CURRENT_LIST_DIR}/test_remote_led.py
    --binary $<TARGET_FILE:can_example_board>
    --program-a ${CMAKE_BINARY_DIR}/test/programs/remote_led_a.sbp
    --program-b ${CMAKE_BINARY_DIR}/test/programs/remote_led_b.sbp
    --topology ${CMAKE_SOURCE_DIR}/test/programs/demo_topology.json
    --proto-dir ${CMAKE_BINARY_DIR}/flow-python
    --cli-dir ${CMAKE_SOURCE_DIR}/tools)
  set_tests_properties(remote_led_network PROPERTIES TIMEOUT 180)
endif()
