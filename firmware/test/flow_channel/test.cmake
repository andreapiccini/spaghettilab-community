# COM-03: real producers and comm consumer use the threaded HAL.
if(SBB_SIM_THREADS)
  add_executable(test_flow_threads ${CMAKE_CURRENT_LIST_DIR}/test_threads.c)
  target_link_libraries(test_flow_threads PRIVATE flow_channel platform_sim)
  add_test(NAME flow_threads COMMAND test_flow_threads)
  set_tests_properties(flow_threads PROPERTIES TIMEOUT 15)
endif()
