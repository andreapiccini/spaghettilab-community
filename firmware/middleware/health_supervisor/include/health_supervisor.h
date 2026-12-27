/** HLT-01: every context owns its heartbeat; System alone runs the watchdog. */
#pragma once
#include <stdint.h>
#include "error_code.h"

typedef enum
{
    PART_SAFETY,
    PART_RUNTIME,
    PART_COMM,
    PART_CAN,
    PART_SYSTEM,
    PART_COUNT
} PartId;

typedef struct
{
    ErrorCode cause;
    ErrorCode cleanup_error;
    PartId part;
    uint8_t isolated;
    uint64_t time_us;
} HealthResetCause;

typedef ErrorCode (*HealthCleanup)(void);
ErrorCode health_supervisor_init(void);
/** Startup only; register only contexts actually created in the selected mode. */
ErrorCode health_supervisor_register(PartId part, uint32_t max_ms);
void health_supervisor_heartbeat(PartId part);
/** Startup binding: begin must only cut outputs/enqueue, never wait on a
 * failed context's mutex. poll returns HAL_BUSY until verified cleanup. */
ErrorCode health_supervisor_set_cleanup(HealthCleanup begin, HealthCleanup poll);
/** System only: arm/feed its own 1 s watchdog, then check every 100 ms. */
ErrorCode health_supervisor_round(void);
/** Unrecoverable startup failure; cleanup is attempted but not called verified. */
ErrorCode health_supervisor_force_restart(ErrorCode cause, PartId part);
/** Startup-only reset capsule access (before concurrent logging/health work). */
ErrorCode health_supervisor_peek_reset(HealthResetCause *cause);
ErrorCode health_supervisor_clear_reset(void);
/** Comm factory reset; serialized with a fault capsule, refused after trip. */
ErrorCode health_supervisor_clear_retained(void);

/** Concurrent admission guard; stays true until reset once a fault is latched.
 * The experimental atomic variant reads the same authoritative sticky state;
 * this boolean does not grant access to the separately locked fault capsule. */
uint8_t health_supervisor_is_stopping(void);

/** FW-02: the System watchdog has actually been armed, without a latched fault. */
uint8_t health_supervisor_started(void);

#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
/** Startup registration; private Runtime subpart,500ms. No persistent ID change. */
ErrorCode health_supervisor_service_register(void);
/** Service context only. Another context must not fabricate its progress. */
void health_supervisor_service_heartbeat(void);
#endif
