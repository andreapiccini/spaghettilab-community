# Backlog: VM-01. Test packages for test_interpreter.
sbb_test_program(interpreter test/programs/three_protothreads.sbs)
sbb_test_program(interpreter test/programs/too_many_protothreads.sbs)

# Backlog: VM-02. Instruction tests call run_local on a hand-made context.
add_executable(test_ops_local ${CMAKE_CURRENT_LIST_DIR}/test_ops_local.c)
target_link_libraries(test_ops_local PRIVATE unity test_support interpreter generated)
target_include_directories(test_ops_local PRIVATE ${CMAKE_SOURCE_DIR}/app/interpreter)
add_test(NAME ops_local COMMAND test_ops_local)
sbb_test_program(interpreter test/programs/nops.sbs)
sbb_test_program(interpreter test/programs/turns.sbs)
sbb_test_program(interpreter test/programs/control.sbs)

# Backlog: VM-05. Service tests with the internal bus.
sbb_test_program(interpreter test/programs/services.sbs)
add_executable(test_services ${CMAKE_CURRENT_LIST_DIR}/test_services.c)
target_link_libraries(test_services PRIVATE unity test_support interpreter internal_bus
                      diagnostics generated)
target_include_directories(test_services PRIVATE ${CMAKE_BINARY_DIR}/test/programs)
add_dependencies(test_services program_interpreter_services)
add_test(NAME services COMMAND test_services)

sbb_test_program(interpreter test/programs/binding_traps.sbs)
add_dependencies(test_services program_interpreter_binding_traps)

sbb_test_program(interpreter test/programs/health_traps.sbs)
add_dependencies(test_services program_interpreter_health_traps)
sbb_test_program(interpreter test/programs/vm_acceptance.sbs)

# DEC-VM-BUS-RETRY: deterministic contention tests assert state, never MCU timing.
if(SBB_EXPERIMENT_VM_BUS_RETRY AND NOT SBB_SIM_THREADS)
  sbb_test_program(interpreter test/programs/bus_retry.sbs)
  add_executable(test_vm_bus_retry ${CMAKE_CURRENT_LIST_DIR}/test_vm_bus_retry.c)
  target_link_libraries(test_vm_bus_retry PRIVATE unity test_support interpreter
                        scheduler internal_bus diagnostics device_registry generated)
  target_include_directories(test_vm_bus_retry PRIVATE ${CMAKE_BINARY_DIR}/test/programs
                             ${CMAKE_SOURCE_DIR}/app/interpreter)
  add_dependencies(test_vm_bus_retry program_interpreter_bus_retry)
  add_test(NAME vm_bus_retry COMMAND test_vm_bus_retry)
endif()

# Memory placement source branch only; never MCU timing/performance evidence.
if(SBB_TEST_VM_CODE_FAST_TAIL)
  target_compile_definitions(interpreter PRIVATE SBB_EXPERIMENT_VM_CODE_FAST_TAIL=1)
  target_compile_definitions(test_interpreter PRIVATE SBB_EXPERIMENT_VM_CODE_FAST_TAIL=1)
  sbb_test_program(interpreter test/programs/vm_fast_tail_full.sbs)
  sbb_test_program(interpreter test/programs/vm_fast_tail_partial.sbs)
endif()
