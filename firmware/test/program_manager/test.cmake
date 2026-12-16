# PRG-01..05: integration packages plus independent verifier tests.
sbb_test_program(program_manager test/programs/counter.sbs)
sbb_test_program(program_manager test/programs/trial_crash.sbs)
add_executable(test_program_verify ${CMAKE_CURRENT_LIST_DIR}/test_verify.c)
target_link_libraries(test_program_verify PRIVATE unity test_support program_manager)
sbb_test_program(program_verify test/programs/counter.sbs)
sbb_test_program(program_verify test/programs/verify_functions.sbs)
sbb_test_program(program_verify test/programs/control.sbs)
add_test(NAME program_verify COMMAND test_program_verify)

target_link_libraries(test_program_manager PRIVATE entry)

sbb_test_program(program_verify test/programs/verify_global_conflict.sbs)
sbb_test_program(program_verify test/programs/verify_recursive.sbs)
if(SBB_SIM_THREADS)
  add_executable(test_program_threads ${CMAKE_CURRENT_LIST_DIR}/test_threads.c)
  target_link_libraries(test_program_threads PRIVATE entry platform_sim)
  target_include_directories(test_program_threads PRIVATE ${CMAKE_BINARY_DIR}/test/programs)
  add_dependencies(test_program_threads program_program_manager_counter)
  add_test(NAME program_threads COMMAND test_program_threads)
  set_tests_properties(program_threads PROPERTIES TIMEOUT 15)
endif()

sbb_test_program(program_manager test/programs/loader_large.sbs)

sbb_test_program(program_manager test/programs/device_bindings.sbs)

sbb_test_program(program_manager test/programs/device_commands.sbs)

sbb_test_program(program_manager test/programs/device_health.sbs)

sbb_test_program(program_manager test/programs/swap_pair.sbs)

sbb_test_program(program_manager test/programs/device_led_on.sbs)
