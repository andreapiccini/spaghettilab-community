target_link_libraries(test_system PRIVATE entry)
target_sources(test_system PRIVATE ${CMAKE_CURRENT_LIST_DIR}/test_tmp102.c ${CMAKE_SOURCE_DIR}/test/programs/tmp102_topology.c)
sbb_test_program(system test/programs/tmp102_app.sbs ${CMAKE_SOURCE_DIR}/test/programs/tmp102_driver.sbs)
