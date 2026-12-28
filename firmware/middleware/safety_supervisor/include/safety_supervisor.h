/** Current threshold evaluator. Backlog: SAF-01. */
#pragma once
#include "error_code.h"
#include "hal_types.h"

typedef enum
{
    SAFETY_NORMAL,
    SAFETY_WARNING,
    SAFETY_TRIPPED
} SafetyState;

ErrorCode safety_supervisor_init(HalQueue *safety_queue);
ErrorCode safety_supervisor_round(void);
ErrorCode safety_supervisor_state(SafetyState *state);

/* SAF-03: cross-context gate requests are copied into a bounded queue. */
#include "hal_rows.h"
#include "sbb_types.h"

enum
{
    GATE_REQUEST_GATES = 0,
    GATE_REQUEST_MATRIX = 1
};

typedef struct
{
    RowId row;
    uint8_t kind;
    uint8_t value;
    Completion done;
} GateRequest;

ErrorCode safety_supervisor_allow_change(RowId row, RowMode mode);
ErrorCode safety_supervisor_request_gates(const GateRequest *request);
ErrorCode safety_supervisor_on_completion(const HalCompletion *completion);
/** Fault-side latch; only explicit SAF-04 recovery may eventually clear it. */
ErrorCode safety_supervisor_lock_rows(uint16_t rows);

/** ROW-02: actual gate-register read, serialized by the safety context. */
ErrorCode safety_supervisor_request_read(RowId row, GateState *out, Completion done);

/** ROW-04: serialized enable check against fresh power/trip state. */
ErrorCode safety_supervisor_vport(uint8_t enabled);

/** SAF-02: action is task-side; HAL has already cut EN in the ISR. */
ErrorCode safety_supervisor_on_alert(void);
ErrorCode safety_supervisor_locked_rows(uint16_t *mask);

typedef struct
{
    uint64_t timestamp_us;
    uint16_t code;
    uint16_t rows;
    int32_t current_ma;
} Intervention;

ErrorCode safety_supervisor_history(Intervention *out, uint8_t capacity, uint8_t *count);
/** Runtime reports row usage; Safety never calls upward into row_manager. */
ErrorCode safety_supervisor_note_row(RowId row, uint8_t used);

/** SAF-04: synchronous cause/isolation authorization; row restore is runtime-owned. */
ErrorCode safety_supervisor_recover(OwnerId who);
/** Enqueues a validated limit change; poll limit_state for hardware/NVS result. */
ErrorCode safety_supervisor_set_user_limit(uint16_t ma);
ErrorCode safety_supervisor_limit_state(uint16_t *effective_ma);
ErrorCode safety_supervisor_comm_round(void);
ErrorCode safety_supervisor_recovery_state(uint32_t *epoch, uint8_t *ready);

#if defined(SBB_EXPERIMENT_R2_RECOVERY_EMPTY_HINT) && SBB_EXPERIMENT_R2_RECOVERY_EMPTY_HINT
/** Derived work hint only. NEVER authorizes recovery, power or execution. */
uint32_t safety_supervisor_recovery_epoch_hint(void);
#endif
uint32_t safety_supervisor_recheck_epoch(void);

/** Startup fault: inhibit supplies and queue isolation in Safety even when
 * Recovery has no Runtime context. Remains latched until restart/recovery. */
ErrorCode safety_supervisor_startup_fault(void);

/** HLT-01: Safety context only; isolate all rows and verify gate readback. */
ErrorCode safety_supervisor_shutdown_begin(void);
ErrorCode safety_supervisor_shutdown_poll(void);

#if defined(SBB_EXPERIMENT_ROW_EMPTY_PREFIX) && SBB_EXPERIMENT_ROW_EMPTY_PREFIX
/** Runtime only: compares hints; never grants row admission or recovery. */
uint8_t safety_supervisor_row_epochs_match(uint32_t recheck, uint32_t recovery);
#endif

/** Program-loader fence. A snapshot never grants, renews or consumes a lease. */
typedef enum
{
    SAFETY_LOADER_UNKNOWN = 0,
    SAFETY_LOADER_ALLOWED = 1,
    SAFETY_LOADER_DENIED = 2
} SafetyLoaderDecision;

typedef enum
{
    SAFETY_LOADER_REASON_UNKNOWN = 0,
    SAFETY_LOADER_REASON_READY = 1,
    SAFETY_LOADER_REASON_INITIALIZING = 2,
    SAFETY_LOADER_REASON_POWER_UNKNOWN = 3,
    SAFETY_LOADER_REASON_ALERT = 4,
    SAFETY_LOADER_REASON_TRIPPED = 5,
    SAFETY_LOADER_REASON_SHUTDOWN = 6,
    SAFETY_LOADER_REASON_CONFIGURING = 7,
    SAFETY_LOADER_REASON_BENCH_INTERLOCK = 8,
    SAFETY_LOADER_REASON_EPOCH_EXHAUSTED = 9
} SafetyLoaderReason;

typedef struct
{
    uint64_t epoch;
    SafetyLoaderDecision decision;
    SafetyLoaderReason reason;
    uint8_t inFlight;
} SafetyLoaderSnapshot;

ErrorCode safety_supervisor_loader_snapshot(SafetyLoaderSnapshot *snapshot);
/** App-owned authority/configuration changes retire the old generation. */
ErrorCode safety_supervisor_loader_invalidate(void);
/** Reserves exactly one bounded HAL call, without holding Safety during IO. */
ErrorCode safety_supervisor_loader_admit(uint64_t expectedEpoch);
void safety_supervisor_loader_complete(uint64_t admittedEpoch);
/** Bench-only inhibit/rearm; never clears hardware faults or changes outputs. */
ErrorCode safety_supervisor_loader_interlock(uint8_t inhibit);
