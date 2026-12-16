if(SBB_SIM_THREADS)
  add_executable(test_can_threads ${CMAKE_CURRENT_LIST_DIR}/test_threads.c)
  target_link_libraries(test_can_threads PRIVATE entry can_bridge platform_sim)
  add_test(NAME can_threads COMMAND test_can_threads)
  set_tests_properties(can_threads PROPERTIES TIMEOUT 20)
endif()

if(NOT SBB_SIM_THREADS)
  add_test(NAME can_collision_processes COMMAND ${Python3_EXECUTABLE}
    ${CMAKE_CURRENT_LIST_DIR}/test_collision_processes.py
    --binary $<TARGET_FILE:firmware_network_board>
    --peer-dir ${CMAKE_BINARY_DIR}/firmware-peer
    --proto-dir ${CMAKE_BINARY_DIR}/flow-python
    --cli-dir ${CMAKE_SOURCE_DIR}/tools)
  set_tests_properties(can_collision_processes PROPERTIES TIMEOUT 180)
endif()
