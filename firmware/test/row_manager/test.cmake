# ROW-02 integration exercises actual interpreter service/scheduler wakeup.
target_link_libraries(test_row_manager PRIVATE interpreter scheduler program_manager)
sbb_test_program(row_manager test/programs/row_services.sbs)
if(SBB_SIM_THREADS)
  add_executable(test_row_threads ${CMAKE_CURRENT_LIST_DIR}/test_threads.c)
  target_link_libraries(test_row_threads PRIVATE entry platform_sim row_manager internal_bus)
  target_include_directories(test_row_threads PRIVATE ${CMAKE_BINARY_DIR}/test/programs)
  add_dependencies(test_row_threads program_row_manager_row_services)
  add_test(NAME row_threads COMMAND test_row_threads)
endif()

sbb_test_program(row_manager test/programs/pin_services.sbs)

sbb_test_program(row_manager test/programs/pulse_services.sbs)

if(SBB_SIM_THREADS)
  sbb_test_program(row_manager test/programs/pulse_threads.sbs)
  add_executable(test_pulse_threads ${CMAKE_CURRENT_LIST_DIR}/test_pulse_threads.c)
  target_link_libraries(test_pulse_threads PRIVATE entry platform_sim internal_bus)
  target_include_directories(test_pulse_threads PRIVATE ${CMAKE_BINARY_DIR}/test/programs)
  add_dependencies(test_pulse_threads program_row_manager_pulse_threads)
  add_test(NAME pulse_threads COMMAND test_pulse_threads)
endif()

sbb_test_program(row_manager test/programs/measure_services.sbs)

sbb_test_program(row_manager test/programs/continuous_services.sbs)

sbb_test_program(row_manager test/programs/reference_services.sbs)

sbb_test_program(row_manager test/programs/square_services.sbs)

if(SBB_SIM_THREADS)
  add_executable(test_i2c_shutdown_threads ${CMAKE_CURRENT_LIST_DIR}/test_i2c_shutdown_threads.c)
  target_link_libraries(test_i2c_shutdown_threads PRIVATE entry platform_sim row_manager internal_bus)
  target_include_directories(test_i2c_shutdown_threads PRIVATE ${CMAKE_BINARY_DIR}/test/programs)
  add_dependencies(test_i2c_shutdown_threads program_row_manager_row_services)
  add_test(NAME i2c_shutdown_threads COMMAND test_i2c_shutdown_threads)
  set_tests_properties(i2c_shutdown_threads PROPERTIES TIMEOUT 15)
endif()
