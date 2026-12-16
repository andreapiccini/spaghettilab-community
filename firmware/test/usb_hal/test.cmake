# Compile the actual ESP USB source, modeling only installed SDK effects.
target_sources(test_usb_hal PRIVATE ${CMAKE_SOURCE_DIR}/platform/esp32s3/hal_comm_esp32s3.c)
target_include_directories(test_usb_hal BEFORE PRIVATE ${CMAKE_CURRENT_LIST_DIR}/fake)
