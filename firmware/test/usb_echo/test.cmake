target_sources(test_usb_echo PRIVATE ${CMAKE_SOURCE_DIR}/platform/esp32s3/usb_echo.c)
target_include_directories(test_usb_echo PRIVATE ${CMAKE_SOURCE_DIR}/platform/esp32s3)
add_test(NAME usb_echo_client COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_LIST_DIR}/test_client.py)

# Exercise app_main itself: state-machine tests alone missed cold-boot ordering.
add_executable(test_usb_echo_entry
  ${CMAKE_CURRENT_LIST_DIR}/test_entry.c
  ${CMAKE_SOURCE_DIR}/platform/esp32s3/main_esp32s3.c)
target_compile_definitions(test_usb_echo_entry PRIVATE SBB_USB_ECHO=1)
target_include_directories(test_usb_echo_entry PRIVATE
  ${CMAKE_CURRENT_LIST_DIR}/entry_fake ${CMAKE_SOURCE_DIR}/platform/esp32s3
  ${CMAKE_SOURCE_DIR}/app/entry/include
  ${CMAKE_SOURCE_DIR}/middleware/device_registry/include
  ${CMAKE_SOURCE_DIR}/hal/platform_services/include
  ${CMAKE_SOURCE_DIR}/hal/system/include ${CMAKE_SOURCE_DIR}/hal/comm/include
  ${CMAKE_SOURCE_DIR}/hal/pin/include ${CMAKE_SOURCE_DIR}/hal/analog/include)
target_link_libraries(test_usb_echo_entry PRIVATE unity common generated)
add_test(NAME usb_echo_entry COMMAND test_usb_echo_entry)
