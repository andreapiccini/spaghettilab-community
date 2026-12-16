# The fixture includes the actual target source, with modeled SDK effects.
target_include_directories(test_led_hal BEFORE PRIVATE ${CMAKE_CURRENT_LIST_DIR}/fake)
target_link_libraries(test_led_hal PRIVATE backbone)
