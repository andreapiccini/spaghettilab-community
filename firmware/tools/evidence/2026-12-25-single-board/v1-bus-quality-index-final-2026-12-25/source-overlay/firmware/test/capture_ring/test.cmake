target_include_directories(test_capture_ring PRIVATE ${CMAKE_SOURCE_DIR}/middleware/meter)
target_link_libraries(test_capture_ring PRIVATE meter)

# Test the optimized portable unit even when the ordinary SIM profile keeps
# experiment flags off. Do not change global firmware flags for this oracle.
add_executable(test_capture_ring_block
  ${CMAKE_CURRENT_LIST_DIR}/test_block.c
  ${CMAKE_CURRENT_LIST_DIR}/reference_scalar.c
  ${CMAKE_SOURCE_DIR}/middleware/meter/capture_ring.c)
target_compile_definitions(test_capture_ring_block PRIVATE SBB_EXPERIMENT_CAPTURE_RING_BLOCK=1)
target_include_directories(test_capture_ring_block PRIVATE ${CMAKE_SOURCE_DIR}/middleware/meter)
target_link_libraries(test_capture_ring_block PRIVATE unity common generated)
add_test(NAME capture_ring_block COMMAND test_capture_ring_block)
set_tests_properties(capture_ring_block PROPERTIES TIMEOUT 30)
