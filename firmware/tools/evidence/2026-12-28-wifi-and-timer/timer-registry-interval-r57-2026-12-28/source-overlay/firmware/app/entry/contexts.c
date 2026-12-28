/**
 * @file contexts.c
 * @brief The five execution contexts: one round function each.
 *
 * Backlog: CTX-01, BUS-04 (interrupt dispatch), BUS-05 (quality check).
 * Manual 11 "contesti_esecuzione" section "I contesti"
 * (D83: trust groups and priorities, D85: runtime commands at turn end).
 * Each round waits for ONE item on its queue (or the timer) and then calls
 * the <module>_round functions of the blocks that live in the context, in
 * the order of the manual table. The module calls are added by the tickets
 * that create the modules (marked TODO with the ticket id).
 */
#include "contexts.h"
#include "health_supervisor.h"
#include "hal_pin.h"
#include "hal_analog.h"
#include "hal_pwm_capture.h"
#include <stdatomic.h>
#include "mode_manager.h"
#include "firmware_update.h"
#include "settings.h"
#include "diagnostics.h"
#include "system_tables.h"

#include "error_codes.h"
#include "hal_comm.h"
#include "hal_radio.h"
#include "hal_system.h"
#include "internal_bus.h"
#include "scheduler.h"
#include "runtime_services.h"
#include "interpreter.h"
#include "debug_control.h"
#include "can_bridge.h"
#include "topology_discovery.h"
#include "flow_channel.h"
#include "program_manager.h"
#include "power.h"
#include "safety_supervisor.h"
#include "row_manager.h"
#include "led_manager.h"
#include "io_access.h"
#include "device_registry.h"
#include "meter.h"
#include "generator.h"
#include "system_tables.h"

HalQueue *queue_safety;
HalQueue *queue_runtime;
HalQueue *queue_comm;
HalQueue *queue_can;
HalQueue *queue_system;

/* Wait time of each round (us). safety and system are paced by their timer
 * (10 ms / 10 ms): they wait a little longer than one period. */
#define WAIT_SAFETY_US 20000u
#define WAIT_COMM_US 10000u
#define WAIT_CAN_US 1000u
#define WAIT_SYSTEM_US 20000u

/* Stack sizes: 8 KB, runtime 16 KB (manual "contesti_esecuzione"). */
#define STACK_BYTES 8192u
#define STACK_RUNTIME_BYTES 16384u

/* operation_id with bit 15 set: bits 8-14 = OwnerId of the block that
 * started the operation; otherwise it belongs to the scheduler. */
#define OPERATION_OWNER_FLAG 0x8000u

/* Only Safety publishes the completion. System never waits on its locks. */
static atomic_uchar shutdown_requested;
static atomic_uchar shutdown_done;
static atomic_uint shutdown_result;
static uint8_t safety_stopping;
static uint8_t runtime_stopping;
/* Runtime-owned scheduling hint, invalidated by every received event/error. */
static uint8_t runtime_idle_cached;
static uint64_t health_checked_at;

static void topologyFatal(ErrorCode error)
{
    (void)health_supervisor_force_restart(error, PART_COMM);
}

static ErrorCode shutdownBegin(void)
{
    ErrorCode err = hal_safety_output_inhibit();
    ErrorCode stopped = hal_pwm_stop((PinRef){1, SIGNAL_GEN_PWM});
    if (err == ERR_OK && stopped != ERR_OK)
    {
        err = stopped;
    }
    stopped = hal_analog_write(SIGNAL_GEN_PWM, 0);
    if (err == ERR_OK && stopped != ERR_OK)
    {
        err = stopped;
    }

    for (unsigned row = 0; row < 16; ++row)
    {
        stopped = hal_pin_mode(row, PIN_INPUT);
        if (err == ERR_OK && stopped != ERR_OK)
        {
            err = stopped;
        }
    }
    atomic_store_explicit(&shutdown_requested, 1, memory_order_release);
    HalCompletion wake = {HAL_OPERATION_WAKE, ERR_OK, 0};
    (void)hal_queue_send(queue_safety, &wake);
    (void)hal_queue_send(queue_runtime, &wake);
    return err;
}

static ErrorCode shutdownPoll(void)
{
    if (!atomic_load_explicit(&shutdown_done, memory_order_acquire))
    {
        return HAL_BUSY;
    }
    ErrorCode err = (ErrorCode)atomic_load_explicit(&shutdown_result, memory_order_relaxed);

    for (unsigned row = 0; row < 16; ++row)
    {
        ErrorCode input = hal_pin_mode(row, PIN_INPUT);
        if (err == ERR_OK)
        {
            err = input;
        }
    }
    return err;
}
#if defined(SBB_DIAG_CPU_PROFILE) && SBB_DIAG_CPU_PROFILE
/* Written and reported only by Safety; loops = sum of the four outcomes. */
static struct
{
    uint64_t last;
    uint32_t sequence;
    uint32_t timers;
    uint32_t power;
    uint32_t other;
    uint32_t timeouts;
} safetyProfile;

static void safetyProfileReport(void)
{
    uint64_t now = hal_time_us();
    uint64_t span = now - safetyProfile.last;
    if (span < 2000000u)
    {
        return;
    }
    safetyProfile.sequence = (safetyProfile.sequence + 1u) & 0x0fffffffu;
    int32_t selectedArg1;
    if (span <= INT32_MAX)
    {
        selectedArg1 = (int32_t)span;
    }
    else
    {
        selectedArg1 = 0;
    }
    diagnostics_log(LOG_INFO,
                    LOG_SOURCE_SAFETY_SUPERVISOR,
                    LOG_MSG_CPU_PROFILE_WINDOW,
                    (int32_t)(safetyProfile.sequence * 4u),
                    selectedArg1);
    if (span > INT32_MAX || safetyProfile.timers > INT32_MAX || safetyProfile.power > INT32_MAX ||
        safetyProfile.other > INT32_MAX || safetyProfile.timeouts > INT32_MAX)
    {
        diagnostics_log(
            LOG_INFO, LOG_SOURCE_SAFETY_SUPERVISOR, LOG_MSG_CPU_PROFILE_OVERFLOW, HAL_IO, 0);
    }
    else
    {
        diagnostics_log(LOG_INFO,
                        LOG_SOURCE_SAFETY_SUPERVISOR,
                        LOG_MSG_CPU_PROFILE_SAFETY_EVENTS,
                        (int32_t)safetyProfile.timers,
                        (int32_t)safetyProfile.power);
        diagnostics_log(LOG_INFO,
                        LOG_SOURCE_SAFETY_SUPERVISOR,
                        LOG_MSG_CPU_PROFILE_SAFETY_OTHER,
                        (int32_t)safetyProfile.other,
                        (int32_t)safetyProfile.timeouts);
    }
    safetyProfile.last = now;
    safetyProfile.timers = safetyProfile.power = safetyProfile.other = safetyProfile.timeouts = 0;
}
#endif
/* Backlog: CTX-01. safety: power (V/I), safety_supervisor, internal I2C. */
static void roundSafety(void)
{
    health_supervisor_heartbeat(PART_SAFETY);
    if (atomic_load_explicit(&shutdown_requested, memory_order_acquire) && !safety_stopping)
    {
        (void)safety_supervisor_shutdown_begin();
        safety_stopping = 1;
    }
    HalCompletion item;
    if (hal_queue_receive(queue_safety, &item, WAIT_SAFETY_US) != ERR_OK)
    {
#if defined(SBB_DIAG_CPU_PROFILE) && SBB_DIAG_CPU_PROFILE
        ++safetyProfile.timeouts;
        safetyProfileReport();
#endif
        return;
    }
#if defined(SBB_DIAG_CPU_PROFILE) && SBB_DIAG_CPU_PROFILE
    if (item.operation_id == HAL_OPERATION_TIMER)
    {
        ++safetyProfile.timers;
    }
    else if ((item.operation_id & OPERATION_OWNER_FLAG) &&
             ((item.operation_id >> 8) & 0x7f) == LOG_SOURCE_POWER)
    {
        ++safetyProfile.power;
    }
    else
    {
        ++safetyProfile.other;
    }
#endif
    safety_supervisor_on_completion(&item);
    power_on_completion(&item);
    power_round();
    (void)safety_supervisor_round();
#if defined(SBB_DIAG_CPU_PROFILE) && SBB_DIAG_CPU_PROFILE
    if (item.operation_id == HAL_OPERATION_TIMER)
    {
        safetyProfileReport();
    }
#endif
    if (safety_stopping && !atomic_load_explicit(&shutdown_done, memory_order_relaxed))
    {
        ErrorCode err = safety_supervisor_shutdown_poll();
        if (err != HAL_BUSY)
        {
            atomic_store_explicit(&shutdown_result, err, memory_order_relaxed);
            atomic_store_explicit(&shutdown_done, 1, memory_order_release);
        }
    }
}

/* Backlog: CTX-01. Route a completion notice to its owner. */
static void routeCompletion(const HalCompletion *item)
{
    if (item->operation_id == HAL_OPERATION_TIMER || item->operation_id == HAL_OPERATION_WAKE)
    {
        return; /* only a wake-up */
    }
    if ((item->operation_id & OPERATION_OWNER_FLAG) == 0)
    {
        (void)scheduler_operation_done(item->operation_id, item->status, item->length);
        return;
    }
    if (((item->operation_id >> 8) & 0x7F) == LOG_SOURCE_METER)
    {
        meter_capture_on_completion(item);
        return;
    }
    if (((item->operation_id >> 8) & 0x7F) == LOG_SOURCE_ROW_MANAGER)
    {
        (void)row_manager_on_completion(item);
        return;
    }
    /* TODO(later): owner = (item->operation_id >> 8) & 0x7F,
     * call the <module>_operation_done of that OwnerId. */
}

/* Backlog: CTX-01. runtime: interrupt dispatcher, scheduler, interpreter,
 * io_access, device_registry, row_manager, meter, generator, debug_control,
 * program_manager commands (D85). */
/* DEV-04: Entry binds middleware peers without a registry/discovery cycle. */
static ErrorCode remotePeer(uint64_t uid, uint8_t node, DeviceRemotePeer *peer)
{
    return topology_discovery_peer(uid, node, &peer->board, &peer->node, &peer->lifetime);
}
#if defined(SBB_DIAG_RX_COMPARE) && SBB_DIAG_RX_COMPARE
/* Runtime-owned and diagnostic-only: no new task, lock or scheduler policy. */
static struct
{
    uint64_t last;
    uint32_t rounds;
} runtimeProfile;

static void runtimeProfileReport(void)
{
    ++runtimeProfile.rounds;
    if ((runtimeProfile.rounds & 127u) != 0)
    {
        return;
    }
    uint64_t now = hal_time_us();
    if (!runtimeProfile.last)
    {
        runtimeProfile.last = now;
        runtimeProfile.rounds = 0;
        return;
    }
    uint64_t span = now - runtimeProfile.last;
    if (span < 2000000u)
    {
        return;
    }
    int32_t selectedArg0;
    if (runtimeProfile.rounds <= INT32_MAX)
    {
        selectedArg0 = (int32_t)runtimeProfile.rounds;
    }
    else
    {
        selectedArg0 = 0;
    }
    int32_t selectedArg12;
    if (span <= INT32_MAX)
    {
        selectedArg12 = (int32_t)span;
    }
    else
    {
        selectedArg12 = 0;
    }
    diagnostics_log(LOG_INFO,
                    LOG_SOURCE_SCHEDULER,
                    LOG_MSG_RUNTIME_PROFILE_ROUNDS,
                    selectedArg0,
                    selectedArg12);
    runtimeProfile.last = now;
    runtimeProfile.rounds = 0;
}
#endif
#if defined(SBB_DIAG_RUNTIME_PROFILE) && SBB_DIAG_RUNTIME_PROFILE
/* Only Runtime writes this observer; never retains an application lock. */
static struct
{
    uint64_t last;
    uint32_t wall[12];
    uint32_t rounds;
    uint32_t samples;
    uint32_t sequence;
    uint32_t requested;
    uint32_t wakes;
    uint8_t enabled;
} runtimeTiming;

_Static_assert(sizeof runtimeTiming <= 80, "bounded temporary Runtime timing state");

static uint8_t runtimeTimingBegin(uint64_t *at)
{
    uint8_t sample = (runtimeTiming.rounds++ & 15u) == 0;
    if (sample)
    {
        LogLevel level;
        uint8_t enabled = diagnostics_profile_level(LOG_SOURCE_DEVICE_REGISTRY, &level) == ERR_OK &&
                          level >= LOG_INFO;
        if (enabled != runtimeTiming.enabled)
        {
            runtimeTiming.enabled = enabled;
            runtimeTiming.last = 0;
            runtimeTiming.samples = 0;
            runtimeTiming.requested = runtimeTiming.wakes = 0;

            for (unsigned i = 0; i < 12; i++)
            {
                runtimeTiming.wall[i] = 0;
            }
            if (enabled)
            {
                runtimeTiming.rounds = 1;
            }
        }
        sample = enabled;
    }
    if (sample)
    {
        *at = hal_time_us();
        if (!runtimeTiming.last)
        {
            runtimeTiming.last = *at;
        }
    }
    return sample;
}

static void runtimeTimingMark(unsigned phase, uint64_t *at)
{
    uint64_t now = hal_time_us();
    uint64_t delta = now - *at;
    *at = now;
    if (delta > UINT32_MAX - runtimeTiming.wall[phase])
    {
        runtimeTiming.wall[phase] = UINT32_MAX;
    }
    else
    {
        runtimeTiming.wall[phase] += (uint32_t)delta;
    }
}

static void runtimeTimingReport(uint64_t now)
{
    uint64_t span = now - runtimeTiming.last;
    if (span < 2000000u)
    {
        return;
    }
    uint8_t valid = span <= INT32_MAX && runtimeTiming.rounds <= INT32_MAX &&
                    runtimeTiming.samples <= INT32_MAX && runtimeTiming.requested <= INT32_MAX &&
                    runtimeTiming.wakes <= INT32_MAX;

    for (unsigned i = 0; i < 12; i++)
    {
        if (runtimeTiming.wall[i] > INT32_MAX)
        {
            valid = 0;
        }
    }
    runtimeTiming.sequence = (runtimeTiming.sequence + 1u) & 0x07ffffffu;
    int32_t selectedArg13;
    if (valid)
    {
        selectedArg13 = (int32_t)span;
    }
    else
    {
        selectedArg13 = 0;
    }
    diagnostics_log(LOG_INFO,
                    LOG_SOURCE_DEVICE_REGISTRY,
                    LOG_MSG_RUNTIME_PHASE_WINDOW,
                    (int32_t)runtimeTiming.sequence,
                    selectedArg13);
    diagnostics_log(LOG_INFO,
                    LOG_SOURCE_DEVICE_REGISTRY,
                    LOG_MSG_RUNTIME_PHASE_RATE,
                    (int32_t)runtimeTiming.sequence,
                    16);
    int32_t selectedArg02;
    if (valid)
    {
        selectedArg02 = (int32_t)runtimeTiming.rounds;
    }
    else
    {
        selectedArg02 = -1;
    }
    int32_t selectedArg122;
    if (valid)
    {
        selectedArg122 = (int32_t)runtimeTiming.samples;
    }
    else
    {
        selectedArg122 = -1;
    }
    diagnostics_log(LOG_INFO,
                    LOG_SOURCE_DEVICE_REGISTRY,
                    LOG_MSG_RUNTIME_PHASE_COUNTS,
                    selectedArg02,
                    selectedArg122);
    int32_t selectedArg14;
    if (valid)
    {
        selectedArg14 = (int32_t)runtimeTiming.requested;
    }
    else
    {
        selectedArg14 = -1;
    }
    diagnostics_log(LOG_INFO,
                    LOG_SOURCE_DEVICE_REGISTRY,
                    LOG_MSG_RUNTIME_PHASE_WAIT,
                    (int32_t)runtimeTiming.sequence,
                    selectedArg14);
    int32_t selectedArg15;
    if (valid)
    {
        selectedArg15 = (int32_t)runtimeTiming.wakes;
    }
    else
    {
        selectedArg15 = -1;
    }
    diagnostics_log(LOG_INFO,
                    LOG_SOURCE_DEVICE_REGISTRY,
                    LOG_MSG_RUNTIME_PHASE_WAKES,
                    (int32_t)runtimeTiming.sequence,
                    selectedArg15);

    for (unsigned i = 0; i < 12; i++)
    {
        int32_t selectedArg16;
        if (valid)
        {
            selectedArg16 = (int32_t)runtimeTiming.wall[i];
        }
        else
        {
            selectedArg16 = -1;
        }
        diagnostics_log(LOG_INFO,
                        LOG_SOURCE_DEVICE_REGISTRY,
                        LOG_MSG_RUNTIME_PHASE_WALL,
                        (int32_t)(runtimeTiming.sequence * 16u + i),
                        selectedArg16);
        runtimeTiming.wall[i] = 0;
    }
    runtimeTiming.last = now;
    runtimeTiming.rounds = runtimeTiming.samples = runtimeTiming.requested = runtimeTiming.wakes =
        0;
}
#endif
/* Runtime-only: no service lock is retained while consulting the next owner. */
static uint8_t runtimeServicesIdle(void)
{
    uint8_t count = 0;
    if (atomic_load_explicit(&shutdown_requested, memory_order_acquire) ||
        interpreter_count(&count) != ERR_OK || count)
    {
        return 0;
    }
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
#if defined(SBB_EXPERIMENT_R2_REGISTRY_WORKER) && SBB_EXPERIMENT_R2_REGISTRY_WORKER
    if (!runtime_services_telemetry_idle())
    {
        return 0;
    }
#else
    if (!runtime_services_worker_idle())
    {
        return 0;
    }
#endif
#endif
    return program_manager_runtime_idle() && device_registry_runtime_idle() &&
           row_manager_runtime_idle() && meter_runtime_idle() && io_access_runtime_idle() &&
           generator_quiescent() == ERR_OK && debug_control_runtime_idle();
}
#if defined(SBB_DIAG_RUNTIME_IDLE_WAIT_COMPARE) && SBB_DIAG_RUNTIME_IDLE_WAIT_COMPARE
/* Bench only. This is not a production next-deadline policy. Runtime owns all fields. */
static struct
{
    uint64_t last;
    uint32_t rounds;
    uint32_t extended;
    uint32_t timeouts;
    uint32_t wakes;
    uint32_t timers;
    uint32_t notices;
    uint32_t owners;
    uint32_t other;
    uint32_t errors;
    uint32_t validations;
    uint32_t reuses;
    uint8_t enabled;
    uint8_t armed;
} runtimeIdleWait;

_Static_assert(sizeof runtimeIdleWait <= 64, "bounded temporary idle wait observer");

static uint32_t runtimeIdleWaitBegin(uint32_t wait, uint8_t quiet)
{
    if ((runtimeIdleWait.rounds & 63u) == 0)
    {
        LogLevel level;
        uint8_t observed = diagnostics_profile_level(LOG_SOURCE_INTERNAL_BUS, &level) == ERR_OK;
        if (observed && level < LOG_INFO)
        {
            runtimeIdleWait.armed = 1;
        }
        uint8_t enabled = runtimeIdleWait.armed && observed && level >= LOG_INFO;
        if (enabled != runtimeIdleWait.enabled)
        {
            uint8_t armed = runtimeIdleWait.armed;
            runtimeIdleWait = (__typeof__(runtimeIdleWait)){0};
            runtimeIdleWait.enabled = enabled;
            runtimeIdleWait.armed = armed;
        }
    }
    if (!runtimeIdleWait.last)
    {
        runtimeIdleWait.last = hal_time_us();
    }
    ++runtimeIdleWait.rounds;
    if (runtimeIdleWait.enabled && quiet)
    {
        ++runtimeIdleWait.extended;
        ++runtimeIdleWait.reuses;
        return 2000u;
    }
    return wait;
}

static void runtimeIdleWaitEnd(ErrorCode result, const HalCompletion *item)
{
    if (result == HAL_TIMEOUT)
    {
        ++runtimeIdleWait.timeouts;
    }
    else if (result != ERR_OK)
    {
        ++runtimeIdleWait.errors;
    }
    else
    {
        ++runtimeIdleWait.wakes;
        if (item->operation_id == HAL_OPERATION_TIMER)
        {
            ++runtimeIdleWait.timers;
        }
        else if (item->operation_id == HAL_OPERATION_WAKE)
        {
            ++runtimeIdleWait.notices;
        }
        else if (item->operation_id & OPERATION_OWNER_FLAG)
        {
            ++runtimeIdleWait.owners;
        }
        else
        {
            ++runtimeIdleWait.other;
        }
    }
    if ((runtimeIdleWait.rounds & 127u) != 0)
    {
        return;
    }
    uint64_t now = hal_time_us();
    if (now - runtimeIdleWait.last < 2000000u)
    {
        return;
    }
    uint8_t valid = !runtimeIdleWait.errors && runtimeIdleWait.rounds <= INT32_MAX;
    int32_t selectedArg17;
    if (valid)
    {
        selectedArg17 = (int32_t)runtimeIdleWait.extended;
    }
    else
    {
        selectedArg17 = -1;
    }
    diagnostics_log(LOG_INFO,
                    LOG_SOURCE_SCHEDULER,
                    LOG_MSG_RUNTIME_IDLE_WAIT_PATH,
                    runtimeIdleWait.enabled,
                    selectedArg17);
    int32_t selectedArg03;
    if (valid)
    {
        selectedArg03 = (int32_t)runtimeIdleWait.timeouts;
    }
    else
    {
        selectedArg03 = -1;
    }
    int32_t selectedArg123;
    if (valid)
    {
        selectedArg123 = (int32_t)runtimeIdleWait.wakes;
    }
    else
    {
        selectedArg123 = -1;
    }
    diagnostics_log(
        LOG_INFO, LOG_SOURCE_SCHEDULER, LOG_MSG_RUNTIME_WAKE_COUNTS, selectedArg03, selectedArg123);
    int32_t selectedArg04;
    if (valid)
    {
        selectedArg04 = (int32_t)runtimeIdleWait.timers;
    }
    else
    {
        selectedArg04 = -1;
    }
    int32_t selectedArg124;
    if (valid)
    {
        selectedArg124 = (int32_t)runtimeIdleWait.notices;
    }
    else
    {
        selectedArg124 = -1;
    }
    diagnostics_log(LOG_INFO,
                    LOG_SOURCE_SCHEDULER,
                    LOG_MSG_RUNTIME_WAKE_NOTICES,
                    selectedArg04,
                    selectedArg124);
    int32_t selectedArg05;
    if (valid)
    {
        selectedArg05 = (int32_t)runtimeIdleWait.owners;
    }
    else
    {
        selectedArg05 = -1;
    }
    int32_t selectedArg125;
    if (valid)
    {
        selectedArg125 = (int32_t)runtimeIdleWait.other;
    }
    else
    {
        selectedArg125 = -1;
    }
    diagnostics_log(LOG_INFO,
                    LOG_SOURCE_SCHEDULER,
                    LOG_MSG_RUNTIME_WAKE_OPERATIONS,
                    selectedArg05,
                    selectedArg125);
    int32_t selectedArg06;
    if (valid)
    {
        selectedArg06 = (int32_t)runtimeIdleWait.validations;
    }
    else
    {
        selectedArg06 = -1;
    }
    int32_t selectedArg126;
    if (valid)
    {
        selectedArg126 = (int32_t)runtimeIdleWait.reuses;
    }
    else
    {
        selectedArg126 = -1;
    }
    diagnostics_log(LOG_INFO,
                    LOG_SOURCE_SCHEDULER,
                    LOG_MSG_RUNTIME_IDLE_HINT_COUNTS,
                    selectedArg06,
                    selectedArg126);
    uint8_t enabled = runtimeIdleWait.enabled;
    uint8_t armed = runtimeIdleWait.armed;
    runtimeIdleWait = (__typeof__(runtimeIdleWait)){0};
    runtimeIdleWait.enabled = enabled;
    runtimeIdleWait.armed = armed;
    runtimeIdleWait.last = now;
}
#endif
#if defined(SBB_DIAG_NATIVE_TIMER_PHASE) && SBB_DIAG_NATIVE_TIMER_PHASE
#undef NATIVE_TIMER_MARK
/* Entry-only Flash markers retain the service before a checkpoint. */
#define NATIVE_TIMER_MARK(phase)                                                                   \
    do                                                                                             \
    {                                                                                              \
        if ((phase) != 13u)                                                                        \
        {                                                                                          \
            sbb_native_timer_state.currentPhase = (phase);                                         \
        }                                                                                          \
    } while (0)
#endif

#if defined(SBB_EXPERIMENT_DEADLINE_TIMER) && SBB_EXPERIMENT_DEADLINE_TIMER
#if defined(SBB_EXPERIMENT_DEADLINE_BURST_BUDGET) && SBB_EXPERIMENT_DEADLINE_BURST_BUDGET
#define runtime_deadline_checkpoint() deadline_checkpoint(&deadline_credits)
static void deadline_checkpoint(uint8_t *credits)
#else
#define runtime_deadline_checkpoint() deadline_checkpoint()
static void deadline_checkpoint(void)
#endif
{
#if defined(SBB_DIAG_DEADLINE_TRACE) && SBB_DIAG_DEADLINE_TRACE
    hal_deadline_trace_phase(13);
#endif
#if defined(SBB_DIAG_TIMER_RESIDUAL_MINI) && SBB_DIAG_TIMER_RESIDUAL_MINI
    hal_timer_mini_phase(13);
#endif
    NATIVE_TIMER_MARK(13);
#if defined(SBB_DIAG_R2_CAUSAL_TIMING) && SBB_DIAG_R2_CAUSAL_TIMING
    hal_causal_phase(13);
#endif
    if (atomic_load_explicit(&shutdown_requested, memory_order_acquire))
    {
        return;
    }
#if defined(SBB_EXPERIMENT_DEADLINE_BURST_BUDGET) && SBB_EXPERIMENT_DEADLINE_BURST_BUDGET
    ErrorCode err = scheduler_deadline_checkpoint_budget(credits);
#elif defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
    ErrorCode err = scheduler_executor_checkpoint();
#else
    ErrorCode err = scheduler_deadline_checkpoint();
#endif
#if defined(SBB_DIAG_NATIVE_TIMER_PHASE) && SBB_DIAG_NATIVE_TIMER_PHASE
    {
        uint32_t pollBegin = (uint32_t)hal_time_us();
        scheduler_native_timer_poll();
        sbb_native_timer_state.pollBegin = pollBegin;
        sbb_native_timer_state.pollEnd = (uint32_t)hal_time_us();
    }
#endif
    if (err != ERR_OK)
    {
        diagnostics_log(LOG_ERROR, LOG_SOURCE_SCHEDULER, err, 0, 0);
        (void)shutdownBegin();
        (void)scheduler_stop_all();
    }
}
#endif
#if defined(SBB_DIAG_R2_CAUSAL_TIMING) && SBB_DIAG_R2_CAUSAL_TIMING
/* Frozen aggregate report, emitted only AFTER explicit OFF, outside timing. */
static void causalReport(void)
{
    const volatile HalCausalTiming *t = &sbb_causal_timing;
#define CLOG(code, a, b) diagnostics_log(LOG_WARNING, 7, (code), (int32_t)(a), (int32_t)(b))
    CLOG(0xCE00, t->count, t->invalid);
    CLOG(0xCE01, t->matched, t->no_irq);
    CLOG(0xCE02, t->receive_span, t->without_receive_span);
    CLOG(0xCE03, t->total_us, t->max_us);
    CLOG(0xCE04, t->min_us, t->canceled);
    CLOG(0xCE05, t->stage_us[0], t->stage_us[1]);
    CLOG(0xCE06, t->stage_us[2], t->stage_us[3]);
    CLOG(0xCE07, t->stage_max_us[0], t->stage_max_us[1]);
    CLOG(0xCE08, t->stage_max_us[2], t->stage_max_us[3]);
    CLOG(0xCE09, t->receive_us[0], t->receive_us[1]);
    CLOG(0xCE0A, t->phase_mismatch, t->irq_rejected);

    for (unsigned i = 0; i < 7; ++i)
    {
        CLOG(0xCE10 + i, t->phase_us[2 * i], t->phase_us[2 * i + 1]);
    }
    CLOG(0xCE1E, t->mode, 0);
    CLOG(0xCE20, t->ready_parts_count, t->poll_parts_count);
    CLOG(0xCE21, t->ready_parts_us[0], t->ready_parts_us[1]);
    CLOG(0xCE22, t->ready_parts_us[2], t->ready_parts_us[3]);
    CLOG(0xCE23, t->poll_parts_us[0], t->poll_parts_us[1]);
    CLOG(0xCE1F, t->version, t->applied_request);
#undef CLOG
}
#endif
#if defined(SBB_DIAG_NATIVE_TIMER_PHASE) && SBB_DIAG_NATIVE_TIMER_PHASE
static uint32_t nativeTimerReportIndex;

static void nativeTimerReportRound(void)
{
    if (nativeTimerReportIndex >= HAL_NATIVE_TIMER_REPORT_WORDS)
    {
        return;
    }
    LogLevel level;
    if (diagnostics_profile_level(LOG_SOURCE_SCHEDULER, &level) != ERR_OK || level < LOG_INFO)
    {
        return;
    }
    uint32_t word;
    if (hal_native_timer_report_word(nativeTimerReportIndex, &word))
    {
        /* One frozen word per round; no report logging while the VM runs. */
        diagnostics_log(
            LOG_INFO, LOG_SOURCE_SCHEDULER, 0xCE71, (int32_t)nativeTimerReportIndex, (int32_t)word);
        ++nativeTimerReportIndex;
    }
}
#endif

/* Keep VM mutations in this context. Consume completions before admitting
 * timed work; checkpoints between service steps bound latency without
 * dropping the normal service rounds. */
static void roundRuntime(void)
{
#if defined(SBB_DIAG_NATIVE_TIMER_PHASE) && SBB_DIAG_NATIVE_TIMER_PHASE
    if (sbb_native_timer_state.enabled)
    {
        nativeTimerReportIndex = 0;
    }
    else
    {
        nativeTimerReportRound();
    }
#endif
#if defined(SBB_DIAG_MINI_PREFIX) && SBB_DIAG_MINI_PREFIX
    hal_timer_mini_prefix(0);
#endif
    HalCompletion item;
#if defined(SBB_DIAG_R2_CAUSAL_TIMING) && SBB_DIAG_R2_CAUSAL_TIMING
    if (hal_causal_poll())
    {
        causalReport();
    }
    hal_causal_phase(12);
#endif
#if defined(SBB_EXPERIMENT_DEADLINE_BURST_BUDGET) && SBB_EXPERIMENT_DEADLINE_BURST_BUDGET
    uint8_t deadline_credits = SCHEDULER_DEADLINE_PASS_CREDITS;
#endif
#if defined(SBB_DIAG_DEADLINE_TRACE) && SBB_DIAG_DEADLINE_TRACE
    hal_deadline_trace_poll();
    hal_deadline_trace_phase(12);
#endif
#if defined(SBB_DIAG_TIMER_RESIDUAL_MINI) && SBB_DIAG_TIMER_RESIDUAL_MINI
    hal_timer_mini_phase(12);
#endif
    NATIVE_TIMER_MARK(12);
    health_supervisor_heartbeat(PART_RUNTIME);
#if defined(SBB_DIAG_MINI_PREFIX) && SBB_DIAG_MINI_PREFIX
    hal_timer_mini_prefix(1);
#endif
#if defined(SBB_DIAG_RUNTIME_PROFILE) && SBB_DIAG_RUNTIME_PROFILE
    uint64_t runtimeAt = 0;
    uint8_t runtimeSample = runtimeTimingBegin(&runtimeAt);
#endif
#if defined(SBB_EXPERIMENT_DEADLINE_TIMER) && SBB_EXPERIMENT_DEADLINE_TIMER
    if (scheduler_deadline_refresh() != ERR_OK)
    {
        (void)shutdownBegin();
        (void)scheduler_stop_all();
    }
#endif
#if defined(SBB_DIAG_MINI_PREFIX) && SBB_DIAG_MINI_PREFIX
    hal_timer_mini_prefix(2);
#endif
    uint32_t runtimeWait = scheduler_wait_us();
#if defined(SBB_DIAG_MINI_PREFIX) && SBB_DIAG_MINI_PREFIX
    hal_timer_mini_prefix(3);
#endif
#if defined(SBB_EXPERIMENT_R2_CORE1_SERVICE_PREEMPT) && SBB_EXPERIMENT_R2_CORE1_SERVICE_PREEMPT
    /* Notification wait, NOT tick sleep: IRQ or completion immediately resumes
     * this sole VM owner. A ready compute loop must not starve the low worker. */
    if (!runtimeWait && runtime_services_registry_handoff())
    {
        runtimeWait = 1000u;
    }
#endif
    if (runtimeWait != 1000u || atomic_load_explicit(&shutdown_requested, memory_order_acquire))
    {
        runtime_idle_cached = 0;
    }
#if defined(SBB_DIAG_RUNTIME_IDLE_WAIT_COMPARE) && SBB_DIAG_RUNTIME_IDLE_WAIT_COMPARE
    runtimeWait = runtimeIdleWaitBegin(runtimeWait, runtime_idle_cached);
    uint8_t idleAllowed = runtimeIdleWait.enabled;
    if (!idleAllowed)
    {
        runtime_idle_cached = 0;
    }
#else
    uint8_t idleAllowed = 1;
    if (runtime_idle_cached)
    {
        runtimeWait = 2000u;
    }
#endif
#if defined(SBB_DIAG_RUNTIME_PROFILE) && SBB_DIAG_RUNTIME_PROFILE
    if (runtimeSample)
    {
        runtimeTimingMark(0, &runtimeAt);
    }
#endif
#if defined(SBB_DIAG_DEADLINE_TRACE) && SBB_DIAG_DEADLINE_TRACE
    hal_deadline_trace_phase(0);
#endif
#if defined(SBB_DIAG_TIMER_RESIDUAL_MINI) && SBB_DIAG_TIMER_RESIDUAL_MINI
    hal_timer_mini_phase(0);
#endif
    NATIVE_TIMER_MARK(0);
#if defined(SBB_DIAG_R2_CAUSAL_TIMING) && SBB_DIAG_R2_CAUSAL_TIMING
    hal_causal_phase(0);
#endif
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
    ErrorCode runtimeReceived = hal_runtime_receive(queue_runtime, &item, runtimeWait);
#else
    ErrorCode runtimeReceived = hal_queue_receive(queue_runtime, &item, runtimeWait);
#endif
#if defined(SBB_DIAG_MINI_PREFIX) && SBB_DIAG_MINI_PREFIX
    hal_timer_mini_prefix(4);
#endif
    if (runtimeReceived != HAL_TIMEOUT)
    {
        runtime_idle_cached = 0;
    }
#if defined(SBB_DIAG_RUNTIME_IDLE_WAIT_COMPARE) && SBB_DIAG_RUNTIME_IDLE_WAIT_COMPARE
    runtimeIdleWaitEnd(runtimeReceived, &item);
#endif
#if defined(SBB_DIAG_RUNTIME_PROFILE) && SBB_DIAG_RUNTIME_PROFILE
    if (runtimeSample)
    {
        runtimeTimingMark(1, &runtimeAt);
    }
#endif
#if defined(SBB_DIAG_RUNTIME_PROFILE) && SBB_DIAG_RUNTIME_PROFILE
    if (runtimeSample)
    {
        if (runtimeWait > UINT32_MAX - runtimeTiming.requested)
        {
            runtimeTiming.requested = UINT32_MAX;
        }
        else
        {
            runtimeTiming.requested += runtimeWait;
        }
        if (runtimeReceived == ERR_OK && runtimeTiming.wakes < UINT32_MAX)
        {
            ++runtimeTiming.wakes;
        }
    }
#endif
#if defined(SBB_DIAG_DEADLINE_TRACE) && SBB_DIAG_DEADLINE_TRACE
    hal_deadline_trace_phase(1);
#endif
#if defined(SBB_DIAG_TIMER_RESIDUAL_MINI) && SBB_DIAG_TIMER_RESIDUAL_MINI
    hal_timer_mini_phase(1);
#endif
    NATIVE_TIMER_MARK(1);
#if defined(SBB_DIAG_R2_CAUSAL_TIMING) && SBB_DIAG_R2_CAUSAL_TIMING
    hal_causal_phase(1);
#endif
    if (runtimeReceived == ERR_OK)
    {
        routeCompletion(&item);
    }
    uint8_t stopping = atomic_load_explicit(&shutdown_requested, memory_order_acquire);
    if (stopping && !runtime_stopping)
    {
        runtime_stopping = 1;
        (void)scheduler_stop_all();

        for (unsigned pt = 0; pt < 32; ++pt)
        {
            io_access_cancel_pt(pt);
            meter_cancel_pt(pt);
            generator_cancel_pt(pt);
        }
        device_registry_cancel_all();
        meter_capture_cancel();
        (void)row_manager_detach_all();
    }
#if defined(SBB_EXPERIMENT_VM_PUBLISH_WORKER) && SBB_EXPERIMENT_VM_PUBLISH_WORKER
    scheduler_poll_async_services();
#endif
    if (!stopping)
    {
        (void)internal_bus_dispatch_irq();
    }
#if defined(SBB_EXPERIMENT_DEADLINE_TIMER) && SBB_EXPERIMENT_DEADLINE_TIMER
    runtime_deadline_checkpoint();
#endif
#if defined(SBB_DIAG_RUNTIME_PROFILE) && SBB_DIAG_RUNTIME_PROFILE
    if (runtimeSample)
    {
        runtimeTimingMark(2, &runtimeAt);
    }
#endif
#if defined(SBB_DIAG_DEADLINE_TRACE) && SBB_DIAG_DEADLINE_TRACE
    hal_deadline_trace_phase(2);
#endif
#if defined(SBB_DIAG_TIMER_RESIDUAL_MINI) && SBB_DIAG_TIMER_RESIDUAL_MINI
    hal_timer_mini_phase(2);
#endif
    NATIVE_TIMER_MARK(2);
#if defined(SBB_DIAG_R2_CAUSAL_TIMING) && SBB_DIAG_R2_CAUSAL_TIMING
    hal_causal_phase(2);
#endif
#if defined(SBB_EXPERIMENT_R2_REGISTRY_WORKER) && SBB_EXPERIMENT_R2_REGISTRY_WORKER
    (void)runtime_services_registry_request();
#else
#if defined(SBB_DIAG_R2_CAUSAL_TIMING) && SBB_DIAG_R2_CAUSAL_TIMING
    /* Explicit diagnostic build only; never used by the functional worker. */
    if (!hal_causal_registry_excluded())
    {
#endif
#if defined(SBB_EXPERIMENT_VM_PUBLISH_WORKER) && SBB_EXPERIMENT_VM_PUBLISH_WORKER
        if (!runtime_services_publish_pending()) /* Registry callbacks may reset VM instances. */
        {
#endif
#if defined(SBB_DIAG_NATIVE_TIMER_PHASE) && SBB_DIAG_NATIVE_TIMER_PHASE
            sbb_native_timer_state.registryBegin = (uint32_t)hal_time_us();
#endif
            (void)device_registry_round();
#if defined(SBB_DIAG_NATIVE_TIMER_PHASE) && SBB_DIAG_NATIVE_TIMER_PHASE
            sbb_native_timer_state.registryEnd = (uint32_t)hal_time_us();
#endif
#if defined(SBB_EXPERIMENT_VM_PUBLISH_WORKER) && SBB_EXPERIMENT_VM_PUBLISH_WORKER
        }
#endif
#if defined(SBB_DIAG_R2_CAUSAL_TIMING) && SBB_DIAG_R2_CAUSAL_TIMING
    }
#endif
#endif
#if defined(SBB_EXPERIMENT_RUNTIME_SERVICE_BOUNDARIES) && SBB_EXPERIMENT_RUNTIME_SERVICE_BOUNDARIES
    runtime_deadline_checkpoint();
#endif
#if defined(SBB_DIAG_RUNTIME_PROFILE) && SBB_DIAG_RUNTIME_PROFILE
    if (runtimeSample)
    {
        runtimeTimingMark(3, &runtimeAt);
    }
#endif
#if defined(SBB_DIAG_DEADLINE_TRACE) && SBB_DIAG_DEADLINE_TRACE
    hal_deadline_trace_phase(3);
#endif
#if defined(SBB_DIAG_TIMER_RESIDUAL_MINI) && SBB_DIAG_TIMER_RESIDUAL_MINI
    hal_timer_mini_phase(3);
#endif
    NATIVE_TIMER_MARK(3);
#if defined(SBB_DIAG_R2_CAUSAL_TIMING) && SBB_DIAG_R2_CAUSAL_TIMING
    hal_causal_phase(3);
#endif
    if (!stopping)
    {
        (void)debug_control_round();
    }
#if defined(SBB_EXPERIMENT_RUNTIME_SERVICE_BOUNDARIES) && SBB_EXPERIMENT_RUNTIME_SERVICE_BOUNDARIES
    runtime_deadline_checkpoint();
#endif
#if defined(SBB_DIAG_RUNTIME_PROFILE) && SBB_DIAG_RUNTIME_PROFILE
    if (runtimeSample)
    {
        runtimeTimingMark(4, &runtimeAt);
    }
#endif
#if defined(SBB_DIAG_DEADLINE_TRACE) && SBB_DIAG_DEADLINE_TRACE
    hal_deadline_trace_phase(4);
#endif
#if defined(SBB_DIAG_TIMER_RESIDUAL_MINI) && SBB_DIAG_TIMER_RESIDUAL_MINI
    hal_timer_mini_phase(4);
#endif
    NATIVE_TIMER_MARK(4);
#if defined(SBB_DIAG_R2_CAUSAL_TIMING) && SBB_DIAG_R2_CAUSAL_TIMING
    hal_causal_phase(4);
#endif
    if (!stopping)
    {
        (void)scheduler_round(); /* SCH-01..04: dispatch, wake, run, commands. */
#if defined(SBB_EXPERIMENT_POST_SCHEDULER_CHECKPOINT) && SBB_EXPERIMENT_POST_SCHEDULER_CHECKPOINT
        /* Serve an alarm raised during the turn before entering Registry. */
        runtime_deadline_checkpoint();
#endif
    }
#if defined(SBB_DIAG_RUNTIME_PROFILE) && SBB_DIAG_RUNTIME_PROFILE
    if (runtimeSample)
    {
        runtimeTimingMark(5, &runtimeAt);
    }
#endif
#if defined(SBB_DIAG_DEADLINE_TRACE) && SBB_DIAG_DEADLINE_TRACE
    hal_deadline_trace_phase(2);
#endif
#if defined(SBB_DIAG_TIMER_RESIDUAL_MINI) && SBB_DIAG_TIMER_RESIDUAL_MINI
    hal_timer_mini_phase(2);
#endif
    NATIVE_TIMER_MARK(2);
#if defined(SBB_DIAG_R2_CAUSAL_TIMING) && SBB_DIAG_R2_CAUSAL_TIMING
    hal_causal_phase(2);
#endif
#if defined(SBB_EXPERIMENT_R2_REGISTRY_WORKER) && SBB_EXPERIMENT_R2_REGISTRY_WORKER
    (void)runtime_services_registry_request();
#else
#if defined(SBB_DIAG_R2_CAUSAL_TIMING) && SBB_DIAG_R2_CAUSAL_TIMING
    /* Explicit diagnostic build only; never used by the functional worker. */
    if (!hal_causal_registry_excluded())
    {
#endif
#if defined(SBB_EXPERIMENT_VM_PUBLISH_WORKER) && SBB_EXPERIMENT_VM_PUBLISH_WORKER
        if (!runtime_services_publish_pending()) /* Registry callbacks may reset VM instances. */
        {
#endif
#if defined(SBB_DIAG_NATIVE_TIMER_PHASE) && SBB_DIAG_NATIVE_TIMER_PHASE
            sbb_native_timer_state.registryBegin = (uint32_t)hal_time_us();
#endif
            (void)device_registry_round();
#if defined(SBB_DIAG_NATIVE_TIMER_PHASE) && SBB_DIAG_NATIVE_TIMER_PHASE
            sbb_native_timer_state.registryEnd = (uint32_t)hal_time_us();
#endif
#if defined(SBB_EXPERIMENT_VM_PUBLISH_WORKER) && SBB_EXPERIMENT_VM_PUBLISH_WORKER
        }
#endif
#if defined(SBB_DIAG_R2_CAUSAL_TIMING) && SBB_DIAG_R2_CAUSAL_TIMING
    }
#endif
#endif
#if defined(SBB_DIAG_RUNTIME_PROFILE) && SBB_DIAG_RUNTIME_PROFILE
    if (runtimeSample)
    {
        runtimeTimingMark(6, &runtimeAt);
    }
#endif
#if defined(SBB_EXPERIMENT_DEADLINE_TIMER) && SBB_EXPERIMENT_DEADLINE_TIMER
    runtime_deadline_checkpoint();
#endif
#if defined(SBB_DIAG_DEADLINE_TRACE) && SBB_DIAG_DEADLINE_TRACE
    hal_deadline_trace_phase(6);
#endif
#if defined(SBB_DIAG_TIMER_RESIDUAL_MINI) && SBB_DIAG_TIMER_RESIDUAL_MINI
    hal_timer_mini_phase(6);
#endif
    NATIVE_TIMER_MARK(6);
#if defined(SBB_DIAG_R2_CAUSAL_TIMING) && SBB_DIAG_R2_CAUSAL_TIMING
    hal_causal_phase(6);
#endif
    (void)io_access_round();
#if defined(SBB_DIAG_RUNTIME_PROFILE) && SBB_DIAG_RUNTIME_PROFILE
    if (runtimeSample)
    {
        runtimeTimingMark(7, &runtimeAt);
    }
#endif
#if defined(SBB_EXPERIMENT_DEADLINE_TIMER) && SBB_EXPERIMENT_DEADLINE_TIMER
    runtime_deadline_checkpoint();
#endif
#if defined(SBB_DIAG_DEADLINE_TRACE) && SBB_DIAG_DEADLINE_TRACE
    hal_deadline_trace_phase(7);
#endif
#if defined(SBB_DIAG_TIMER_RESIDUAL_MINI) && SBB_DIAG_TIMER_RESIDUAL_MINI
    hal_timer_mini_phase(7);
#endif
    NATIVE_TIMER_MARK(7);
#if defined(SBB_DIAG_R2_CAUSAL_TIMING) && SBB_DIAG_R2_CAUSAL_TIMING
    hal_causal_phase(7);
#endif
#if defined(SBB_EXPERIMENT_RUNTIME_EMPTY_WORK_GUARDS) && SBB_EXPERIMENT_RUNTIME_EMPTY_WORK_GUARDS
    if (!meter_runtime_idle())
    {
#endif
        (void)meter_round();
#if defined(SBB_EXPERIMENT_RUNTIME_EMPTY_WORK_GUARDS) && SBB_EXPERIMENT_RUNTIME_EMPTY_WORK_GUARDS
    }
#endif
#if defined(SBB_DIAG_RUNTIME_PROFILE) && SBB_DIAG_RUNTIME_PROFILE
    if (runtimeSample)
    {
        runtimeTimingMark(8, &runtimeAt);
    }
#endif
#if defined(SBB_EXPERIMENT_DEADLINE_TIMER) && SBB_EXPERIMENT_DEADLINE_TIMER
    runtime_deadline_checkpoint();
#endif
#if defined(SBB_DIAG_DEADLINE_TRACE) && SBB_DIAG_DEADLINE_TRACE
    hal_deadline_trace_phase(8);
#endif
#if defined(SBB_DIAG_TIMER_RESIDUAL_MINI) && SBB_DIAG_TIMER_RESIDUAL_MINI
    hal_timer_mini_phase(8);
#endif
    NATIVE_TIMER_MARK(8);
#if defined(SBB_DIAG_R2_CAUSAL_TIMING) && SBB_DIAG_R2_CAUSAL_TIMING
    hal_causal_phase(8);
#endif
    (void)generator_round();
#if defined(SBB_DIAG_RUNTIME_PROFILE) && SBB_DIAG_RUNTIME_PROFILE
    if (runtimeSample)
    {
        runtimeTimingMark(9, &runtimeAt);
    }
#endif
#if defined(SBB_EXPERIMENT_DEADLINE_TIMER) && SBB_EXPERIMENT_DEADLINE_TIMER
    runtime_deadline_checkpoint();
#endif
#if defined(SBB_DIAG_DEADLINE_TRACE) && SBB_DIAG_DEADLINE_TRACE
    hal_deadline_trace_phase(9);
#endif
#if defined(SBB_DIAG_TIMER_RESIDUAL_MINI) && SBB_DIAG_TIMER_RESIDUAL_MINI
    hal_timer_mini_phase(9);
#endif
    NATIVE_TIMER_MARK(9);
#if defined(SBB_DIAG_R2_CAUSAL_TIMING) && SBB_DIAG_R2_CAUSAL_TIMING
    hal_causal_phase(9);
#endif
    (void)row_manager_round();
#if defined(SBB_DIAG_RUNTIME_PROFILE) && SBB_DIAG_RUNTIME_PROFILE
    if (runtimeSample)
    {
        runtimeTimingMark(10, &runtimeAt);
    }
#endif
#if defined(SBB_EXPERIMENT_DEADLINE_TIMER) && SBB_EXPERIMENT_DEADLINE_TIMER
    runtime_deadline_checkpoint();
#endif
#if defined(SBB_DIAG_DEADLINE_TRACE) && SBB_DIAG_DEADLINE_TRACE
    hal_deadline_trace_phase(10);
#endif
#if defined(SBB_DIAG_TIMER_RESIDUAL_MINI) && SBB_DIAG_TIMER_RESIDUAL_MINI
    hal_timer_mini_phase(10);
#endif
    NATIVE_TIMER_MARK(10);
#if defined(SBB_DIAG_R2_CAUSAL_TIMING) && SBB_DIAG_R2_CAUSAL_TIMING
    hal_causal_phase(10);
#endif
    if (!stopping)
    {
        (void)program_manager_runtime_round();
    }
#if defined(SBB_DIAG_RUNTIME_PROFILE) && SBB_DIAG_RUNTIME_PROFILE
    if (runtimeSample)
    {
        runtimeTimingMark(11, &runtimeAt);
    }
#endif
#if defined(SBB_EXPERIMENT_DEADLINE_TIMER) && SBB_EXPERIMENT_DEADLINE_TIMER
    runtime_deadline_checkpoint();
#endif
#if defined(SBB_DIAG_DEADLINE_TRACE) && SBB_DIAG_DEADLINE_TRACE
    hal_deadline_trace_phase(11);
#endif
#if defined(SBB_DIAG_TIMER_RESIDUAL_MINI) && SBB_DIAG_TIMER_RESIDUAL_MINI
    hal_timer_mini_phase(11);
#endif
    NATIVE_TIMER_MARK(11);
#if defined(SBB_DIAG_R2_CAUSAL_TIMING) && SBB_DIAG_R2_CAUSAL_TIMING
    hal_causal_phase(11);
#endif
    /* No pending deadline existed when armed. Concurrent producers publish
     * then enqueue a wake; a full queue is already nonempty. No event is
     * consumed here, and all module rounds above still run on each timeout. */
    if (idleAllowed && !runtime_idle_cached && runtimeWait >= 1000u &&
        (runtimeReceived == ERR_OK || runtimeReceived == HAL_TIMEOUT))
    {
#if defined(SBB_DIAG_RUNTIME_IDLE_WAIT_COMPARE) && SBB_DIAG_RUNTIME_IDLE_WAIT_COMPARE
        ++runtimeIdleWait.validations;
#endif
        runtime_idle_cached = runtimeServicesIdle();
    }
#if defined(SBB_DIAG_RUNTIME_PROFILE) && SBB_DIAG_RUNTIME_PROFILE
    if (runtimeSample)
    {
        runtimeTimingMark(0, &runtimeAt); /* end-of-round policy, not ProgramManager work */
    }
#endif
#if defined(SBB_EXPERIMENT_VM_PUBLISH_WORKER) && SBB_EXPERIMENT_VM_PUBLISH_WORKER
    runtime_services_publish_round_end();
#endif
#if defined(SBB_DIAG_RUNTIME_PROFILE) && SBB_DIAG_RUNTIME_PROFILE
    if (runtimeSample)
    {
        ++runtimeTiming.samples;
        runtimeTimingReport(runtimeAt);
    }
#endif
#if defined(SBB_DIAG_RX_COMPARE) && SBB_DIAG_RX_COMPARE
    runtimeProfileReport();
#endif
}

/* Backlog: CTX-01. comm: flow_channel, message_codec, settings,
 * program_manager reception, firmware_update, mode_manager. */
#if defined(SBB_DIAG_COMM_PROFILE) && SBB_DIAG_COMM_PROFILE
/* Only Comm writes this observer; never retains an application lock. */
static struct
{
    uint64_t last;
    uint32_t wall[7];
    uint32_t rounds;
    uint32_t samples;
    uint32_t sequence;
    uint8_t enabled;
} commTiming;

_Static_assert(sizeof commTiming <= 56, "bounded temporary Comm timing state");

static uint8_t commTimingBegin(uint64_t *at)
{
    uint8_t sample = (commTiming.rounds++ & 15u) == 0;
    if (sample)
    {
        LogLevel level;
        uint8_t enabled =
            diagnostics_profile_level(LOG_SOURCE_SETTINGS, &level) == ERR_OK && level >= LOG_INFO;
        if (enabled != commTiming.enabled)
        {
            commTiming.enabled = enabled;
            commTiming.last = 0;
            commTiming.samples = 0;

            for (unsigned i = 0; i < 7; i++)
            {
                commTiming.wall[i] = 0;
            }
            if (enabled)
            {
                commTiming.rounds = 1;
            }
        }
        sample = enabled;
    }
    if (sample)
    {
        *at = hal_time_us();
        if (!commTiming.last)
        {
            commTiming.last = *at;
        }
    }
    return sample;
}

static void commTimingMark(unsigned phase, uint64_t *at)
{
    uint64_t now = hal_time_us();
    uint64_t delta = now - *at;
    *at = now;
    if (delta > UINT32_MAX - commTiming.wall[phase])
    {
        commTiming.wall[phase] = UINT32_MAX;
    }
    else
    {
        commTiming.wall[phase] += (uint32_t)delta;
    }
}

static void commTimingReport(uint64_t now)
{
    uint64_t span = now - commTiming.last;
    if (span < 2000000u)
    {
        return;
    }
    uint8_t valid =
        span <= INT32_MAX && commTiming.rounds <= INT32_MAX && commTiming.samples <= INT32_MAX;

    for (unsigned i = 0; i < 7; i++)
    {
        if (commTiming.wall[i] > INT32_MAX)
        {
            valid = 0;
        }
    }
    commTiming.sequence = (commTiming.sequence + 1u) & 0x07ffffffu;
    int32_t selectedArg18;
    if (valid)
    {
        selectedArg18 = (int32_t)span;
    }
    else
    {
        selectedArg18 = 0;
    }
    diagnostics_log(LOG_INFO,
                    LOG_SOURCE_SETTINGS,
                    LOG_MSG_COMM_PHASE_WINDOW,
                    (int32_t)commTiming.sequence,
                    selectedArg18);
    diagnostics_log(
        LOG_INFO, LOG_SOURCE_SETTINGS, LOG_MSG_COMM_PHASE_RATE, (int32_t)commTiming.sequence, 16);
    int32_t selectedArg07;
    if (valid)
    {
        selectedArg07 = (int32_t)commTiming.rounds;
    }
    else
    {
        selectedArg07 = -1;
    }
    int32_t selectedArg127;
    if (valid)
    {
        selectedArg127 = (int32_t)commTiming.samples;
    }
    else
    {
        selectedArg127 = -1;
    }
    diagnostics_log(
        LOG_INFO, LOG_SOURCE_SETTINGS, LOG_MSG_COMM_PHASE_COUNTS, selectedArg07, selectedArg127);

    for (unsigned i = 0; i < 7; i++)
    {
        int32_t selectedArg19;
        if (valid)
        {
            selectedArg19 = (int32_t)commTiming.wall[i];
        }
        else
        {
            selectedArg19 = -1;
        }
        diagnostics_log(LOG_INFO,
                        LOG_SOURCE_SETTINGS,
                        LOG_MSG_COMM_PHASE_WALL,
                        (int32_t)(commTiming.sequence * 8u + i),
                        selectedArg19);
        commTiming.wall[i] = 0;
    }
    commTiming.last = now;
    commTiming.rounds = commTiming.samples = 0;
}
#endif
static void roundComm(void)
{
    health_supervisor_heartbeat(PART_COMM);
    UsbEvent item;
    ErrorCode received = hal_queue_receive(queue_comm, &item, WAIT_COMM_US);
#if defined(SBB_DIAG_COMM_PROFILE) && SBB_DIAG_COMM_PROFILE
    uint64_t commAt = 0;
    uint8_t commSample = commTimingBegin(&commAt);
#endif
    if (received == ERR_OK)
    {
        (void)flow_channel_on_usb(&item);
    }
#if defined(SBB_DIAG_COMM_PROFILE) && SBB_DIAG_COMM_PROFILE
    if (commSample)
    {
        commTimingMark(0, &commAt);
    }
#endif
    (void)safety_supervisor_comm_round();
    (void)row_manager_comm_round();
#if defined(SBB_DIAG_COMM_PROFILE) && SBB_DIAG_COMM_PROFILE
    if (commSample)
    {
        commTimingMark(1, &commAt);
    }
#endif
    (void)program_manager_round();
    (void)mode_manager_round();
    (void)firmware_update_round();
#if defined(SBB_DIAG_COMM_PROFILE) && SBB_DIAG_COMM_PROFILE
    if (commSample)
    {
        commTimingMark(2, &commAt);
    }
#endif
    (void)can_bridge_comm_round();
#if defined(SBB_DIAG_COMM_PROFILE) && SBB_DIAG_COMM_PROFILE
    if (commSample)
    {
        commTimingMark(3, &commAt);
    }
#endif
    (void)topology_discovery_comm_round();
    BoardMode canMode;
    if (mode_manager_current(&canMode) == ERR_OK)
    {
        uint8_t cyphalMode;
        if (canMode == BOARD_MODE_BOOT)
        {
            cyphalMode = 1;
        }
        else
        {
            if (canMode == BOARD_MODE_UPDATING)
            {
                cyphalMode = 3;
            }
            else
            {
                if (canMode == BOARD_MODE_NORMAL)
                {
                    cyphalMode = 0;
                }
                else
                {
                    cyphalMode = 2;
                }
            }
        }
        uint8_t selectedNewHealth;
        if (canMode == BOARD_MODE_SAFE || canMode == BOARD_MODE_RECOVERY)
        {
            selectedNewHealth = 1;
        }
        else
        {
            selectedNewHealth = 0;
        }
        can_bridge_status(selectedNewHealth, cyphalMode, (uint16_t)topology_discovery_version());
    }
#if defined(SBB_DIAG_COMM_PROFILE) && SBB_DIAG_COMM_PROFILE
    if (commSample)
    {
        commTimingMark(4, &commAt);
    }
#endif
    (void)settings_comm_round();
    (void)settings_flow_round();
#if defined(SBB_DIAG_COMM_PROFILE) && SBB_DIAG_COMM_PROFILE
    if (commSample)
    {
        commTimingMark(5, &commAt);
    }
#endif
    (void)flow_channel_round(); /* COM-02..06: TX/link timeouts also when idle. */
#if defined(SBB_DIAG_COMM_PROFILE) && SBB_DIAG_COMM_PROFILE
    if (commSample)
    {
        commTimingMark(6, &commAt);
        ++commTiming.samples;
        commTimingReport(commAt);
    }
#endif
}

/* Backlog: CTX-01. can: can_bridge, topology_discovery, power budget. */
static void roundCan(void)
{
    health_supervisor_heartbeat(PART_CAN);
    CanFrame item;
    if (hal_queue_receive(queue_can, &item, WAIT_CAN_US) == ERR_OK && item.id != UINT32_MAX)
    {
        (void)can_bridge_on_frame(&item);
    }
    (void)can_bridge_round();
    (void)topology_discovery_round();
    (void)power_can_round();
}

/* Backlog: CTX-01. system: led_manager (50 Hz), health_supervisor (100 ms,
 * feeds the watchdog), diagnostics, bus quality (100 ms). */
static ErrorCode last_led_error;

static void ledError(ErrorCode error)
{
    if (error != ERR_OK && error != last_led_error)
    {
        diagnostics_log(LOG_WARNING, LOG_SOURCE_LED_MANAGER, error, 0, 0);
    }
    last_led_error = error;
}

static void roundSystem(void)
{
    HalCompletion item;
    static uint8_t ticks;
    health_supervisor_heartbeat(PART_SYSTEM);
    uint64_t now = hal_time_us();
    if (now - health_checked_at >= 100000)
    {
        health_checked_at = now;
        (void)health_supervisor_round();
    }
    if (hal_queue_receive(queue_system, &item, WAIT_SYSTEM_US) != ERR_OK)
    {
        return;
    }
    if (item.operation_id == HAL_OPERATION_TIMER && ++ticks >= 10)
    {
        ticks = 0;
        (void)internal_bus_check_quality(); /* BUS-05: every 100 ms */
    }
    ErrorCode notice = led_manager_on_completion(&item);
    if ((item.operation_id & 0x8000) && ((item.operation_id >> 8) & 0x7f) == LOG_SOURCE_LED_MANAGER)
    {
        ledError(notice);
    }
    if (item.operation_id == HAL_OPERATION_TIMER)
    {
        ErrorCode rendered = led_manager_round();
        if (rendered != ERR_OK)
        {
            ledError(rendered);
        }
    }
    /* Flow log draining runs on Comm in flow_channel_round (LOG-03). */
}

/* Backlog: CTX-01. */
static void settingsChanged(uint8_t local, const Event *event)
{
    (void)local;
    if (event->len == 4 && event->data[0] == SETTING_LOG_LEVELS && !event->data[1])
    {
        uint8_t levels[DIAGNOSTICS_LEVEL_SOURCES];
        uint16_t size;
        if (settings_read(SETTING_LOG_LEVELS, levels, sizeof levels, &size) == ERR_OK &&
            size == sizeof levels)
        {
            (void)diagnostics_set_levels(levels);
        }
    }
}

/* FW-02: creation is not execution. A trial waits for each first round to
 * return, including the Runtime and CAN workers, before confirmation. */
static uint8_t startup_seen[PART_COUNT];

static void partReady(PartId part)
{
    if (!startup_seen[part])
    {
        startup_seen[part] = 1;
        firmware_update_part_ready(part);
    }
}

static void contextSafety(void)
{
    roundSafety();
    partReady(PART_SAFETY);
}

static void contextRuntime(void)
{
    roundRuntime();
    partReady(PART_RUNTIME);
}

static void contextComm(void)
{
    roundComm();
    partReady(PART_COMM);
}

static void contextCan(void)
{
    roundCan();
    partReady(PART_CAN);
}

static void contextSystem(void)
{
    roundSystem();
    partReady(PART_SYSTEM);
}

ErrorCode contexts_start(uint8_t bootSavedProgram, ErrorCode (*prepare)(void *), void *argument)
{
    for (unsigned part = 0; part < PART_COUNT; part++)
    {
        startup_seen[part] = 0;
    }
    can_bridge_startup_reset();
#if defined(SBB_DIAG_CPU_PROFILE) && SBB_DIAG_CPU_PROFILE
    safetyProfile.last = hal_time_us();
    safetyProfile.sequence = 0;
    safetyProfile.timers = safetyProfile.power = safetyProfile.other = safetyProfile.timeouts = 0;
#endif
    last_led_error = ERR_OK;
    safety_stopping = runtime_stopping = runtime_idle_cached = 0;
    health_checked_at = 0;
    atomic_store(&shutdown_requested, 0);
    atomic_store(&shutdown_done, 0);
    atomic_store(&shutdown_result, HAL_BUSY);
    ErrorCode err = hal_queue_create(16, sizeof(HalCompletion), &queue_safety);
    if (err == ERR_OK)
    {
        err = hal_queue_create(32, sizeof(HalCompletion), &queue_runtime);
    }
    if (err == ERR_OK)
    {
        err = hal_queue_create(16, sizeof(UsbEvent), &queue_comm);
    }
    if (err == ERR_OK)
    {
        err = hal_queue_create(32, sizeof(CanFrame), &queue_can);
    }
    if (err == ERR_OK)
    {
        err = hal_queue_create(8, sizeof(HalCompletion), &queue_system);
    }
    if (err == ERR_OK)
    {
        /* BUS-04: interrupt wake notices go to the runtime round. */
        err = scheduler_init(queue_runtime);
        if (err == ERR_OK)
        {
            err = hal_irq_set_notify(queue_runtime);
        }
#if defined(SBB_EXPERIMENT_DEADLINE_TIMER) && SBB_EXPERIMENT_DEADLINE_TIMER
        if (err == ERR_OK)
        {
            err = scheduler_deadline_start(queue_runtime);
        }
#endif
    }
    if (err == ERR_OK)
    {
        err = settings_init();
    }
    if (err == ERR_OK)
    {
        err = power_init(queue_safety);
    }
    if (err == ERR_OK)
    {
        err = safety_supervisor_init(queue_safety);
    }
    if (err == ERR_OK)
    {
        err = row_manager_init();
    }
    if (err == ERR_OK)
    {
        err = row_manager_set_queue(queue_runtime);
    }
    if (err == ERR_OK)
    {
        err = io_access_init(queue_runtime);
    }
    if (err == ERR_OK)
    {
        err = led_manager_init(queue_system);
    }
    if (err == ERR_OK)
    {
        err = hal_radio_enable(0);
    }
    if (err == ERR_OK)
    {
        err = flow_channel_init(queue_comm);
    }
    if (err == ERR_OK)
    {
        err = row_manager_flow_init();
    }
    if (err == ERR_OK)
    {
        err = meter_init(queue_runtime);
    }
    if (err == ERR_OK)
    {
        err = generator_init();
    }
    if (err == ERR_OK)
    {
        err = generator_bind_queue(queue_runtime);
    }
    if (err == ERR_OK)
    {
        err = device_registry_init();
    }
    if (err == ERR_OK)
    {
        err = device_registry_bind_queue(queue_runtime);
    }
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
    if (err == ERR_OK)
    {
        err = hal_runtime_bind(queue_runtime);
    }
    if (err == ERR_OK)
    {
        err = runtime_services_init(queue_runtime);
    }
#endif
    if (err == ERR_OK)
    {
        err = program_manager_init();
    }
    if (err == ERR_OK)
    {
        err = settings_register_factory(program_manager_factory_begin,
                                        program_manager_factory_poll,
                                        program_manager_factory_finish);
    }
    if (err == ERR_OK)
    {
        err = settings_flow_init();
    }
    if (err == ERR_OK)
    {
        err = debug_control_init();
    }
    if (err == ERR_OK)
    {
        program_manager_set_reconfigure_control(debug_control_reconfigure);
    }
    ErrorCode topologyError = ERR_OK;
    if (err == ERR_OK)
    {
        err = topology_discovery_init();
    }
    if (err == ERR_OK)
    {
        power_set_quota_observer(topology_discovery_note_quota);
    }
    if (err == ERR_OK)
    {
        device_registry_bind_remote(remotePeer);
    }
    if (err == ERR_OK)
    {
        const TopologyLifecycle lifecycle = {program_manager_reconfigure_reserve,
                                             program_manager_reconfigure_cancel,
                                             program_manager_reconfigure_begin,
                                             program_manager_reconfigure_poll,
                                             program_manager_reconfigure_finish,
                                             program_manager_reconfigure_done,
                                             topologyFatal,
                                             program_manager_reconfigure_validate_devices};
        topology_discovery_bind_lifecycle(&lifecycle);
        program_manager_set_topics_ready(topology_discovery_topics_ready);
        topologyError = topology_discovery_load_saved();
    }
    uint8_t settingsSubscriber;
    if (err == ERR_OK)
    {
        err = internal_bus_add_subscriber(
            LOG_SOURCE_SYSTEM, SUBSCRIBER_SYSTEM_ACTION, settingsChanged, &settingsSubscriber);
    }
    if (err == ERR_OK)
    {
        err = internal_bus_subscribe(TOPIC_SETTINGS_CHANGED, settingsSubscriber, NULL);
    }
    if (err == ERR_OK)
    {
        err = firmware_update_init();
    }
    if (err == ERR_OK)
    {
        err = mode_manager_init();
    }
    if (err == ERR_OK)
    {
        mode_manager_set_topology_error(topologyError);
    }
    if (err == ERR_OK)
    {
        if (bootSavedProgram)
        {
            err = mode_manager_boot();
        }
        else
        {
            err = mode_manager_boot_local();
        }
    }
    BoardMode startupMode = BOARD_MODE_BOOT;
    if (err == ERR_OK)
    {
        err = mode_manager_current(&startupMode);
    }
    if (err == ERR_OK && startupMode != BOARD_MODE_RECOVERY)
    {
        err = can_bridge_init(queue_can);
    }
    if (err == ERR_OK && startupMode != BOARD_MODE_RECOVERY)
    {
        err = power_can_init(queue_can);
    }
    if (err == ERR_OK && startupMode != BOARD_MODE_RECOVERY)
    {
        err = topology_discovery_can_init();
    }
    if (err == ERR_OK && startupMode != BOARD_MODE_RECOVERY)
    {
        err = device_registry_remote_can_init();
    }
    if (err == ERR_OK && startupMode != BOARD_MODE_RECOVERY)
    {
        err = firmware_update_can_init();
    }
    if (err == ERR_OK && prepare && startupMode != BOARD_MODE_SAFE &&
        startupMode != BOARD_MODE_RECOVERY)
    {
        err = prepare(argument);
        /* Startup still owns Runtime's data until task creation. */
        if (err == ERR_OK)
        {
            err = program_manager_runtime_round();
        }
        if (err == ERR_OK)
        {
            err = mode_manager_round();
        }
    }
    if (err == ERR_OK)
    {
        err = hal_timer_start(10000, queue_safety);
    }
    if (err == ERR_OK)
    {
        err = hal_timer_start(10000, queue_system);
    }
    /* Register after the slow boot checks, before any task can arm the WDT. */
    if (err == ERR_OK)
    {
        err = health_supervisor_set_cleanup(shutdownBegin, shutdownPoll);
    }
    if (err == ERR_OK)
    {
        err = health_supervisor_register(PART_SAFETY, 50);
    }
    if (err == ERR_OK)
    {
        err = health_supervisor_register(PART_COMM, 2000);
    }
    if (err == ERR_OK)
    {
        err = health_supervisor_register(PART_SYSTEM, 1000);
    }
    if (err == ERR_OK && startupMode != BOARD_MODE_RECOVERY)
    {
        err = health_supervisor_register(PART_RUNTIME, 500);
    }
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
    if (err == ERR_OK && startupMode != BOARD_MODE_RECOVERY)
    {
        err = health_supervisor_service_register();
    }
#endif
    if (err == ERR_OK && startupMode != BOARD_MODE_RECOVERY)
    {
        err = health_supervisor_register(PART_CAN, 2000);
    }
    /* D83 plus approved DEC-SYSTEM-FAIRNESS-20261216: System shares
     * priority3 with Comm/CAN; Safety5 and I2C4 retain precedence. */
    if (err == ERR_OK)
    {
        err = hal_context_create(contextSafety, CONTEXT_SAFETY, GROUP_SYSTEM, 5, STACK_BYTES);
    }
    if (err == ERR_OK)
    {
        err = hal_context_create(contextComm, CONTEXT_COMM, GROUP_SYSTEM, 3, STACK_BYTES);
    }
    if (err == ERR_OK && startupMode != BOARD_MODE_RECOVERY)
    {
        err = hal_context_create(contextCan, CONTEXT_CAN, GROUP_SYSTEM, 3, STACK_BYTES);
    }
    if (err == ERR_OK)
    {
        err = hal_context_create(contextSystem, CONTEXT_SYSTEM, GROUP_SYSTEM, 3, STACK_BYTES);
    }
    /* Allocate the existing16KiB stack before the new4KiB worker. Runtime's
     * R2 admission remains closed until the real worker has made progress. */
    if (err == ERR_OK && startupMode != BOARD_MODE_RECOVERY)
    {
        err = hal_context_create(contextRuntime,
                                 CONTEXT_RUNTIME,
                                 GROUP_USER,
#if (defined(SBB_EXPERIMENT_R2_CORE1_SERVICE_PREEMPT) &&                                           \
     SBB_EXPERIMENT_R2_CORE1_SERVICE_PREEMPT) ||                                                   \
    (defined(SBB_EXPERIMENT_RUNTIME_PRIORITY_TWO) && SBB_EXPERIMENT_RUNTIME_PRIORITY_TWO)
                                 2,
#else
                                 1,
#endif
                                 STACK_RUNTIME_BYTES);
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
        if (err != ERR_OK)
        {
            diagnostics_log(
                LOG_ERROR, LOG_SOURCE_SYSTEM, err, CONTEXT_RUNTIME, STACK_RUNTIME_BYTES);
        }
#endif
    }
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
    if (err == ERR_OK && startupMode != BOARD_MODE_RECOVERY)
    {
        err =
            hal_context_create(runtime_services_round,
                               CONTEXT_SERVICE,
                               GROUP_SYSTEM,
#if defined(SBB_EXPERIMENT_RADIO_SERVICE_FAIRNESS) && SBB_EXPERIMENT_RADIO_SERVICE_FAIRNESS
                               3, /* Equal-priority fairness; Safety5 and I2C4 retain precedence. */
#elif defined(SBB_EXPERIMENT_R2_CORE1_SERVICE_PREEMPT) && SBB_EXPERIMENT_R2_CORE1_SERVICE_PREEMPT
                               1,
#else
                               2,
#endif
                               4096u);
        if (err != ERR_OK)
        {
            diagnostics_log(LOG_ERROR, LOG_SOURCE_SYSTEM, err, CONTEXT_SERVICE, 4096);
        }
    }
#endif
    if (err == ERR_OK)
    {
        firmware_update_startup_ready();
    }
    return err;
}
