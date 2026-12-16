target_link_libraries(test_log_services PRIVATE interpreter diagnostics internal_bus generated)
target_include_directories(test_log_services PRIVATE ${CMAKE_SOURCE_DIR}/app/interpreter)
sbb_test_program(log_services test/programs/log_traps.sbs)
