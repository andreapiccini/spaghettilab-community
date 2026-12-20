target_link_libraries(test_vm_timing PRIVATE entry diagnostics scheduler interpreter internal_bus)
target_include_directories(test_vm_timing PRIVATE ${CMAKE_SOURCE_DIR}/app/entry)
sbb_test_program(vm_timing test/programs/services.sbs)
