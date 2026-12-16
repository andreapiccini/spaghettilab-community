# PC platform: simulated HAL (platform_sim) and the backbone_sim executable.
# Backlog: FND-04 (executable), HAL-02 (simulated HAL).
file(GLOB _sim_srcs CONFIGURE_DEPENDS "${CMAKE_CURRENT_LIST_DIR}/*.c")
list(REMOVE_ITEM _sim_srcs "${CMAKE_CURRENT_LIST_DIR}/main_sim.c"
     "${CMAKE_CURRENT_LIST_DIR}/twin_main.c")
add_library(platform_sim STATIC ${_sim_srcs}
  ${CMAKE_CURRENT_LIST_DIR}/../radio_core/radio_core.c
  ${CMAKE_CURRENT_LIST_DIR}/../radio_core/radio_socket.c
  ${CMAKE_CURRENT_LIST_DIR}/../radio_core/radio_entropy.c
  ${CMAKE_CURRENT_LIST_DIR}/../radio_core/radio_ble_profile.c)
target_include_directories(platform_sim PUBLIC ${CMAKE_CURRENT_LIST_DIR}
  ${CMAKE_CURRENT_LIST_DIR}/../radio_core)
set(_hal_families analog bus comm led_strip pin platform_services pulse
    pwm_capture radio rows storage system)
target_link_libraries(platform_sim PUBLIC ${_hal_families} ${SBB_BOARD}
                      generated checksum)
# Linux libc keeps cosf/lroundf in libm (Darwin resolves them through libSystem).
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  target_link_libraries(platform_sim PUBLIC m)
endif()
# Every HAL family is implemented by platform_sim: without this the linker
# does not find the HAL functions called by middleware modules.
foreach(_family ${_hal_families})
  target_link_libraries(${_family} INTERFACE platform_sim)
endforeach()

add_executable(backbone_sim main_sim.c)
target_link_libraries(backbone_sim PRIVATE entry platform_sim)

# VM-07: selectable deterministic or POSIX-thread platform.
option(SBB_SIM_THREADS "Run firmware contexts on POSIX threads" OFF)
if(SBB_SIM_THREADS)
  find_package(Threads REQUIRED)
  target_compile_definitions(platform_sim PUBLIC SBB_SIM_THREADS=1)
  target_link_libraries(platform_sim PUBLIC Threads::Threads)
endif()
add_executable(backbone_twin twin_main.c)
target_link_libraries(backbone_twin PRIVATE entry platform_sim)

# FND-04/CTX-01: exercise the actual executable entry, not only initialized fixtures.
if(SBB_SIM_THREADS)
  add_test(NAME sim_entry_threads COMMAND backbone_sim)
  set_tests_properties(sim_entry_threads PROPERTIES TIMEOUT 15)
else()
  add_test(NAME sim_entry COMMAND backbone_sim)
  set_tests_properties(sim_entry PROPERTIES TIMEOUT 15)
endif()
