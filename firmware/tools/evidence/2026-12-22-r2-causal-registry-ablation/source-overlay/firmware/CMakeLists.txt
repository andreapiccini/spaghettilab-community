# Backbone firmware: root build file.
#
# Backlog: FND-04 (sim and board builds). Manual 11 "struttura_progetto",
# section "File nella radice"; D78 (C11, CMake presets, Unity), D79 (ESP-IDF
# only in platform/).
cmake_minimum_required(VERSION 3.16)
include(${CMAKE_CURRENT_LIST_DIR}/cmake/version.cmake)   # FND-05

# DEC-DEADLINE-TIMER-PRIORITY-R1-20261221: bench opt-in, no implicit promotion.
option(SBB_EXPERIMENT_DEADLINE_TIMER "Use hardware deadline wake and safe priority checkpoints" OFF)
if(SBB_EXPERIMENT_DEADLINE_TIMER)
  add_compile_definitions(SBB_EXPERIMENT_DEADLINE_TIMER=1)
endif()

# DEC-HEALTH-STOP-ATOMIC-20261221: qualify on hardware before default adoption.
option(SBB_EXPERIMENT_HEALTH_STOP_ATOMIC "Read authoritative health stop state without waiting for its mutex" OFF)
if(SBB_EXPERIMENT_HEALTH_STOP_ATOMIC)
  add_compile_definitions(SBB_EXPERIMENT_HEALTH_STOP_ATOMIC=1)
endif()

# DEC-ROW-ADMISSION-SNAPSHOT-20261221: Runtime-only derived admission result.
option(SBB_EXPERIMENT_ROW_ADMISSION_SNAPSHOT "Read row isolation admission without waiting for the row mutex" OFF)
# Only row_manager and scheduler need this private define; keep SDK units
# unchanged and reuse their objects between qualified bench variants.

# DEC-DEADLINE-BURST-BUDGET-20261221: reuse seven priority turns per Runtime pass.
option(SBB_EXPERIMENT_DEADLINE_BURST_BUDGET "Share a bounded priority credit budget across deadline checkpoints" OFF)
set(SBB_DEADLINE_URGENT_INSTRUCTIONS "64" CACHE STRING "Experimental urgent quantum:64,16 or8 instructions")
set_property(CACHE SBB_DEADLINE_URGENT_INSTRUCTIONS PROPERTY STRINGS 64 16 8)
if(NOT SBB_DEADLINE_URGENT_INSTRUCTIONS MATCHES "^(64|16|8)$")
  message(FATAL_ERROR "Urgent quantum must be64,16or8")
endif()
if(SBB_EXPERIMENT_DEADLINE_BURST_BUDGET AND NOT SBB_EXPERIMENT_DEADLINE_TIMER)
  message(FATAL_ERROR "Deadline burst requires deadline timerR1")
endif()
if(NOT SBB_EXPERIMENT_DEADLINE_BURST_BUDGET AND NOT SBB_DEADLINE_URGENT_INSTRUCTIONS STREQUAL "64")
  message(FATAL_ERROR "Nonstandard urgent quantum requires the burst experiment")
endif()

# DEC-RUNTIME-EXECUTOR-WORKER-R2-20261221: explicitly approved experimental branch.
option(SBB_EXPERIMENT_RUNTIME_R2 "Separate Runtime execution from bounded service work" OFF)
set(SBB_RUNTIME_SERVICE_CORE "0" CACHE STRING "Experimental service worker affinity,0 or1")
set_property(CACHE SBB_RUNTIME_SERVICE_CORE PROPERTY STRINGS 0 1)
set(SBB_RUNTIME_FRAGMENT_INSTRUCTIONS "16" CACHE STRING "R2 deadline fragment and polling interval,16 or8")
set_property(CACHE SBB_RUNTIME_FRAGMENT_INSTRUCTIONS PROPERTY STRINGS 16 8)
if(NOT SBB_RUNTIME_FRAGMENT_INSTRUCTIONS MATCHES "^(16|8)$")
  message(FATAL_ERROR "RuntimeR2 fragment must be16or8")
endif()
if(NOT SBB_RUNTIME_SERVICE_CORE MATCHES "^[01]$")
  message(FATAL_ERROR "Service worker core must be0or1")
endif()
if(SBB_EXPERIMENT_RUNTIME_R2)
  if(NOT SBB_EXPERIMENT_DEADLINE_TIMER OR NOT SBB_EXPERIMENT_HEALTH_STOP_ATOMIC
      OR NOT SBB_EXPERIMENT_ROW_ADMISSION_SNAPSHOT)
    message(FATAL_ERROR "RuntimeR2 requires deadline timer, atomic stop and row admission snapshot")
  endif()
  if(SBB_EXPERIMENT_DEADLINE_BURST_BUDGET)
    message(FATAL_ERROR "RuntimeR2 replaces the Burst policy; select only one")
  endif()
  add_compile_definitions(SBB_EXPERIMENT_RUNTIME_R2=1 SBB_RUNTIME_SERVICE_CORE=${SBB_RUNTIME_SERVICE_CORE}
      SBB_RUNTIME_FRAGMENT_INSTRUCTIONS=${SBB_RUNTIME_FRAGMENT_INSTRUCTIONS})
endif()

# DEC-R2-DEADLINE-CONTINUATION-20261221: approved, experimental/default OFF.
option(SBB_EXPERIMENT_R2_FINALIZE_BACKGROUND "Keep R2 service heartbeat schedulable during SDK finalization" OFF)
if(SBB_EXPERIMENT_R2_FINALIZE_BACKGROUND)
  if(NOT SBB_EXPERIMENT_RUNTIME_R2)
    message(FATAL_ERROR "Background finalization requires RuntimeR2")
  endif()
  add_compile_definitions(SBB_EXPERIMENT_R2_FINALIZE_BACKGROUND=1)
endif()

option(SBB_EXPERIMENT_R2_DEADLINE_SAFEPOINTS "Observe deadlines at ordinary VM instruction boundaries" OFF)
if(SBB_EXPERIMENT_R2_DEADLINE_SAFEPOINTS)
  if(NOT SBB_EXPERIMENT_RUNTIME_R2)
    message(FATAL_ERROR "Deadline safepoints require RuntimeR2")
  endif()
  add_compile_definitions(SBB_EXPERIMENT_R2_DEADLINE_SAFEPOINTS=1)
endif()

option(SBB_EXPERIMENT_R2_DEADLINE_CONTINUATION "Keep due logical turns urgent across fragments" OFF)
if(SBB_EXPERIMENT_R2_DEADLINE_CONTINUATION)
  if(NOT SBB_EXPERIMENT_RUNTIME_R2)
    message(FATAL_ERROR "Deadline continuation requires RuntimeR2")
  endif()
  add_compile_definitions(SBB_EXPERIMENT_R2_DEADLINE_CONTINUATION=1)
endif()

# DEC-R2-DEADLINE-FIRST-STEP-20261222: approved 1+15 dispatch experiment.
option(SBB_EXPERIMENT_R2_DEADLINE_FIRST_STEP "Resume all due contexts before completing urgent fragments" OFF)
if(SBB_EXPERIMENT_R2_DEADLINE_FIRST_STEP)
  if(NOT SBB_EXPERIMENT_RUNTIME_R2 OR NOT SBB_RUNTIME_FRAGMENT_INSTRUCTIONS STREQUAL "16"
      OR SBB_EXPERIMENT_R2_DEADLINE_CONTINUATION OR SBB_EXPERIMENT_R2_DEADLINE_SAFEPOINTS)
    message(FATAL_ERROR "First-step dispatch requires R2/Q16 without continuation or safepoints")
  endif()
  add_compile_definitions(SBB_EXPERIMENT_R2_DEADLINE_FIRST_STEP=1)
endif()

# DEC-CPU-DIAGNOSTIC-20261218: temporary observer, never enabled implicitly.
option(SBB_EXPERIMENT_R2_DEADLINE_REENTRY "Admit a newly expired wait of an already served context" OFF)
if(SBB_EXPERIMENT_R2_DEADLINE_REENTRY)
  if(NOT SBB_EXPERIMENT_RUNTIME_R2 OR NOT SBB_RUNTIME_FRAGMENT_INSTRUCTIONS MATCHES "^(16|8)$"
      OR SBB_EXPERIMENT_R2_DEADLINE_FIRST_STEP OR SBB_EXPERIMENT_R2_DEADLINE_CONTINUATION
      OR SBB_EXPERIMENT_R2_DEADLINE_SAFEPOINTS)
    message(FATAL_ERROR "Deadline reentry requires R2/Q16orQ8 without other dispatch experiments")
  endif()
  add_compile_definitions(SBB_EXPERIMENT_R2_DEADLINE_REENTRY=1)
endif()

option(SBB_EXPERIMENT_R2_POST_WAKE_DISPATCH "Dispatch fresh expirations before the ordinary VM loop" OFF)
if(SBB_EXPERIMENT_R2_POST_WAKE_DISPATCH)
  if(NOT SBB_EXPERIMENT_RUNTIME_R2 OR NOT SBB_RUNTIME_FRAGMENT_INSTRUCTIONS MATCHES "^(16|8)$"
      OR SBB_EXPERIMENT_R2_DEADLINE_FIRST_STEP OR SBB_EXPERIMENT_R2_DEADLINE_CONTINUATION
      OR SBB_EXPERIMENT_R2_DEADLINE_SAFEPOINTS)
    message(FATAL_ERROR "Post-wake dispatch requires R2/Q16orQ8 without other dispatch experiments")
  endif()
  add_compile_definitions(SBB_EXPERIMENT_R2_POST_WAKE_DISPATCH=1)
endif()

option(SBB_EXPERIMENT_R2_FIRST_RESUME_DISPATCH "Prioritize new deadline resumes between bounded continuations" OFF)
if(SBB_EXPERIMENT_R2_FIRST_RESUME_DISPATCH)
  if(NOT SBB_EXPERIMENT_RUNTIME_R2 OR NOT SBB_RUNTIME_FRAGMENT_INSTRUCTIONS MATCHES "^(16|8)$"
      OR NOT SBB_EXPERIMENT_R2_DEADLINE_REENTRY OR NOT SBB_EXPERIMENT_R2_POST_WAKE_DISPATCH
      OR SBB_EXPERIMENT_R2_DEADLINE_FIRST_STEP OR SBB_EXPERIMENT_R2_DEADLINE_CONTINUATION
      OR SBB_EXPERIMENT_R2_DEADLINE_SAFEPOINTS)
    message(FATAL_ERROR "First-resume dispatch requires R2/Q16orQ8/reentry/post-wake without older dispatch variants")
  endif()
  add_compile_definitions(SBB_EXPERIMENT_R2_FIRST_RESUME_DISPATCH=1)
endif()

# DEC-R2-CAUSAL-TIMING-20261222: separate low-volume bench observer, OFF.
option(SBB_DIAG_R2_CAUSAL_TIMING "Correlate every bench wait with its hardware alarm and VM resume" OFF)
if(SBB_DIAG_R2_CAUSAL_TIMING)
  if(NOT SBB_EXPERIMENT_RUNTIME_R2 OR NOT SBB_EXPERIMENT_R2_FIRST_RESUME_DISPATCH)
    message(FATAL_ERROR "Causal timing requires R2 first-resume")
  endif()
  add_compile_definitions(SBB_DIAG_R2_CAUSAL_TIMING=1)
endif()

option(SBB_EXPERIMENT_DEADLINE_CLOCK_BRACKET "Use a preceding time sample for the hardware alarm target" OFF)
if(SBB_EXPERIMENT_DEADLINE_CLOCK_BRACKET)
  if(NOT SBB_EXPERIMENT_DEADLINE_TIMER)
    message(FATAL_ERROR "Deadline clock bracket requires the deadline timer")
  endif()
  add_compile_definitions(SBB_EXPERIMENT_DEADLINE_CLOCK_BRACKET=1)
endif()

# DEC-R2-ORDINARY-IRQ-PREEMPT-20261222: instruction boundaries, never mid-syscall.
option(SBB_EXPERIMENT_R2_ORDINARY_IRQ_PREEMPT "React to pending IRQ between ordinary VM instructions" OFF)
if(SBB_EXPERIMENT_R2_ORDINARY_IRQ_PREEMPT)
  if(NOT SBB_EXPERIMENT_RUNTIME_R2 OR NOT SBB_EXPERIMENT_R2_FIRST_RESUME_DISPATCH
      OR SBB_EXPERIMENT_R2_DEADLINE_SAFEPOINTS)
    message(FATAL_ERROR "Ordinary IRQ preemption requires R2 first-resume without the old safepoints variant")
  endif()
  add_compile_definitions(SBB_EXPERIMENT_R2_ORDINARY_IRQ_PREEMPT=1)
endif()

# Isolate instruction polling from the rejected combined scheduler change.
option(SBB_EXPERIMENT_R2_EVENT_SERVICES_B "Experimental empty-registry wake hint" OFF)
if(SBB_EXPERIMENT_R2_EVENT_SERVICES_B)
    if(NOT SBB_EXPERIMENT_R2_EVENT_SERVICES_A)
        message(FATAL_ERROR "Event services B requires group A")
    endif()
    add_compile_definitions(SBB_EXPERIMENT_R2_EVENT_SERVICES_B=1)
endif()
option(SBB_EXPERIMENT_R2_EVENT_SERVICES_A "Experimental active-only debug, remote transactions and IO retries" OFF)
if(SBB_EXPERIMENT_R2_EVENT_SERVICES_A)
    if(NOT SBB_EXPERIMENT_RUNTIME_R2 OR NOT SBB_EXPERIMENT_R2_FIRST_RESUME_DISPATCH)
        message(FATAL_ERROR "Event services A requires R2 first-resume")
    endif()
    add_compile_definitions(SBB_EXPERIMENT_R2_EVENT_SERVICES_A=1)
endif()
option(SBB_EXPERIMENT_R2_RECOVERY_EMPTY_HINT "Experimental empty recovery hint, full checks retained for work" OFF)
if(SBB_EXPERIMENT_R2_RECOVERY_EMPTY_HINT)
    if(NOT SBB_EXPERIMENT_RUNTIME_R2 OR NOT SBB_EXPERIMENT_R2_FIRST_RESUME_DISPATCH)
        message(FATAL_ERROR "Recovery hint requires R2 first-resume")
    endif()
    add_compile_definitions(SBB_EXPERIMENT_R2_RECOVERY_EMPTY_HINT=1)
endif()
option(SBB_EXPERIMENT_R2_OPERAND_CACHE "Experimental private DRAM VM operand-length cache" OFF)
if(SBB_EXPERIMENT_R2_OPERAND_CACHE)
    if(NOT SBB_EXPERIMENT_R2_FIRST_RESUME_DISPATCH)
        message(FATAL_ERROR "R2 operand cache requires first-resume dispatch")
    endif()
    add_compile_definitions(SBB_EXPERIMENT_R2_OPERAND_CACHE=1)
endif()
option(SBB_EXPERIMENT_R2_INSTRUCTION_IRQ_POLL_ONLY "Poll pending at ordinary instruction boundaries without scheduler rearm changes" OFF)
if(SBB_EXPERIMENT_R2_INSTRUCTION_IRQ_POLL_ONLY)
  if(NOT SBB_EXPERIMENT_RUNTIME_R2 OR NOT SBB_EXPERIMENT_R2_FIRST_RESUME_DISPATCH
      OR SBB_EXPERIMENT_R2_ORDINARY_IRQ_PREEMPT OR SBB_EXPERIMENT_R2_DEADLINE_SAFEPOINTS)
    message(FATAL_ERROR "Instruction-only IRQ polling requires R2 first-resume without combined or old safepoints")
  endif()
  add_compile_definitions(SBB_EXPERIMENT_R2_INSTRUCTION_IRQ_POLL_ONLY=1)
endif()

# DEC-R2-HOT-CODE-IRAM-20261222: placement only, no Application SDK dependency.
option(SBB_EXPERIMENT_R2_HOT_CODE_IRAM "Place two selected R2 hot functions in internal instruction RAM" OFF)
if(SBB_EXPERIMENT_R2_HOT_CODE_IRAM AND
    (NOT SBB_EXPERIMENT_RUNTIME_R2 OR NOT SBB_EXPERIMENT_R2_FIRST_RESUME_DISPATCH))
  message(FATAL_ERROR "R2 hot-code placement requires the qualified R2 first-resume policy")
endif()

option(SBB_EXPERIMENT_BUS_SUBSCRIPTION_INDEX "Visit only subscriptions of the published topic" OFF)
if(SBB_EXPERIMENT_BUS_SUBSCRIPTION_INDEX)
  add_compile_definitions(SBB_EXPERIMENT_BUS_SUBSCRIPTION_INDEX=1)
endif()

# DEC-R2-VPORT-COMM-HINT-20261222: avoid acquiring the row mutex for no work.
option(SBB_EXPERIMENT_R2_VPORT_COMM_HINT "Publish whether Vport persistence has work for Comm" OFF)
if(SBB_EXPERIMENT_R2_VPORT_COMM_HINT)
  if(NOT SBB_EXPERIMENT_RUNTIME_R2 OR NOT SBB_EXPERIMENT_ROW_ADMISSION_SNAPSHOT)
    message(FATAL_ERROR "Vport Comm hint requires R2 and the row admission publisher")
  endif()
  add_compile_definitions(SBB_EXPERIMENT_R2_VPORT_COMM_HINT=1)
endif()

option(SBB_DIAG_CPU_PROFILE "Collect bounded CPU/Safety/Power diagnostic records" OFF)
if(SBB_DIAG_CPU_PROFILE)
  add_compile_definitions(SBB_DIAG_CPU_PROFILE=1)
endif()

# DEC-CAN-DIAG-20261219: isolated temporary observer, explicit opt-in.
option(SBB_DIAG_CAN_PROFILE "Collect bounded CAN controller diagnostic records" OFF)
if(SBB_DIAG_CAN_PROFILE AND SBB_DIAG_CPU_PROFILE)
  message(FATAL_ERROR "CAN and CPU temporary observers must be used separately")
endif()
if(SBB_DIAG_CAN_PROFILE)
  add_compile_definitions(SBB_DIAG_CAN_PROFILE=1)
endif()

# Temporary same-image RX experiment; never selected by product settings.
option(SBB_DIAG_RX_COMPARE "Compare RX algorithms and count Runtime rounds on bench" OFF)
if(SBB_DIAG_RX_COMPARE AND NOT SBB_DIAG_CPU_PROFILE)
  message(FATAL_ERROR "RX comparison requires the CPU observer")
endif()
if(SBB_DIAG_RX_COMPARE)
  add_compile_definitions(SBB_DIAG_RX_COMPARE=1)
endif()

# Temporary Comm subpath observer; all functions still execute normally.
option(SBB_DIAG_COMM_PROFILE "Sample bounded Comm subpath elapsed times" OFF)
if(SBB_DIAG_COMM_PROFILE AND NOT SBB_DIAG_CPU_PROFILE)
  message(FATAL_ERROR "Comm profile requires the CPU observer")
endif()
if(SBB_DIAG_COMM_PROFILE)
  add_compile_definitions(SBB_DIAG_COMM_PROFILE=1)
endif()

# Temporary Runtime phase observer; no scheduling or service changes.
option(SBB_DIAG_RUNTIME_PROFILE "Sample Runtime phases and queue waits" OFF)
if(SBB_DIAG_RUNTIME_PROFILE AND (NOT SBB_DIAG_CPU_PROFILE OR NOT SBB_DIAG_RX_COMPARE))
  message(FATAL_ERROR "Runtime profile requires CPU and Runtime round observers")
endif()
if(SBB_DIAG_RUNTIME_PROFILE)
  add_compile_definitions(SBB_DIAG_RUNTIME_PROFILE=1)
endif()
option(SBB_DIAG_RUNTIME_IDLE_WAIT_COMPARE "Bench-only no-program Runtime wait comparison" OFF)
if(SBB_DIAG_RUNTIME_IDLE_WAIT_COMPARE AND (NOT SBB_DIAG_CPU_PROFILE OR NOT SBB_DIAG_RUNTIME_PROFILE))
  message(FATAL_ERROR "Runtime wait comparison requires CPU and Runtime observers")
endif()
if(SBB_DIAG_RUNTIME_IDLE_WAIT_COMPARE)
  add_compile_definitions(SBB_DIAG_RUNTIME_IDLE_WAIT_COMPARE=1)
endif()

# DEC-DEADLINE-OUTLIER-TRACE-20261221: isolated bounded observer, opt-in.
option(SBB_DIAG_DEADLINE_TRACE "Trace short-deadline mutex waits on the bench" OFF)
if(SBB_DIAG_DEADLINE_TRACE)
  if(NOT SBB_EXPERIMENT_DEADLINE_TIMER OR SBB_DIAG_CPU_PROFILE OR SBB_DIAG_CAN_PROFILE
      OR SBB_DIAG_RX_COMPARE OR SBB_DIAG_COMM_PROFILE OR SBB_DIAG_RUNTIME_PROFILE
      OR SBB_DIAG_RUNTIME_IDLE_WAIT_COMPARE)
    message(FATAL_ERROR "Deadline trace requires deadline R1 alone, all other observers OFF")
  endif()
  add_compile_definitions(SBB_DIAG_DEADLINE_TRACE=1)
endif()

option(SBB_DIAG_R2_SYSCALL_CONTEXT_TRACE "Bench-only IRQ-correlated VM syscall context" OFF)
if(SBB_DIAG_R2_SYSCALL_CONTEXT_TRACE)
  if(NOT SBB_EXPERIMENT_RUNTIME_R2 OR NOT SBB_DIAG_DEADLINE_TRACE)
    message(FATAL_ERROR "Syscall context trace requires Runtime R2 and deadline trace")
  endif()
  add_compile_definitions(SBB_DIAG_R2_SYSCALL_CONTEXT_TRACE=1)
endif()

option(SBB_DIAG_R2_CRITICAL_WINDOW_TRACE "Bench-only complete PT0 wait-window attribution" OFF)
if(SBB_DIAG_R2_CRITICAL_WINDOW_TRACE)
  if(NOT SBB_EXPERIMENT_RUNTIME_R2 OR NOT SBB_DIAG_DEADLINE_TRACE OR NOT SBB_DIAG_R2_SYSCALL_CONTEXT_TRACE)
    message(FATAL_ERROR "Critical-window trace requires Runtime R2, deadline and syscall observers")
  endif()
  add_compile_definitions(SBB_DIAG_R2_CRITICAL_WINDOW_TRACE=1)
endif()

option(SBB_DIAG_R2_PUBLISH_COST_TRACE "Bench-only phases of publish in the matching wait window" OFF)
if(SBB_DIAG_R2_PUBLISH_COST_TRACE)
  if(NOT SBB_EXPERIMENT_RUNTIME_R2 OR NOT SBB_DIAG_R2_CRITICAL_WINDOW_TRACE)
    message(FATAL_ERROR "Publish cost trace requires RuntimeR2 and critical-window trace")
  endif()
  add_compile_definitions(SBB_DIAG_R2_PUBLISH_COST_TRACE=1)
endif()

option(SBB_DIAG_R2_ROW_LOCK_TRACE "Bench-only row mutex holder/release/wait correlation" OFF)
if(SBB_DIAG_R2_ROW_LOCK_TRACE)
  if(NOT SBB_EXPERIMENT_RUNTIME_R2 OR NOT SBB_DIAG_R2_CRITICAL_WINDOW_TRACE OR SBB_DIAG_R2_PUBLISH_COST_TRACE)
    message(FATAL_ERROR "Row lock trace requires RuntimeR2/window and publish observerOFF")
  endif()
  add_compile_definitions(SBB_DIAG_R2_ROW_LOCK_TRACE=1)
endif()


find_package(Python3 REQUIRED COMPONENTS Interpreter)

# PRG-02/FND-02: regenerating metadata is required after its schema changes.
file(GLOB _sbb_definition_inputs "${CMAKE_CURRENT_LIST_DIR}/definitions/*")
file(GLOB_RECURSE _sbb_dsdl_inputs
  "${CMAKE_CURRENT_LIST_DIR}/definitions/dsdl/*.dsdl"
  "${CMAKE_CURRENT_LIST_DIR}/lib/public_regulated_data_types/*.dsdl")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
  ${_sbb_dsdl_inputs} ${CMAKE_CURRENT_LIST_DIR}/tools/gen/gen_dsdl.py
  ${_sbb_definition_inputs} ${CMAKE_CURRENT_LIST_DIR}/tools/gen/gen_definitions.py
  ${CMAKE_CURRENT_LIST_DIR}/tools/asm/asm.py)

# FND-02: generate the tables shared with Flow before anything else.
execute_process(
  COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_LIST_DIR}/tools/gen/gen_definitions.py
          --out ${CMAKE_CURRENT_LIST_DIR}/lib/generated
  RESULT_VARIABLE _sbb_gen_result)
if(NOT _sbb_gen_result EQUAL 0)
  message(FATAL_ERROR "FND-02: definitions/ are not valid (see the line above)")
endif()

# FND-06: no SDK include above the HAL (dependency rule 3).
execute_process(
  COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_LIST_DIR}/tools/check_includes.py
          ${CMAKE_CURRENT_LIST_DIR}
  RESULT_VARIABLE _sbb_includes_result)
if(NOT _sbb_includes_result EQUAL 0)
  message(FATAL_ERROR "FND-06: SDK include found above the HAL (see lines above)")
endif()

# VM-07: test packages and optional compiled-in board demo.
set(SBB_DEMO_PACKAGE "" CACHE STRING "Local .sbs test package embedded in demo firmware")
set(SBB_DEMO_TOPOLOGY "" CACHE FILEPATH "Local C topology fixture embedded only in demo")
set(SBB_DEMO_INCLUDE "${CMAKE_BINARY_DIR}/demo")
file(MAKE_DIRECTORY "${SBB_DEMO_INCLUDE}")
set(_demo_packages test/programs/counter.sbs test/programs/loop_and_counter.sbs)
if(SBB_DEMO_PACKAGE)
  list(APPEND _demo_packages "${SBB_DEMO_PACKAGE}")
endif()
foreach(_demo IN LISTS _demo_packages)
  get_filename_component(_name "${_demo}" NAME_WE)
  get_filename_component(_source "${_demo}" ABSOLUTE BASE_DIR "${CMAKE_CURRENT_LIST_DIR}")
  set(_array "demo_${_name}_sbp")
  if(_demo STREQUAL SBB_DEMO_PACKAGE)
    set(_array "demo_package_sbp")
    set(_name "package")
  endif()
  execute_process(
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_LIST_DIR}/tools/asm/asm.py
            "${_source}" -o ${SBB_DEMO_INCLUDE}/${_name}.sbp
            --c-array ${_array} --c-out ${SBB_DEMO_INCLUDE}/demo_${_name}_sbp.h
    RESULT_VARIABLE _demo_result)
  if(NOT _demo_result EQUAL 0)
    message(FATAL_ERROR "VM-07: cannot assemble ${_demo}")
  endif()
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_source}" "${CMAKE_CURRENT_LIST_DIR}/test/programs/tmp102_driver.sbs")
endforeach()

if(NOT SBB_TARGET)
  set(SBB_TARGET sim)
endif()
if(NOT SBB_BOARD)
  set(SBB_BOARD backbone)
endif()

if(SBB_TARGET STREQUAL "board")
  if(NOT SBB_MICRO)
    set(SBB_MICRO esp32s3)
  endif()
  # ESP-IDF build: every folder with a CMakeLists.txt is a component.
  set(EXTRA_COMPONENT_DIRS
      ${CMAKE_CURRENT_LIST_DIR}/app
      ${CMAKE_CURRENT_LIST_DIR}/middleware
      ${CMAKE_CURRENT_LIST_DIR}/hal
      ${CMAKE_CURRENT_LIST_DIR}/lib
      ${CMAKE_CURRENT_LIST_DIR}/bsp/${SBB_BOARD}
      ${CMAKE_CURRENT_LIST_DIR}/platform/${SBB_MICRO})
  include($ENV{IDF_PATH}/tools/cmake/project.cmake)
  project(backbone)
  # Existing explicitly approved compiler profiles; default code generation unchanged.
  include(${CMAKE_CURRENT_LIST_DIR}/cmake/firmware_optimization.cmake)
  sbb_apply_firmware_optimization()
  # HAL-03: every HAL family (header only) is implemented by the platform
  # component; without this the linker does not find the HAL functions.
  file(GLOB _hal_dirs LIST_DIRECTORIES true "${CMAKE_CURRENT_LIST_DIR}/hal/*")
  foreach(_dir ${_hal_dirs})
    get_filename_component(_family "${_dir}" NAME)
    if(TARGET __idf_${_family})
      target_link_libraries(__idf_${_family} INTERFACE __idf_${SBB_MICRO})
    endif()
  endforeach()
else()
  # PC build: every module is a static (or INTERFACE) library.
  project(backbone C)
  set(CMAKE_C_STANDARD 11)
  set(CMAKE_C_STANDARD_REQUIRED ON)
  set(CMAKE_C_EXTENSIONS OFF)
  add_compile_options(-Wall -Wextra)
  enable_testing()

  foreach(_group app middleware hal lib)
    file(GLOB _dirs LIST_DIRECTORIES true "${CMAKE_CURRENT_LIST_DIR}/${_group}/*")
    list(SORT _dirs)
    foreach(_dir ${_dirs})
      if(IS_DIRECTORY "${_dir}" AND EXISTS "${_dir}/CMakeLists.txt")
        add_subdirectory("${_dir}")
      endif()
    endforeach()
  endforeach()
  add_subdirectory(bsp/${SBB_BOARD})
  add_subdirectory(platform/sim)
  add_subdirectory(test)
endif()

