# DBG-01 explicit direct-loop baseline; production sources remain unchanged.
target_link_libraries(test_debug_cost PRIVATE interpreter)
target_include_directories(test_debug_cost PRIVATE ${CMAKE_SOURCE_DIR}/app/interpreter)
sbb_test_program(debug_cost test/programs/debug_stress.sbs)
