# sbb_module(): turn the calling folder into a module, both for plain CMake
# (PC build "sim") and for ESP-IDF (board build).
#
# Backlog: FND-04. Manual 11 "struttura_progetto", sections "Un modulo" and
# "File nella radice".
#
# It MUST be a macro, not a function: ESP-IDF reads the arguments of
# idf_component_register in the scope of the caller.
#
#   sbb_module([REQUIRES <modules>...] [PRIV_REQUIRES <modules>...]
#              [DEFINES <NAME=VALUE>...])
#
# Module name = folder name; sources = every *.c of the folder (not
# recursive); public include folder = include/ (if it exists).
include_guard(GLOBAL)

macro(sbb_module)
  cmake_parse_arguments(_SBB "" "" "REQUIRES;PRIV_REQUIRES;DEFINES" ${ARGN})
  get_filename_component(_sbb_name "${CMAKE_CURRENT_LIST_DIR}" NAME)
  if(ESP_PLATFORM)
    # CONFIGURE_DEPENDS is not allowed in ESP-IDF's script mode.
    file(GLOB _sbb_srcs "${CMAKE_CURRENT_LIST_DIR}/*.c")
  else()
    file(GLOB _sbb_srcs CONFIGURE_DEPENDS "${CMAKE_CURRENT_LIST_DIR}/*.c")
  endif()
  set(_sbb_inc "")
  if(EXISTS "${CMAKE_CURRENT_LIST_DIR}/include")
    set(_sbb_inc include)
  endif()

  if(ESP_PLATFORM)
    # ESP-IDF component: the component name is the folder name.
    idf_component_register(SRCS ${_sbb_srcs}
                           INCLUDE_DIRS ${_sbb_inc}
                           REQUIRES ${_SBB_REQUIRES}
                           PRIV_REQUIRES ${_SBB_PRIV_REQUIRES})
    if(NOT CMAKE_BUILD_EARLY_EXPANSION AND _SBB_DEFINES)
      if(_sbb_srcs)
        target_compile_definitions(${COMPONENT_LIB} PRIVATE ${_SBB_DEFINES})
      else()
        target_compile_definitions(${COMPONENT_LIB} INTERFACE ${_SBB_DEFINES})
      endif()
    endif()
  else()
    if(_sbb_srcs)
      add_library(${_sbb_name} STATIC ${_sbb_srcs})
      if(_sbb_inc)
        target_include_directories(${_sbb_name} PUBLIC
                                   "${CMAKE_CURRENT_LIST_DIR}/include")
      endif()
      target_link_libraries(${_sbb_name} PUBLIC ${_SBB_REQUIRES}
                            PRIVATE ${_SBB_PRIV_REQUIRES})
      if(_SBB_DEFINES)
        target_compile_definitions(${_sbb_name} PRIVATE ${_SBB_DEFINES})
      endif()
    else()
      # Header-only module (e.g. a HAL family): INTERFACE library.
      add_library(${_sbb_name} INTERFACE)
      if(_sbb_inc)
        target_include_directories(${_sbb_name} INTERFACE
                                   "${CMAKE_CURRENT_LIST_DIR}/include")
      endif()
      target_link_libraries(${_sbb_name} INTERFACE ${_SBB_REQUIRES}
                            ${_SBB_PRIV_REQUIRES})
      if(_SBB_DEFINES)
        target_compile_definitions(${_sbb_name} INTERFACE ${_SBB_DEFINES})
      endif()
    endif()
  endif()
endmacro()
