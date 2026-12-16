include(${CMAKE_CURRENT_LIST_DIR}/../../cmake/sbb_module.cmake)
sbb_module(REQUIRES common generated settings analog)
if(ESP_PLATFORM AND NOT CMAKE_BUILD_EARLY_EXPANSION)
  # The existing Settings/Flow/meter static-library cycle can expose an ADC
  # caller only on IDF's third scan. Rescan once more to resolve its snapshot.
  set_property(TARGET ${COMPONENT_LIB} PROPERTY LINK_INTERFACE_MULTIPLICITY 4)
endif()
