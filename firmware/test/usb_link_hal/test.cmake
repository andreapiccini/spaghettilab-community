# Actual ESP USB backend under a deterministic SDK/task model.
target_include_directories(test_usb_link_hal BEFORE PRIVATE ${CMAKE_CURRENT_LIST_DIR}/fake)
target_include_directories(test_usb_link_hal PRIVATE ${CMAKE_SOURCE_DIR}/platform/esp32s3)
target_link_libraries(test_usb_link_hal PRIVATE backbone)
