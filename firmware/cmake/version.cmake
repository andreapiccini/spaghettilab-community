# Firmware version from the latest git tag vX.Y.Z.
# Backlog: FND-05. Manual 11 "scelte_implementazione" (row Versione).
# Sets FW_VERSION = X.Y.Z, or 0.0.0 when there is no matching tag.
set(FW_VERSION "0.0.0")
find_package(Git QUIET)
if(GIT_FOUND)
  execute_process(
    COMMAND ${GIT_EXECUTABLE} describe --tags --match "v[0-9]*" --abbrev=0
    WORKING_DIRECTORY ${CMAKE_CURRENT_LIST_DIR}/..
    OUTPUT_VARIABLE _fw_tag
    OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_QUIET
    RESULT_VARIABLE _fw_result)
  if(_fw_result EQUAL 0 AND _fw_tag MATCHES "^v([0-9]+\\.[0-9]+\\.[0-9]+)$")
    set(FW_VERSION "${CMAKE_MATCH_1}")
  endif()
endif()
message(STATUS "Backbone firmware version: ${FW_VERSION}")
