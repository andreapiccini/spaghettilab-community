/** Scheduler: runtime-context owner of VM scheduling. Backlog: SCH-01..04. */
#pragma once
#include "error_code.h"
#include "hal_types.h"

typedef enum
{
    CMD_START,
    CMD_STOP,
    CMD_PAUSE_ALL,
    CMD_RESUME_ALL,
    CMD_DEBUG,
    CMD_SWAP,
    CMD_DELETE,
    CMD_PACKAGE_STOP,
    CMD_ROLLBACK,
    CMD_SET_ROWS
} RuntimeCommandKind;

typedef RuntimeCommandKind SchedulerCommand;

typedef struct
{
    uint8_t kind;
    uint8_t pt;
    uint16_t arg;
    uint32_t value;
} RuntimeCommand;

typedef void (*SchedulerReply)(uint32_t token, ErrorCode status);
/** Initialise after the bus/interpreter; optional runtime wake queue is bound
 * by entry after creation. Commands are accepted from any context. */
ErrorCode scheduler_init(HalQueue *runtime_queue);
ErrorCode scheduler_bind_runtime(HalQueue *queue);
/** Dispatch interrupts, wake waits, run each ready context once, heartbeat. */
ErrorCode scheduler_round(void);
/** 0 when runnable; otherwise microseconds to next deadline, capped at 1 ms
 * to keep heartbeats alive. Only entry uses this to sleep on the runtime queue. */
uint32_t scheduler_wait_us(void);
ErrorCode scheduler_make_ready(uint8_t pt);
/** Runtime only. Completion ids 1..0x7fff; 0 and owner-tagged ids reserved.
 * timeout_us must be nonzero. Resource cancellation remains with the owner. */
ErrorCode scheduler_wait_operation(uint8_t pt, uint32_t timeout_us, uint16_t *id);
ErrorCode scheduler_operation_done(uint16_t operation_id, ErrorCode status, uint16_t length);
/** Commands execute between turns (D85); callback receives actual result.
 * Successful enqueue is not confirmation of the command's execution. */
ErrorCode scheduler_command(SchedulerCommand command, uint32_t token, SchedulerReply reply);

/** Backlog SCH-01/02: commands and earliest absolute wake. */
ErrorCode scheduler_post_command(const RuntimeCommand *command);
ErrorCode scheduler_next_wake(uint64_t *wake_us);
void scheduler_on_event(uint8_t subscriber);

/** PRG-03: external commands are dispatched between turns. */
void scheduler_set_command_handler(void (*handler)(const RuntimeCommand *));
ErrorCode scheduler_stop_all(void);
ErrorCode scheduler_start_all(void);
void scheduler_program_changed(void);

/** Runtime/startup only: enabled is independent of per-PT completion/pause. */
uint8_t scheduler_execution_enabled(void);
/** TOP-02: preserve a global pause across a stopped configuration reload. */
uint8_t scheduler_globally_paused(void);
ErrorCode scheduler_pause_all(void);

/** Startup binding; a false guard defers turns without rewinding VM state. */
void scheduler_set_run_guard(uint8_t (*guard)(void));

/** DBG-03: CMD_DEBUG wake callback, dispatched between turns (Runtime only). */
void scheduler_set_debug_handler(void (*handler)(void));

/** DBG-04: CMD_PAUSE_ALL with pt=0xff carries watch id/nonce in arg/value.
 * This pauses VM debug flags, independently of an ordinary global pause. */
void scheduler_set_debug_pause_handler(void (*handler)(uint16_t id, uint32_t token));

/** TOP-02 Runtime: fence queued Start/Resume and turns until durable decision. */
void scheduler_configuration_hold(uint8_t held);

#if defined(SBB_EXPERIMENT_DEADLINE_TIMER) && SBB_EXPERIMENT_DEADLINE_TIMER
/** Startup only. ISR stays on core1; Runtime exclusively owns all VM state. */
ErrorCode scheduler_deadline_start(HalQueue *queue);
/** Runtime: recompute earliest finite wait; no execution inside a service. */
ErrorCode scheduler_deadline_refresh(void);
/** Runtime safe boundary, at most one64-instruction timed priority turn. */
ErrorCode scheduler_deadline_checkpoint(void);
#endif

/** Experimental Runtime-only shared budget: reset once per Runtime pass.
 * At most seven turns of64 instructions total, one visit per PT/checkpoint;
 * earlier deadlines first, all admission/lifecycle guards before every turn.
 * Credits are consumed only when VM actually runs; no wait/poll for new work. */
#define SCHEDULER_DEADLINE_PASS_CREDITS 7u
ErrorCode scheduler_deadline_checkpoint_budget(uint8_t *credits);

#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
/** One bounded due group and one fair ordinary fragment; Runtime only. */
ErrorCode scheduler_executor_checkpoint(void);
#endif

#if defined(SBB_EXPERIMENT_VM_PUBLISH_WORKER) && SBB_EXPERIMENT_VM_PUBLISH_WORKER
/** Runtime-only collection, before lifecycle/debug commands; executes no VM turn. */
void scheduler_poll_async_services(void);
#endif

#if defined(SBB_DIAG_NATIVE_TIMER_PHASE) && SBB_DIAG_NATIVE_TIMER_PHASE
/** Controlled fixture sampling between fragments; never executes VM code. */
void scheduler_native_timer_poll(void);
#endif
