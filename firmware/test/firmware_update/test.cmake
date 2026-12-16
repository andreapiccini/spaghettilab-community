target_include_directories(test_firmware_update PRIVATE ${CMAKE_SOURCE_DIR}/middleware/firmware_update)
if(NOT SBB_SIM_THREADS)
  add_executable(test_firmware_usb ${CMAKE_CURRENT_LIST_DIR}/test_usb.c)
  target_link_libraries(test_firmware_usb PRIVATE unity test_support entry)
  sbb_test_program(firmware_usb test/programs/counter.sbs)
  add_test(NAME firmware_usb COMMAND test_firmware_usb)
  set_tests_properties(firmware_usb PROPERTIES TIMEOUT 30)
endif()
if(NOT SBB_SIM_THREADS)
  add_executable(test_firmware_boot ${CMAKE_CURRENT_LIST_DIR}/test_boot.c)
  target_link_libraries(test_firmware_boot PRIVATE unity test_support entry)
  add_test(NAME firmware_boot COMMAND test_firmware_boot)
  set_tests_properties(firmware_boot PROPERTIES TIMEOUT 30)
endif()
if(SBB_SIM_THREADS)
  add_executable(test_firmware_boot_threads ${CMAKE_CURRENT_LIST_DIR}/test_boot_threads.c)
  target_link_libraries(test_firmware_boot_threads PRIVATE entry platform_sim)
  add_test(NAME firmware_boot_threads COMMAND test_firmware_boot_threads)
  set_tests_properties(firmware_boot_threads PROPERTIES TIMEOUT 10)
endif()
add_executable(test_firmware_manifest ${CMAKE_CURRENT_LIST_DIR}/test_manifest.c)
target_include_directories(test_firmware_manifest PRIVATE ${CMAKE_SOURCE_DIR}/middleware/firmware_update)
target_link_libraries(test_firmware_manifest PRIVATE unity test_support firmware_update)
add_test(NAME firmware_manifest COMMAND test_firmware_manifest)
add_executable(test_firmware_plan ${CMAKE_CURRENT_LIST_DIR}/test_plan.c)
target_include_directories(test_firmware_plan PRIVATE ${CMAKE_SOURCE_DIR}/middleware/firmware_update)
target_link_libraries(test_firmware_plan PRIVATE unity firmware_update)
add_test(NAME firmware_plan COMMAND test_firmware_plan)
# Isolated FW-03 CAN boundary: RPC delivery is explicit; image/writer/HAL are real.
add_executable(test_firmware_master
  ${CMAKE_CURRENT_LIST_DIR}/test_master.c
  ${CMAKE_SOURCE_DIR}/middleware/firmware_update/firmware_master.c
  ${CMAKE_SOURCE_DIR}/middleware/firmware_update/firmware_manifest.c
  ${CMAKE_SOURCE_DIR}/middleware/firmware_update/firmware_plan.c
  ${CMAKE_SOURCE_DIR}/middleware/firmware_update/firmware_writer.c)
target_include_directories(test_firmware_master PRIVATE
  ${CMAKE_SOURCE_DIR}/middleware/firmware_update ${CMAKE_SOURCE_DIR}/middleware/firmware_update/include
  ${CMAKE_SOURCE_DIR}/middleware/can_bridge/include ${CMAKE_SOURCE_DIR}/middleware/health_supervisor/include)
target_link_libraries(test_firmware_master PRIVATE unity common generated platform_sim checksum)
add_test(NAME firmware_master COMMAND test_firmware_master)
add_executable(test_firmware_proof ${CMAKE_CURRENT_LIST_DIR}/test_proof.c)
target_include_directories(test_firmware_proof PRIVATE ${CMAKE_SOURCE_DIR}/middleware/firmware_update)
target_link_libraries(test_firmware_proof PRIVATE unity firmware_update)
add_test(NAME firmware_proof COMMAND test_firmware_proof)
add_executable(test_firmware_target
  ${CMAKE_CURRENT_LIST_DIR}/test_target.c
  ${CMAKE_SOURCE_DIR}/middleware/firmware_update/firmware_target.c
  ${CMAKE_SOURCE_DIR}/middleware/firmware_update/firmware_proof.c
  ${CMAKE_SOURCE_DIR}/middleware/firmware_update/firmware_manifest.c
  ${CMAKE_SOURCE_DIR}/middleware/firmware_update/firmware_writer.c)
target_include_directories(test_firmware_target PRIVATE
  ${CMAKE_SOURCE_DIR}/middleware/firmware_update ${CMAKE_SOURCE_DIR}/middleware/can_bridge/include)
target_link_libraries(test_firmware_target PRIVATE unity common generated platform_sim checksum)
add_test(NAME firmware_target COMMAND test_firmware_target)
if(NOT SBB_SIM_THREADS)
  add_executable(firmware_network_board ${CMAKE_SOURCE_DIR}/test/can_example/board.c)
  target_compile_definitions(firmware_network_board PRIVATE SBB_FIRMWARE_TEST=1)
  target_link_libraries(firmware_network_board PRIVATE entry platform_sim)
  add_dependencies(firmware_network_board flow_python_proto)
  configure_file(${CMAKE_SOURCE_DIR}/test/can_example/test_network.py
    ${CMAKE_BINARY_DIR}/firmware-peer/test_network_peer.py COPYONLY)
  add_test(NAME firmware_network COMMAND ${Python3_EXECUTABLE}
    ${CMAKE_CURRENT_LIST_DIR}/test_network.py
    --binary $<TARGET_FILE:firmware_network_board>
    --proto-dir ${CMAKE_BINARY_DIR}/flow-python
    --cli-dir ${CMAKE_SOURCE_DIR}/tools
    --peer-dir ${CMAKE_BINARY_DIR}/firmware-peer)
  set_tests_properties(firmware_network PROPERTIES TIMEOUT 180)
endif()

if(NOT SBB_SIM_THREADS)
  foreach(fault cut corrupt hang disconnect)
    add_test(NAME firmware_network_${fault} COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_LIST_DIR}/test_network.py
      --binary $<TARGET_FILE:firmware_network_board>
      --proto-dir ${CMAKE_BINARY_DIR}/flow-python
      --cli-dir ${CMAKE_SOURCE_DIR}/tools
      --peer-dir ${CMAKE_BINARY_DIR}/firmware-peer --fault ${fault})
    set_tests_properties(firmware_network_${fault} PROPERTIES TIMEOUT 180)
  endforeach()
endif()
# Explicit built-artifact audit; no default CTest depends on an SDK image that
# may not exist in the host CI checkout. Whole-tree builds still compile it.
if(NOT SBB_SIM_THREADS)
  add_executable(firmware_image_artifact ${CMAKE_CURRENT_LIST_DIR}/image_artifact.c)
  target_link_libraries(firmware_image_artifact PRIVATE unity test_support entry)
endif()
