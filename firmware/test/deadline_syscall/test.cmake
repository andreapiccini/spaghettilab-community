target_link_libraries(test_deadline_syscall PRIVATE interpreter internal_bus diagnostics platform_sim)
sbb_test_program(deadline_syscall test/deadline_syscall/syscalls.sbs)

if(SBB_SIM_THREADS)
  add_executable(test_syscall_publication_threads ${CMAKE_CURRENT_LIST_DIR}/test_threads.c)
  target_link_libraries(test_syscall_publication_threads PRIVATE unity platform_sim)
  add_test(NAME syscall_publication_threads COMMAND test_syscall_publication_threads)
  set_tests_properties(syscall_publication_threads PROPERTIES TIMEOUT 10)
endif()
