# Unit tests (Unity + CTest). Backlog: FND-04 (one executable per test/<m>/),
# FND-03 (test_support library).
include(FetchContent)
FetchContent_Declare(unity
  GIT_REPOSITORY https://github.com/ThrowTheSwitch/Unity.git
  GIT_TAG v2.6.0
  GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(unity)

add_library(test_support STATIC support/test_support.c)
target_include_directories(test_support PUBLIC support)
target_link_libraries(test_support PUBLIC unity common platform_sim settings health_supervisor)

find_package(Python3 REQUIRED COMPONENTS Interpreter)

# Protection/flag guards for the explicitly approved compiler profile mechanism.
add_test(NAME compiler_profile_build_guard
  COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/test_compiler_profile.py)

# Backlog: VM-00. Assemble a test program into a C header for one test:
#   sbb_test_program(<test> <file.sbs>)
# -> ${CMAKE_BINARY_DIR}/test/programs/<name>_sbp.h with "static const uint8_t
#    <name>_sbp[]" (counter.sbs -> counter_sbp.h, counter_sbp), on the include
#    path of test_<test>. The _sbp suffix avoids clashes with module headers
#    (services.sbs vs services.h). Call it from test/<test>/test.cmake.
function(sbb_test_program test source)
  get_filename_component(_name "${source}" NAME_WE)
  get_filename_component(_src "${source}" ABSOLUTE BASE_DIR "${CMAKE_SOURCE_DIR}")
  set(_dir "${CMAKE_BINARY_DIR}/test/programs")
  file(MAKE_DIRECTORY "${_dir}")
  add_custom_command(
    OUTPUT "${_dir}/${_name}_sbp.h"
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/asm/asm.py "${_src}"
            -o "${_dir}/${_name}.sbp" --c-array ${_name}_sbp
            --c-out "${_dir}/${_name}_sbp.h"
    DEPENDS "${_src}" ${ARGN} ${CMAKE_SOURCE_DIR}/tools/asm/asm.py
            ${CMAKE_SOURCE_DIR}/definitions/isa.yaml
    COMMENT "Assembling ${_name}.sbs (VM-00)")
  add_custom_target(program_${test}_${_name} DEPENDS "${_dir}/${_name}_sbp.h")
  add_dependencies(test_${test} program_${test}_${_name})
  target_include_directories(test_${test} PRIVATE "${_dir}")
endfunction()

file(GLOB _test_dirs LIST_DIRECTORIES true "${CMAKE_CURRENT_LIST_DIR}/*")
list(SORT _test_dirs)
foreach(_dir ${_test_dirs})
  get_filename_component(_m "${_dir}" NAME)
  if(_m STREQUAL "big_static_storage" AND NOT SBB_EXPERIMENT_REGISTRY_BITMAP_PSRAM)
    continue()
  endif()
  if(_m STREQUAL "causal_timing" AND NOT SBB_DIAG_R2_CAUSAL_TIMING)
    continue()
  endif()
  if(_m STREQUAL "row_lock_trace" AND NOT SBB_DIAG_R2_ROW_LOCK_TRACE)
    continue()
  endif()
  if(_m STREQUAL "publish_cost" AND NOT SBB_DIAG_R2_PUBLISH_COST_TRACE)
    continue()
  endif()
  if(_m STREQUAL "critical_window" AND NOT SBB_DIAG_R2_CRITICAL_WINDOW_TRACE)
    continue()
  endif()
  if(_m STREQUAL "deadline_syscall" AND NOT SBB_DIAG_R2_SYSCALL_CONTEXT_TRACE)
    continue()
  endif()
  if(IS_DIRECTORY "${_dir}" AND NOT _m STREQUAL "support"
     AND EXISTS "${_dir}/test_${_m}.c")
    add_executable(test_${_m} "${_dir}/test_${_m}.c")
    target_link_libraries(test_${_m} PRIVATE unity test_support)
    if(TARGET ${_m})
      target_link_libraries(test_${_m} PRIVATE ${_m})
    endif()
    # Optional test/<m>/test.cmake: extra libraries for tests that are not
    # named after one module (e.g. hal_headers, platform_sim).
    if(EXISTS "${_dir}/test.cmake")
      include("${_dir}/test.cmake")
    endif()
    add_test(NAME ${_m} COMMAND test_${_m})
  endif()
endforeach()

# FND-02: generator tests (broken YAML files) run with the C tests.
add_test(NAME gen_definitions
         COMMAND ${Python3_EXECUTABLE} -m unittest test_gen.py
         WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}/tools/gen)

# VM-00: assembler tests.
add_test(NAME asm_tests
         COMMAND ${Python3_EXECUTABLE} -m unittest test_asm.py
         WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}/tools/asm)

# CPU diagnostic tooling: keep the reset-regression cases in hosted SIM runs.
add_test(NAME diagnostic_reset_fence
         COMMAND ${Python3_EXECUTABLE} -m unittest -v test_diagnostic_reset_fence.py
         WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}/tools)
set_tests_properties(diagnostic_reset_fence PROPERTIES TIMEOUT 15)

# Temporary profile decoder must reject missing or incoherent diagnostic windows.
add_test(NAME cpu_profile_decode
         COMMAND ${Python3_EXECUTABLE} -m unittest -v test_cpu_profile_decode.py
         WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}/tools)
set_tests_properties(cpu_profile_decode PROPERTIES TIMEOUT 15)

add_test(NAME vm_wake_decode
         COMMAND ${Python3_EXECUTABLE} -m unittest -v test_vm_wake_decode.py
         WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}/tools)
set_tests_properties(vm_wake_decode PROPERTIES TIMEOUT 15)

# VM-07: ten simulated seconds, both counter programs.
if(NOT SBB_SIM_THREADS)
  foreach(_demo counter loop_and_counter)
    add_test(NAME twin_${_demo} COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_SOURCE_DIR}/tools/compare_runs.py --run $<TARGET_FILE:backbone_twin>
      ${SBB_DEMO_INCLUDE}/${_demo}.sbp)
  endforeach()
endif()

# DRV-01: generated Python protobuf and cross-language USB framing checks.
set(_flow_python "${CMAKE_BINARY_DIR}/flow-python")
file(MAKE_DIRECTORY "${_flow_python}")
add_custom_command(OUTPUT "${_flow_python}/flow_pb2.py"
  COMMAND ${Python3_EXECUTABLE} -m grpc_tools.protoc -I ${CMAKE_SOURCE_DIR}/definitions
          --python_out=${_flow_python} ${CMAKE_SOURCE_DIR}/definitions/flow.proto
  DEPENDS ${CMAKE_SOURCE_DIR}/definitions/flow.proto)
add_custom_target(flow_python_proto ALL DEPENDS "${_flow_python}/flow_pb2.py")
add_executable(flow_cli_codec_peer flow_cli/codec_peer.c)
add_dependencies(flow_cli_codec_peer flow_python_proto)
target_link_libraries(flow_cli_codec_peer PRIVATE message_codec)
add_test(NAME flow_cli COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/test/flow_cli/test_client.py
  $<TARGET_FILE:flow_cli_codec_peer> "${_flow_python}")

# FLOW-REC-01: fixtures decoded by both the firmware codec and Python client.
add_test(NAME flow_identity_fixtures
  COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/test/flow_identity/fixtures.py
    "${_flow_python}" $<TARGET_FILE:flow_cli_codec_peer>
    "${CMAKE_BINARY_DIR}/flow-identity-fixtures")

# FLOW-REC-01-SAF: fixtures are emitted by the actual firmware wire codec.
add_test(NAME loader_safety_fixtures
  COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/test/loader_safety/fixtures.py
    "${_flow_python}" $<TARGET_FILE:flow_cli_codec_peer>
    "${CMAKE_BINARY_DIR}/loader-safety-fixtures")
