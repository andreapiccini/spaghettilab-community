# ESP32-S3 platform component: app_main, the HAL implementation and the
# bench firmware. Backlog: FND-04, FND-07, HAL-03, HAL-08, HAL-10, HAL-04, HAL-05, HAL-06, HAL-07, HAL-09. The ESP-IDF SDK may only
# be used inside platform/ (D79).
# The uniform sampler uses the audited 5.5 CAM/GDMA HAL. Keep CI aligned.
if(DEFINED IDF_VERSION_MAJOR)
  if(NOT IDF_VERSION_MAJOR EQUAL 5 OR NOT IDF_VERSION_MINOR EQUAL 5)
    message(FATAL_ERROR "Backbone requires ESP-IDF 5.5.x (verified with 5.5.4)")
  endif()
endif()
file(GLOB _hal_srcs "${CMAKE_CURRENT_LIST_DIR}/hal_*_esp32s3.c")
file(GLOB _bench_srcs "${CMAKE_CURRENT_LIST_DIR}/bench/*.c")
set(_deadline_requires)
if(SBB_EXPERIMENT_DEADLINE_TIMER)
  list(APPEND _deadline_requires esp_driver_gptimer esp_system)
endif()
set(_usb_echo_src)
set(_timing_ldfragments)
if(SBB_EXPERIMENT_ROW_EMPTY_PREFIX)
  list(APPEND _timing_ldfragments row_empty_prefix.lf)
endif()
if(SBB_EXPERIMENT_SAMPLER_HOT_IRAM)
  list(APPEND _timing_ldfragments sampler_hot_code.lf)
endif()
if(SBB_EXPERIMENT_LED_OTA_CACHE_SAFE)
  list(APPEND _timing_ldfragments rmt_tx_cache_safe.lf)
endif()
if(SBB_EXPERIMENT_R2_HOT_CODE_IRAM)
  list(APPEND _timing_ldfragments r2_hot_code.lf)
endif()
if(SBB_DIAG_TIMER_PERF)
  list(APPEND _timing_ldfragments timer_perf.lf)
elseif(SBB_EXPERIMENT_R2_WAKE_CLUSTER_EXTENDED_IRAM)
  list(APPEND _timing_ldfragments r2_wake_cluster_extended.lf)
elseif(SBB_EXPERIMENT_R2_WAKE_CLUSTER_IRAM)
  list(APPEND _timing_ldfragments r2_wake_cluster.lf)
endif()
if(SBB_EXPERIMENT_RUNTIME_PREFIX_IRAM)
  if(SBB_DIAG_TIMER_PERF)
    list(APPEND _timing_ldfragments runtime_perf_receive.lf)
  else()
    list(APPEND _timing_ldfragments runtime_prefix.lf)
  endif()
endif()
if(SBB_EXPERIMENT_EARLY_WAKE_HANDOFF)
  list(APPEND _timing_ldfragments deadline_early_handoff.lf)
endif()
if(SBB_EXPERIMENT_RUNTIME_PREFIX_WAIT_IRAM)
  list(APPEND _timing_ldfragments runtime_prefix_wait.lf)
endif()
if(SBB_EXPERIMENT_PREFIX_HEARTBEAT_COLD_SPLIT)
  list(APPEND _timing_ldfragments runtime_prefix_heartbeat.lf)
endif()

if(SBB_DIAG_CORE1_TICK_PHASE)
  list(APPEND _timing_ldfragments timer_tick_phase.lf)
endif()

if(SBB_EXPERIMENT_PM_RUNTIME_IRAM)
  list(APPEND _timing_ldfragments program_manager_runtime.lf)
endif()
if(SBB_EXPERIMENT_PM_STATUS_HELPERS_IRAM)
  list(APPEND _timing_ldfragments program_status_helpers.lf)
endif()
if(SBB_EXPERIMENT_TIMER_NOTIFY_ONLY_WAITING)
  list(APPEND _timing_ldfragments timer_notify_waiting.lf)
endif()
if(SBB_EXPERIMENT_FLASH_LOCAL_IRAM)
  list(APPEND _timing_ldfragments vm_local_iram.lf)
endif()
if(SBB_DIAG_TIMER_RESIDUAL_MINI)
  list(APPEND _timing_ldfragments timer_mini_trace.lf)
endif()
if(SBB_EXPERIMENT_BUS_SUBSCRIBER_SLICE_IRAM)
  list(APPEND _timing_ldfragments bus_subscriber_slice.lf)
endif()
if(SBB_EXPERIMENT_BUS_PUBLISH_HELPERS_IRAM)
  list(APPEND _timing_ldfragments bus_publish_helpers.lf)
endif()
if(SBB_USB_ECHO)
  list(APPEND _usb_echo_src usb_echo.c)
endif()
set(_sampler_profile_src)
if(SBB_DIAG_PSRAM_INTEGRITY)
  list(APPEND _sampler_profile_src psram_integrity_esp32s3.c)
endif()
if(SBB_DIAG_SAMPLER_STAGES)
  list(APPEND _sampler_profile_src sampler_profile_esp32s3.c)
endif()
if(SBB_EXPERIMENT_VM_TABLES_DRAM)
  list(APPEND _timing_ldfragments vm_tables_dram.lf)
endif()
if(SBB_DIAG_FLASH_CACHE_PROBE)
  list(APPEND _sampler_profile_src flash_cache_probe.c)
  list(APPEND _timing_ldfragments flash_cache_probe.lf)
endif()
if(SBB_EXPERIMENT_ROUND_ACCOUNTING_IRAM)
  list(APPEND _timing_ldfragments round_accounting.lf)
endif()
if(SBB_DIAG_NATIVE_TIMER_PHASE)
  list(APPEND _timing_ldfragments native_fixture_tick.lf)
endif()
if(SBB_EXPERIMENT_DEBUG_FRAGMENT_COLD_SPLIT)
  list(APPEND _timing_ldfragments fast_fragment_body.lf)
endif()
idf_component_register(SRCS ${_sampler_profile_src} ${_usb_echo_src} main_esp32s3.c pulse_symbols.c sampler_digital.c radio_ble.c ${_hal_srcs}
                            ../radio_core/radio_core.c ../radio_core/radio_socket.c ../radio_core/radio_entropy.c ../radio_core/radio_ble_profile.c
                            ${_bench_srcs}
                       INCLUDE_DIRS bench . ../radio_core
                       LDFRAGMENTS ${_timing_ldfragments}
                       PRIV_REQUIRES esp_mm
                       REQUIRES entry common generated platform_services
                                system comm esp_timer efuse checksum ${_deadline_requires}
                                esp_driver_usb_serial_jtag esp_driver_twai storage nvs_flash
                                esp_partition app_update pin analog backbone
                                esp_driver_gpio esp_adc bus esp_driver_i2c
                                esp_driver_spi esp_driver_uart pulse
                                esp_driver_rmt pwm_capture
                                esp_driver_ledc esp_driver_mcpwm esp_driver_sdm driver
                                led_strip rows radio esp_wifi esp_netif esp_event lwip bt)
# The platform is not named IDF's special "main" component. Root app_main
# explicitly so late SDK startup references cannot miss its archive. The HAL
# interface/platform/app dependency cycle needs a third scan with Wi-Fi linked.
# ESP-IDF build-system guidance: circular dependencies / undefined symbols.
if(NOT CMAKE_BUILD_EARLY_EXPANSION)
  if(SBB_EXPERIMENT_LED_OTA_CACHE_SAFE AND NOT CONFIG_RMT_TX_ISR_CACHE_SAFE)
    message(FATAL_ERROR "LED OTA cache-safe profile requires CONFIG_RMT_TX_ISR_CACHE_SAFE")
  endif()
  if(CONFIG_RMT_TX_ISR_CACHE_SAFE AND NOT SBB_EXPERIMENT_LED_OTA_CACHE_SAFE)
    message(FATAL_ERROR "Cache-safe RMT TX requires the audited Pulse/LED profile")
  endif()
  include(${CMAKE_CURRENT_LIST_DIR}/check_cpu_clock.cmake)
  target_link_libraries(${COMPONENT_LIB} INTERFACE "-u app_main")
  set_property(TARGET ${COMPONENT_LIB} PROPERTY LINK_INTERFACE_MULTIPLICITY 3)
endif()
if(SBB_BENCH AND NOT CMAKE_BUILD_EARLY_EXPANSION)
  target_compile_definitions(${COMPONENT_LIB} PRIVATE SBB_BENCH=1)
endif()
if(SBB_DIAG_PSRAM_INTEGRITY AND NOT CMAKE_BUILD_EARLY_EXPANSION)
  target_compile_definitions(${COMPONENT_LIB} PRIVATE SBB_DIAG_PSRAM_INTEGRITY=1)
endif()

if(SBB_USB_ECHO AND NOT CMAKE_BUILD_EARLY_EXPANSION)
  target_compile_definitions(${COMPONENT_LIB} PRIVATE SBB_USB_ECHO=1)
endif()

if(SBB_DIAG_RADIO_START_REASON AND NOT CMAKE_BUILD_EARLY_EXPANSION)
  target_compile_definitions(${COMPONENT_LIB} PRIVATE SBB_DIAG_RADIO_START_REASON=1)
endif()
if(SBB_DIAG_SAMPLER_PIPELINE AND NOT CMAKE_BUILD_EARLY_EXPANSION)
  target_compile_definitions(${COMPONENT_LIB} PRIVATE SBB_DIAG_SAMPLER_PIPELINE=1)
endif()
if(SBB_DIAG_POWER_FRESHNESS AND NOT CMAKE_BUILD_EARLY_EXPANSION)
  target_compile_definitions(${COMPONENT_LIB} PRIVATE SBB_DIAG_POWER_FRESHNESS=1)
  # SDK references arrive after this archive; retain the observer explicitly.
  target_link_libraries(${COMPONENT_LIB} INTERFACE
      "-u __wrap_pbkdf2_sha1" "-Wl,--wrap=pbkdf2_sha1")
endif()
if(SBB_EXPERIMENT_WIFI_TASK_PRIORITY AND NOT CMAKE_BUILD_EARLY_EXPANSION)
  target_compile_definitions(${COMPONENT_LIB} PRIVATE SBB_EXPERIMENT_WIFI_TASK_PRIORITY=1)
  target_link_libraries(${COMPONENT_LIB} INTERFACE
      "-u __wrap_xTaskCreatePinnedToCore" "-Wl,--wrap=xTaskCreatePinnedToCore")
endif()
if(SBB_DIAG_I2C_STAGES AND NOT CMAKE_BUILD_EARLY_EXPANSION)
  target_compile_definitions(${COMPONENT_LIB} PRIVATE SBB_DIAG_I2C_STAGES=1)
  target_link_libraries(${COMPONENT_LIB} INTERFACE
      "-Wl,--wrap=xQueueReceive" "-Wl,--wrap=xQueueGenericSendFromISR"
      "-Wl,--wrap=vTaskSwitchContext")
endif()
if(SBB_EXPERIMENT_I2C_EVENT_YIELD AND NOT CMAKE_BUILD_EARLY_EXPANSION)
  target_compile_definitions(${COMPONENT_LIB} PRIVATE SBB_EXPERIMENT_I2C_EVENT_YIELD=1)
endif()

if(SBB_EXPERIMENT_I2C_PAIR_URGENT AND NOT CMAKE_BUILD_EARLY_EXPANSION)
  target_compile_definitions(${COMPONENT_LIB} PRIVATE SBB_EXPERIMENT_I2C_PAIR_URGENT=1)
  target_link_libraries(${COMPONENT_LIB} INTERFACE "-Wl,--wrap=xTaskGetTickCount")
endif()

if(SBB_DIAG_I2C_URGENT_SELFTEST AND NOT CMAKE_BUILD_EARLY_EXPANSION)
  target_compile_definitions(${COMPONENT_LIB} PRIVATE SBB_DIAG_I2C_URGENT_SELFTEST=1)
endif()

if(SBB_DIAG_R2_SWITCH_CENSUS AND NOT CMAKE_BUILD_EARLY_EXPANSION)
  target_link_libraries(${COMPONENT_LIB} INTERFACE "-u __wrap_vTaskSwitchContext" "-Wl,--wrap=vTaskSwitchContext")
endif()

if(SBB_DIAG_FLASH_CACHE_PROBE AND NOT CMAKE_BUILD_EARLY_EXPANSION)
  target_link_libraries(${COMPONENT_LIB} INTERFACE "-u __wrap_spi_flash_check_and_flush_cache" "-Wl,--wrap=spi_flash_check_and_flush_cache")
endif()

if(SBB_DIAG_TIMER_PERF AND NOT CMAKE_BUILD_EARLY_EXPANSION)
  target_link_libraries(${COMPONENT_LIB} INTERFACE "-u __wrap_vTaskSwitchContext" "-Wl,--wrap=vTaskSwitchContext")
endif()



if(SBB_DIAG_NATIVE_TIMER_PHASE AND NOT CMAKE_BUILD_EARLY_EXPANSION)
  target_link_options(${COMPONENT_LIB} INTERFACE "-Wl,--wrap=systimer_hal_get_counter_value" "-Wl,--wrap=vTaskSwitchContext")
endif()
