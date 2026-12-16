target_include_directories(test_storage_finalize BEFORE PRIVATE ${CMAKE_CURRENT_LIST_DIR}/fake ${CMAKE_SOURCE_DIR}/hal/storage/include)
target_link_libraries(test_storage_finalize PRIVATE common generated)
