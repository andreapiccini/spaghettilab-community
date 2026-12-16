target_sources(test_usb_echo PRIVATE ${CMAKE_SOURCE_DIR}/platform/esp32s3/usb_echo.c)
target_include_directories(test_usb_echo PRIVATE ${CMAKE_SOURCE_DIR}/platform/esp32s3)
add_test(NAME usb_echo_client COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_LIST_DIR}/test_client.py)
