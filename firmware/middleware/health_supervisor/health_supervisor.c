/** HLT-01: cross-core timestamp snapshots, sticky faults and bounded cleanup.
 * No NVS writes on a crash path. SYS-03 consumes the reset capsule at boot.
 */
#include <string.h>
#include <stdatomic.h>
#include "health_supervisor.h"
#include "resources_private.h"
#include "hal_platform_services.h"
#include "hal_system.h"
#include "hal_storage.h"
#include "retained_layout.h"
#include "diagnostics.h"
#include "crc32.h"
#include "system_tables.h"
#include "error_codes.h"
#define RESET_MAGIC 0x31525348u /* HSR1 */
#define CLEANUP_US 500000u
#if defined(SBB_EXPERIMENT_HEALTH_STOP_ATOMIC) && SBB_EXPERIMENT_HEALTH_STOP_ATOMIC
/* SDK disables hardware RMW atomics, so ATOMIC_INT_LOCK_FREE is only1.
 * This state uses loads/stores only. Audit the target object/ELF to require
 * direct aligned32bit accesses and no atomic helper calls; retain SDK flags. */
_Static_assert(sizeof(atomic_uint) == sizeof(uint32_t) && _Alignof(atomic_uint) >= 4,
               "Stop state requires an aligned32bit atomic word");
#endif
static struct
{
    HalLock *lock;

    struct
    {
        uint8_t registered;
        uint64_t last;
        uint64_t max;
    } parts[PART_COUNT];

    HealthCleanup begin;
    HealthCleanup poll;
    uint8_t armed;
#if defined(SBB_EXPERIMENT_HEALTH_STOP_ATOMIC) && SBB_EXPERIMENT_HEALTH_STOP_ATOMIC
    atomic_uint state; /* Authoritative sticky state, not a cached copy. */
#else
    uint8_t state;
#endif
    uint64_t deadline;
    HealthResetCause fault;
} health;
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
/* Aligned32bit owner publications. System samples at100ms; wrap subtraction
 * is bounded by the unchanged watchdog, never a torn64bit cross-core read. */
static atomic_uint runtime_stamp;
static atomic_uint service_stamp;
static uint8_t service_registered;
static uint8_t runtime_fast_heartbeat;

ErrorCode health_supervisor_service_register(void)
{
    if (!health.lock)
    {
        return HAL_INVALID_PARAM;
    }
    hal_lock(health.lock);
    ErrorCode err;
    if (health.armed || health.state || service_registered)
    {
        err = PRG_STATE_NOT_ALLOWED;
    }
    else
    {
        err = ERR_OK;
    }
    if (err == ERR_OK)
    {
        atomic_store(&service_stamp, (uint32_t)hal_time_us());
        service_registered = 1;
    }
    hal_unlock(health.lock);
    return err;
}

void health_supervisor_service_heartbeat(void)
{
    atomic_store_explicit(&service_stamp, (uint32_t)hal_time_us(), memory_order_release);
}

#include "atomic_heartbeat_private.h"

#endif
static void put(uint8_t *bytes, uint64_t value, unsigned n)
{
    for (unsigned i = 0; i < n; ++i)
    {
        bytes[i] = (uint8_t)(value >> (8 * i));
    }
}

static uint64_t get(const uint8_t *bytes, unsigned n)
{
    uint64_t value = 0;

    for (unsigned i = 0; i < n; ++i)
    {
        value |= (uint64_t)bytes[i] << (8 * i);
    }
    return value;
}

/* Caller owns health.lock, or startup has not created any context yet. */
static ErrorCode record(void)
{
    uint8_t *zone;
    uint32_t size;
    ErrorCode err = hal_retained(&zone, &size);
    if (err != ERR_OK)
    {
        return err;
    }
    if (size < RETAINED_RESET_OFFSET + RETAINED_RESET_BYTES)
    {
        return SYS_OUT_OF_MEMORY;
    }
    uint8_t bytes[RETAINED_RESET_BYTES] = {0};
    bytes[4] = 1;
    bytes[5] = (uint8_t)health.fault.part;
    bytes[6] = health.fault.isolated;
    put(bytes + 8, health.fault.cause, 2);
    put(bytes + 10, health.fault.cleanup_error, 2);
    put(bytes + 12, health.fault.time_us, 8);
    put(bytes + 28, crc32_update(0, bytes + 4, 24), 4);
    zone += RETAINED_RESET_OFFSET;
    memset(zone, 0, 4);
    atomic_thread_fence(memory_order_release);
    memcpy(zone + 4, bytes + 4, sizeof bytes - 4);
    atomic_thread_fence(memory_order_release);
    put(zone, RESET_MAGIC, 4);
    return ERR_OK;
}

ErrorCode health_supervisor_peek_reset(HealthResetCause *cause)
{
    if (!cause)
    {
        return SYS_INVALID_VALUE;
    }
    uint8_t *zone;
    uint32_t size;
    ErrorCode err = hal_retained(&zone, &size);
    if (err != ERR_OK)
    {
        return err;
    }
    if (size < RETAINED_RESET_OFFSET + RETAINED_RESET_BYTES)
    {
        return SYS_OUT_OF_MEMORY;
    }
    uint8_t bytes[RETAINED_RESET_BYTES];
    memcpy(bytes, zone + RETAINED_RESET_OFFSET, sizeof bytes);
    if (get(bytes, 4) != RESET_MAGIC || bytes[4] != 1 || bytes[5] >= PART_COUNT || bytes[6] > 1 ||
        get(bytes + 28, 4) != crc32_update(0, bytes + 4, 24))
    {
        return HAL_EMPTY;
    }
    *cause = (HealthResetCause){.cause = (ErrorCode)get(bytes + 8, 2),
                                .cleanup_error = (ErrorCode)get(bytes + 10, 2),
                                .part = (PartId)bytes[5],
                                .isolated = bytes[6],
                                .time_us = get(bytes + 12, 8)};
    return ERR_OK;
}

ErrorCode health_supervisor_clear_reset(void)
{
    uint8_t *zone;
    uint32_t size;
    ErrorCode err = hal_retained(&zone, &size);
    if (err != ERR_OK)
    {
        return err;
    }
    if (size < RETAINED_RESET_OFFSET + RETAINED_RESET_BYTES)
    {
        return SYS_OUT_OF_MEMORY;
    }
    memset(zone + RETAINED_RESET_OFFSET, 0, 4);
    return ERR_OK;
}

ErrorCode health_supervisor_clear_retained(void)
{
    if (health.lock)
    {
        hal_lock(health.lock);
    }
    ErrorCode err;
    if (health.state)
    {
        err = SYS_WATCHDOG;
    }
    else
    {
        err = ERR_OK;
    }
    if (err == ERR_OK)
    {
        err = diagnostics_retained_clear();
    }
    if (health.lock)
    {
        hal_unlock(health.lock);
    }
    return err;
}

ErrorCode health_supervisor_init(void)
{
    /* Startup only: no concurrent readers/writers exist during reinit. */
    memset(&health, 0, sizeof health);
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
    service_registered = runtime_fast_heartbeat = 0;
    atomic_init(&runtime_stamp, 0);
    atomic_init(&service_stamp, 0);
#endif
#if defined(SBB_EXPERIMENT_HEALTH_STOP_ATOMIC) && SBB_EXPERIMENT_HEALTH_STOP_ATOMIC
    atomic_init(&health.state, 0);
#endif
    ErrorCode err = hal_lock_create(&health.lock);
    if (err == ERR_OK)
    {
        err = health_resources_init();
    }
    return err;
}

ErrorCode health_supervisor_register(PartId part, uint32_t max_ms)
{
    if ((unsigned)part >= PART_COUNT || !max_ms || !health.lock)
    {
        return SYS_INVALID_VALUE;
    }
    hal_lock(health.lock);
    ErrorCode err;
    if (health.armed || health.state)
    {
        err = PRG_STATE_NOT_ALLOWED;
    }
    else
    {
        if (health.parts[part].registered)
        {
            err = SYS_INVALID_VALUE;
        }
        else
        {
            err = ERR_OK;
        }
    }
    if (err == ERR_OK)
    {
        health.parts[part].registered = 1;
        health.parts[part].max = (uint64_t)max_ms * 1000;
        health.parts[part].last = hal_time_us();
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
        if (part == PART_RUNTIME)
        {
            runtime_fast_heartbeat = health.parts[part].max <= INT32_MAX;
            atomic_store(&runtime_stamp, (uint32_t)health.parts[part].last);
        }
#endif
    }
    hal_unlock(health.lock);
    return err;
}

void health_supervisor_heartbeat(PartId part)
{
    if ((unsigned)part >= PART_COUNT || !health.lock)
    {
        return;
    }
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
    if (part == PART_RUNTIME && runtime_fast_heartbeat)
    {
        atomic_store_explicit(&runtime_stamp, (uint32_t)hal_time_us(), memory_order_release);
        return;
    }
#endif
    hal_lock(health.lock);
    if (health.parts[part].registered)
    {
        uint64_t now = hal_time_us();
        if (now >= health.parts[part].last)
        {
            health.parts[part].last = now;
        }
    }
    hal_unlock(health.lock);
}

ErrorCode health_supervisor_set_cleanup(HealthCleanup begin, HealthCleanup poll)
{
    if (!begin || !poll || !health.lock)
    {
        return SYS_INVALID_VALUE;
    }
    hal_lock(health.lock);
    ErrorCode err;
    if (health.armed || health.state)
    {
        err = PRG_STATE_NOT_ALLOWED;
    }
    else
    {
        err = ERR_OK;
    }
    if (err == ERR_OK)
    {
        health.begin = begin;
        health.poll = poll;
    }
    hal_unlock(health.lock);
    return err;
}

static ErrorCode restart(void)
{
    hal_lock(health.lock);
    ErrorCode cause = health.fault.cause;
    if (health.state == 2)
    {
        hal_unlock(health.lock);
        return cause;
    }
    health.state = 2;
    (void)record();
    hal_unlock(health.lock);
    (void)hal_restart();
    return cause; /* failed restart is covered by the unfed hardware watchdog */
}

static ErrorCode progress(void)
{
    hal_lock(health.lock);
    HealthCleanup poll = health.poll;
    uint64_t deadline = health.deadline;
    ErrorCode cause = health.fault.cause;
    hal_unlock(health.lock);
    ErrorCode result;
    if (poll)
    {
        result = poll();
    }
    else
    {
        result = HAL_NOT_SUPPORTED;
    }
    uint64_t now = hal_time_us();
    if (result == HAL_BUSY && now < deadline)
    {
        return cause;
    }
    hal_lock(health.lock);
    if (health.state == 2)
    {
        hal_unlock(health.lock);
        return cause;
    }
    health.fault.isolated = result == ERR_OK;
    if (result == HAL_BUSY)
    {
        health.fault.cleanup_error = HAL_TIMEOUT;
    }
    else
    {
        health.fault.cleanup_error = result;
    }
    hal_unlock(health.lock);
    return restart();
}

static ErrorCode trip(ErrorCode cause, PartId part)
{
    hal_lock(health.lock);
    if (health.state)
    {
        ErrorCode prior = health.fault.cause;
        hal_unlock(health.lock);
        return prior;
    }
    health.state = 1;
    health.fault = (HealthResetCause){.cause = cause, .part = part, .time_us = hal_time_us()};
    health.deadline = health.fault.time_us + CLEANUP_US;
    (void)record();
    hal_unlock(health.lock);
    /* Output cut/enqueue happens before a logger lock that a failed part may hold. */
    ErrorCode started;
    if (health.begin)
    {
        started = health.begin();
    }
    else
    {
        started = HAL_NOT_SUPPORTED;
    }
    (void)diagnostics_black_box_cause(cause, part);
    diagnostics_log(LOG_ERROR, LOG_SOURCE_HEALTH_SUPERVISOR, cause, part, 0);
    if (started != ERR_OK)
    {
        hal_lock(health.lock);
        health.fault.cleanup_error = started;
        hal_unlock(health.lock);
        return restart();
    }
    return progress();
}

ErrorCode health_supervisor_round(void)
{
    if (!health.lock)
    {
        return HAL_INVALID_PARAM;
    }
    hal_lock(health.lock);
    uint8_t state = health.state;
    uint8_t armed = health.armed;
    ErrorCode prior = health.fault.cause;
    hal_unlock(health.lock);
    if (state == 2)
    {
        return prior;
    }
    if (state == 1)
    {
        return progress();
    }
    if (!armed)
    {
        ErrorCode err = hal_watchdog_start(1000);
        if (err != ERR_OK)
        {
            return trip(err, PART_SYSTEM);
        }
        hal_lock(health.lock);
        health.armed = 1;
        hal_unlock(health.lock);
    }
    hal_lock(health.lock);
    uint64_t now = hal_time_us();
    PartId missing = PART_COUNT;

    for (PartId part = PART_SAFETY; part < PART_COUNT; ++part)
    {
        if (health.parts[part].registered)
        {
            uint8_t late = now >= health.parts[part].last &&
                           now - health.parts[part].last > health.parts[part].max;
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
            if (part == PART_RUNTIME && runtime_fast_heartbeat)
            {
                late = healthAtomicHeartbeatLate(
                    &runtime_stamp, (uint32_t)health.parts[part].max, hal_time_us);
            }
#endif
            if (late)
            {
                missing = part;
                break;
            }
        }
    }
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
    uint8_t serviceLate =
        service_registered && healthAtomicHeartbeatLate(&service_stamp, 500000u, hal_time_us);
    if (serviceLate && missing == PART_COUNT)
    {
        missing = PART_RUNTIME;
    }
#endif
    hal_unlock(health.lock);
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
    if (serviceLate)
    {
        diagnostics_log(LOG_ERROR, LOG_SOURCE_HEALTH_SUPERVISOR, SYS_WATCHDOG, PART_RUNTIME, 1);
    }
#endif

    if (missing != PART_COUNT)
    {
        return trip(SYS_WATCHDOG, missing);
    }
    ErrorCode err = hal_watchdog_feed();
    if (err == ERR_OK)
    {
        return health_resources_round();
    }
    else
    {
        return trip(err, PART_SYSTEM);
    }
}

ErrorCode health_supervisor_force_restart(ErrorCode cause, PartId part)
{
    if (!cause || (unsigned)part >= PART_COUNT)
    {
        return SYS_INVALID_VALUE;
    }
    (void)hal_safety_output_inhibit(); /* startup may not have cleanup hooks yet */
    if (!health.lock)
    {
        health.fault = (HealthResetCause){.cause = cause,
                                          .part = part,
                                          .time_us = hal_time_us(),
                                          .cleanup_error = HAL_NOT_SUPPORTED};
        (void)record();
        (void)hal_safety_output_inhibit();
        (void)hal_restart();
        return cause;
    }
    (void)trip(cause, part);
    return restart();
}

uint8_t health_supervisor_is_stopping(void)
{
    if (!health.lock)
    {
        return 0;
    }
#if defined(SBB_EXPERIMENT_HEALTH_STOP_ATOMIC) && SBB_EXPERIMENT_HEALTH_STOP_ATOMIC
    /* Other health data still require health.lock. State publication is sticky
     * and fail-closed; observing stop does not expose a partially built fault. */
    return atomic_load_explicit(&health.state, memory_order_acquire) != 0;
#else
    hal_lock(health.lock);
    uint8_t stopping = health.state != 0;
    hal_unlock(health.lock);
    return stopping;
#endif
}

uint8_t health_supervisor_started(void)
{
    if (!health.lock)
    {
        return 0;
    }
    hal_lock(health.lock);
    uint8_t ready = health.armed && !health.state;
    hal_unlock(health.lock);
    return ready;
}
