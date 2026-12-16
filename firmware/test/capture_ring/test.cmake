target_include_directories(test_capture_ring PRIVATE ${CMAKE_SOURCE_DIR}/middleware/meter)
target_link_libraries(test_capture_ring PRIVATE meter)
