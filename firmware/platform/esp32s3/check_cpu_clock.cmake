# DEC-CPU-240-20261216: check the resolved SDK configuration, not defaults.
# An old generated sdkconfig otherwise silently retains the 160 MHz choice.
if(NOT "${CONFIG_ESP_DEFAULT_CPU_FREQ_MHZ}" STREQUAL "240")
  message(FATAL_ERROR
    "DEC-CPU-240-20261216 requires resolved CPU frequency 240 MHz; "
    "found '${CONFIG_ESP_DEFAULT_CPU_FREQ_MHZ}'. Configure a fresh build "
    "directory using sdkconfig.defaults; preserve existing user configs.")
endif()
