/**
 * @file interpreter.h
 * @brief Public interface of the interpreter: the bytecode virtual machine.
 *
 * Backlog: FND-01 (empty module), VM-01 (package in memory, contexts),
 * VM-03 (turn).
 * Manual 7.1 "dati_1_bytecode", 7.5 "Contesto del protothread", 7.7
 * "dati_7_codifica_bytecode", 9 "scheduler_1_modello".
 */
#pragma once

#include <stdint.h>

#include "error_code.h"
#include "sbb_types.h"

/** Programs + one instance per driver device (manual 7.1 "Limiti"). */
#define MAX_PROTOTHREADS 32u
#define VM_STACK_CELLS 32u
#define VM_LOCALS 16u
#define VM_RETURN_LEVELS 8u /* D86 */
#define VM_GLOBALS 256u
#define VM_FAST_BUFFER_BYTES 4096u
#define VM_BIG_BUFFER_BYTES (768u * 1024u) /* D82 */
#define VM_CODE_BYTES (64u * 1024u)
#define VM_MAX_TOPICS 192u
/** Buffers a package may declare (fast + big). */
#define VM_MAX_BUFFERS 64u
/** device of a program protothread. */
#define VM_NO_DEVICE 0xFFFFu

/** Result of one turn (VM-03). */
typedef enum
{
    TURN_READY,
    TURN_WAITING,
    TURN_FINISHED,
    TURN_ERROR
} TurnResult;

/** One protothread (manual 7.5 "Contesto del protothread"). Read by the
 *  scheduler. Backlog: VM-01. */
typedef struct
{
    uint16_t chapter;    /**< index in section 0 */
    uint16_t device;     /**< driver instance; VM_NO_DEVICE for programs */
    uint8_t state;       /**< ProtothreadState */
    uint8_t sp;          /**< stack cells in use */
    uint8_t rsp;         /**< return levels in use */
    uint8_t wait_reason; /**< WaitReason */
    uint32_t pc;         /**< offset in section 7 (code) */
    uint32_t stack[VM_STACK_CELLS];
    uint32_t locals[VM_LOCALS];
    uint32_t return_stack[VM_RETURN_LEVELS];
    uint64_t wake_us;      /**< wake-up time or timeout */
    uint8_t wait_topic;    /**< local topic number */
    uint8_t result_count;  /**< results pushed at wake-up */
    uint16_t operation_id; /**< one operation at a time (D14) */
    uint32_t result[4];
    uint8_t retry_pending; /**< IO-01: an arbitration SYSCALL is rewound. */
    uint16_t retry_service;
    uint64_t retry_deadline;
    uint16_t error_code;  /**< after a trap */
    uint16_t instr_count; /**< instructions in the current turn */
    uint32_t error_pc;
    uint8_t debug_flags;  /**< bit0 paused, bit1 one step */
    uint32_t turn_us_max; /**< longest turn */
} ProtothreadContext;

/** Forget the package and every context. Backlog: FND-01, VM-01. */
ErrorCode interpreter_init(void);

/**
 * Take a package that was already verified (PRG-02). The package stays where
 * it is: the interpreter keeps the pointer. Creates one context per
 * protothread chapter (READY if "start at power-on", otherwise DONE), clears
 * the globals and assigns the buffers. Errors: PRG_LIMITS, PRG_VERIFY_FAILED
 * (sections outside the package). Backlog: VM-01.
 */
ErrorCode interpreter_load(const uint8_t *package, uint32_t size);

/** Memory for big buffers (PSRAM, from the start-up module). Without it a
 *  package with big buffers gets PRG_LIMITS. Backlog: VM-01. */
ErrorCode interpreter_set_big_zone(uint8_t *memory, uint32_t size);

/** Context back to the start of its chapter, empty stacks, READY.
 *  Backlog: VM-01. */
ErrorCode interpreter_reset_context(uint8_t pt);
#if defined(SBB_EXPERIMENT_VM_BUS_RETRY) && SBB_EXPERIMENT_VM_BUS_RETRY
/** Runtime Stop boundary: retire attempts and, when selected, the worker publication. */
void interpreter_cancel_bus_retries(void);
#endif

/** Pointer to the context of protothread pt. Backlog: VM-01. */
ErrorCode interpreter_context(uint8_t pt, ProtothreadContext **context);

/** Number of contexts in use. Backlog: VM-01. */
ErrorCode interpreter_count(uint8_t *count);

/** New protothread for one device of a driver chapter (DEV-01).
 *  Errors: PRG_LIMITS (32 in use), SYS_INVALID_VALUE (not a driver chapter).
 *  Backlog: VM-01. */
ErrorCode interpreter_add_instance(uint16_t chapter, uint16_t device, uint8_t *pt);

/**
 * Run protothread pt for one turn: until YIELD, 1000 instructions (D10),
 * a waiting service, HALT / RET without caller, or a trap. A trap stores
 * error_code and error_pc (position of the instruction) in the context and
 * sets the state ERROR: only this protothread stops. Only READY protothreads
 * run (SYS_INVALID_VALUE otherwise). Backlog: VM-03.
 */
ErrorCode interpreter_run_turn(uint8_t pt, TurnResult *result);

/** Resume a waiting context, pushing its deferred results atomically.
 * Stack overflow is a normal VM trap. Backlog: SCH-02. */
ErrorCode interpreter_resume(uint8_t pt, const uint32_t *values, uint8_t count);
/** Take one pending delivery for this context's wait_topic. Backlog: SCH-02.
 * Returns BUS_EMPTY until a matching filtered publication is available. */
ErrorCode interpreter_take_topic(uint8_t pt, uint32_t *value);
/** Whether a chapter starts with the program (drivers always do).
 * Backlog: SCH-04. */
ErrorCode interpreter_autostart(uint8_t pt, uint8_t *enabled);

/** VM-05/SCH-03: allocate a HAL operation id (bit 15 clear). Retained after
 * timeout until the HAL completion, or confirmed hardware cancellation.
 * Thus an operation that never completes cannot wake a later operation. */
ErrorCode interpreter_begin_operation(uint8_t pt, uint32_t timeout_us, uint16_t *id);
ErrorCode interpreter_release_operation(uint16_t id);

/** PRG-03/04: forget the program, retaining outstanding operation ids. */
ErrorCode interpreter_unload(void);

/** Finish an expired arbitration wait without retrying its hardware access. */
ErrorCode interpreter_expire_retry(uint8_t pt, ErrorCode status);

/** DEV-01: preflight a driver chapter without creating a partial instance. */
ErrorCode interpreter_driver_info(uint16_t chapter, uint16_t *class_id);

/** DEV-02: deliver a pending driver command, or DEV_NO_COMMAND. */
ErrorCode interpreter_take_command(uint8_t pt);

/** DBG-01: Runtime-owned breakpoint table (D19), ids 0..15. pc is an
 * absolute section-7 offset, restricted to this instance's chapter. */
typedef struct
{
    uint8_t id;
    uint8_t protothread;
    uint32_t pc;
    uint8_t condition[64];
    uint8_t condition_len;
    uint16_t count_target;
    uint16_t count;
    uint8_t log_only;
} Breakpoint;

typedef void (*DebugHook)(uint8_t pt, uint32_t pc, uint8_t breakpoint_id);
ErrorCode interpreter_set_debug_hook(DebugHook hook);
ErrorCode interpreter_set_breakpoint(const Breakpoint *bp);
ErrorCode interpreter_remove_breakpoint(uint8_t id);
ErrorCode interpreter_is_instruction_start(uint8_t pt, uint32_t pc);
/** Clear debug pause flags without restarting completed PTs or cancelling waits. */
void interpreter_clear_debug(void);

/** DBG-01: atomic program identity, readable from command producers. */
uint32_t interpreter_program_epoch(void);

/** DBG-02: Runtime-only, read-only expression bytecode, <=64 bytes/steps,
 * a separate 8-cell operand stack. Empty condition is true. */
ErrorCode interpreter_validate_condition(const uint8_t *code, uint8_t len);
ErrorCode interpreter_eval_condition(uint8_t pt, const uint8_t *code, uint8_t len, int32_t *result);

/** DBG-03: hook ids 0..15 remain breakpoint ids; reserved stop reasons. */
#define DEBUG_HOOK_STEP ((uint8_t)0xfe)
#define DEBUG_HOOK_PAUSE ((uint8_t)0xff)
#define DEBUG_HOOK_WATCH ((uint8_t)0xfd)

typedef enum
{
    DEBUG_PAUSE,
    DEBUG_RESUME,
    DEBUG_STEP
} DebugCommand;

/** Runtime boundary only. Resume never resolves/cancels an actual wait. */
ErrorCode interpreter_debug_control(uint8_t pt, DebugCommand command);

typedef struct
{
    uint32_t stack[VM_STACK_CELLS];
    uint32_t locals[VM_LOCALS];
    uint32_t globals[VM_GLOBALS];
    uint32_t pc;
    uint32_t error_pc;
    uint16_t error;
    uint8_t sp;
    uint8_t state;
    uint8_t debug_flags;
} InterpreterVariables;

/** Paused or terminal PT only; the copy is stable independently of later IO. */
ErrorCode interpreter_debug_snapshot(uint8_t pt, InterpreterVariables *snapshot);

/** DBG-04: pause this live PT with watchpoint reason; never cancels waits. */
ErrorCode interpreter_debug_watch_pause(uint8_t pt);

#if defined(SBB_EXPERIMENT_DEADLINE_TIMER) && SBB_EXPERIMENT_DEADLINE_TIMER
/** Runtime only, unchanged ISA; bounded priority turn or safe flag polling. */
ErrorCode interpreter_run_deadline_turn(uint8_t pt, TurnResult *result, uint16_t limit,
                                        uint8_t preempt);
#endif

#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
/** Runtime-owned continuation byte, cleared on program replacement/reset.
 * Budget/pending preserves logical instr_count; explicit yield/wait/trap closes.
 * No new ISA or callback and no concurrent access to the context. */
ErrorCode interpreter_run_fragment(uint8_t pt, TurnResult *result, uint16_t limit, uint8_t preempt,
                                   uint8_t *continuation);
#if defined(SBB_EXPERIMENT_VM_STATUS_REVISION) && SBB_EXPERIMENT_VM_STATUS_REVISION
/** Runtime/pre-task only. Invalidation token, never concurrent VM authorization. */
uint32_t interpreter_status_revision(void);
void interpreter_status_changed(void);
#endif

#endif

#if defined(SBB_EXPERIMENT_VM_PUBLISH_WORKER) && SBB_EXPERIMENT_VM_PUBLISH_WORKER
/** Runtime only, exact epoch/continuation correlation; never called by worker. */
ErrorCode interpreter_publication_done(uint8_t pt, uint32_t epoch, uint32_t pc, uint8_t args,
                                       ErrorCode result);
#endif
