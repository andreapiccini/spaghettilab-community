/**
 * @file interpreter_private.h
 * @brief State shared by the files of the interpreter module (not public).
 *
 * Backlog: VM-01, VM-02 (local instructions), VM-03 (turn), VM-05 (services).
 */
#pragma once

#include <stdint.h>

#include "error_codes.h"
#include "interpreter.h"

/** Pointers to the sections of the loaded package (manual 7.7). */
typedef struct
{
    const uint8_t *base;
    uint32_t size;
    const uint8_t *chapters;
    const uint8_t *functions;
    const uint8_t *constants;
    const uint8_t *buffers;
    const uint8_t *topics;
    const uint8_t *resources;
    const uint8_t *commands;
    const uint8_t *code;
    uint16_t nChapters;
    uint16_t n_functions;
    uint16_t nConstants;
    uint16_t nBuffers;
    uint16_t nTopics;
    uint16_t nResources;
    uint16_t nCommands;
    uint32_t code_size;
} Package;

/** One buffer of the package, resolved to memory. */
typedef struct
{
    uint8_t *data;
    uint32_t size;
} VmBuffer;

/* Entry sizes of the sections (manual 7.7). */
#define CHAPTER_ENTRY 16u
#define FUNCTION_ENTRY 8u
#define CONSTANT_ENTRY 8u
#define BUFFER_ENTRY 8u
#define TOPIC_ENTRY 12u

extern Package package;
extern ProtothreadContext contexts[MAX_PROTOTHREADS];
extern uint8_t context_count;
#if defined(SBB_EXPERIMENT_VM_BUS_RETRY) && SBB_EXPERIMENT_VM_BUS_RETRY
/* Runtime-owned instruction already begun, no bus effects committed yet. */
extern uint32_t vm_bus_retry_mask;
#endif
extern uint32_t globals[VM_GLOBALS];
extern uint8_t fast_buffers[VM_FAST_BUFFER_BYTES];
extern VmBuffer buffers[VM_MAX_BUFFERS];

/** Little-endian readers (the package may be unaligned). */
static inline uint16_t rd16(const uint8_t *p)
{
    return (uint16_t)(p[0] | (p[1] << 8));
}

static inline uint32_t rd32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

/** Chapter entry fields. */
static inline uint32_t chapterCodeOffset(uint16_t chapter)
{
    return rd32(package.chapters + chapter * CHAPTER_ENTRY + 4);
}

static inline uint32_t chapterCodeSize(uint16_t chapter)
{
    return rd32(package.chapters + chapter * CHAPTER_ENTRY + 8);
}

/** Push one cell; full stack (32) -> VM_STACK. Backlog: VM-02. */
static inline ErrorCode push(ProtothreadContext *ctx, uint32_t v)
{
    if (ctx->sp >= VM_STACK_CELLS)
    {
        return VM_STACK;
    }
    ctx->stack[ctx->sp++] = v;
    return ERR_OK;
}

/** Pop one cell; empty stack -> VM_STACK. Backlog: VM-02. */
static inline ErrorCode pop(ProtothreadContext *ctx, uint32_t *v)
{
    if (ctx->sp == 0)
    {
        return VM_STACK;
    }
    *v = ctx->stack[--ctx->sp];
    return ERR_OK;
}

/**
 * Execute one local instruction (stack, constants, variables, arithmetic,
 * comparisons, bits, buffers). Does not move pc. On error the context is
 * unchanged. Errors: VM_STACK, VM_OUT_OF_BOUNDS, VM_DIVISION_BY_ZERO,
 * VM_INVALID_CODE (not a local instruction). Backlog: VM-02.
 */
ErrorCode run_local(ProtothreadContext *ctx, uint8_t code, const uint8_t *operands);

/** Jumps, CALL, RET (VM-04). *result is set only when the turn must end
 *  (RET with an empty return stack -> TURN_FINISHED). Backlog: VM-03 (stub),
 *  VM-04. */
ErrorCode run_control(ProtothreadContext *ctx, uint8_t code, const uint8_t *operands,
                      TurnResult *result);

/** SYSCALL id (VM-05). *result = TURN_WAITING when the service waits.
 *  Backlog: VM-03 (stub), VM-05. */
ErrorCode run_service(ProtothreadContext *ctx, uint16_t id, TurnResult *result);

/** "turn continues" marker for run_control / run_service. */
#define TURN_CONTINUE ((TurnResult)0xFF)

/* ---- Services (VM-05) ---------------------------------------------- */

/** Bus subscriber of each protothread (0xFF = none yet). Reset at load. */
#define NO_SUBSCRIBER 0xFFu
extern uint8_t pt_subscriber[MAX_PROTOTHREADS];

/** Argument i (0 = first) of a service with n arguments; the stack was
 *  checked by run_service. */
#define ARG(ctx, n, i) ((ctx)->stack[(ctx)->sp - (n) + (i)])

/** Protothread number of a context. */
static inline uint8_t ptOf(const ProtothreadContext *ctx)
{
    return (uint8_t)(ctx - contexts);
}

/* VM-05/PRG-03: services allocate operations with the public
 * interpreter_begin_operation API, retaining reservations across reloads. */

/* Service functions: arguments are still on the stack (ARG); on success
 * they pop them and push the results. On error the stack is unchanged. */
ErrorCode svc_time_now(ProtothreadContext *ctx, TurnResult *result);
ErrorCode svc_wait_us(ProtothreadContext *ctx, TurnResult *result);
ErrorCode svc_wait_ms(ProtothreadContext *ctx, TurnResult *result);
ErrorCode svc_wait_until(ProtothreadContext *ctx, TurnResult *result);
ErrorCode svc_publish(ProtothreadContext *ctx, TurnResult *result);
ErrorCode svc_publish_bytes(ProtothreadContext *ctx, TurnResult *result);
ErrorCode svc_read(ProtothreadContext *ctx, TurnResult *result);
ErrorCode svc_wait_topic(ProtothreadContext *ctx, TurnResult *result);
ErrorCode svc_set_filter(ProtothreadContext *ctx, TurnResult *result);
ErrorCode svc_buf_get16(ProtothreadContext *ctx, TurnResult *result);
ErrorCode svc_buf_set16(ProtothreadContext *ctx, TurnResult *result);
ErrorCode svc_buf_crc8(ProtothreadContext *ctx, TurnResult *result);
ErrorCode svc_buf_copy(ProtothreadContext *ctx, TurnResult *result);
ErrorCode svc_buf_fill(ProtothreadContext *ctx, TurnResult *result);

/* ROW-02 */
ErrorCode svc_configure_row(ProtothreadContext *, TurnResult *);
ErrorCode svc_row_state(ProtothreadContext *, TurnResult *);
ErrorCode svc_recover(ProtothreadContext *, TurnResult *);

ErrorCode svc_pin_write(ProtothreadContext *, TurnResult *);
ErrorCode svc_pin_read(ProtothreadContext *, TurnResult *);
ErrorCode svc_pin_voltage(ProtothreadContext *, TurnResult *);

ErrorCode svc_bus_transfer(ProtothreadContext *, TurnResult *);

ErrorCode svc_pulse_send(ProtothreadContext *, TurnResult *);
ErrorCode svc_pulse_receive(ProtothreadContext *, TurnResult *);

ErrorCode svc_binding(ProtothreadContext *, TurnResult *);

ErrorCode svc_device_command(ProtothreadContext *, TurnResult *);
ErrorCode svc_next_command(ProtothreadContext *, TurnResult *);
ErrorCode svc_command_reply(ProtothreadContext *, TurnResult *);

ErrorCode svc_report_error(ProtothreadContext *, TurnResult *);

ErrorCode svc_measure_level(ProtothreadContext *ctx, TurnResult *result);
ErrorCode svc_measure_voltage(ProtothreadContext *ctx, TurnResult *result);

ErrorCode interpreter_owned_topic(ProtothreadContext *ctx, uint32_t topic, uint16_t *target);
ErrorCode svc_start_continuous(ProtothreadContext *ctx, TurnResult *result);
ErrorCode svc_stop_measure(ProtothreadContext *ctx, TurnResult *result);

ErrorCode svc_measure_frequency(ProtothreadContext *ctx, TurnResult *result);

ErrorCode svc_set_reference(ProtothreadContext *, TurnResult *);
ErrorCode svc_generator_stop(ProtothreadContext *, TurnResult *);

ErrorCode svc_square_wave(ProtothreadContext *, TurnResult *);

#ifdef SBB_DEMO_TEST_SERVICES
ErrorCode demoBlockServiceInit(void);
#endif

ErrorCode svc_log1(ProtothreadContext *, TurnResult *);
ErrorCode svc_log2(ProtothreadContext *, TurnResult *);

/* DBG-01: dispatch once per turn; the ordinary instruction loop has no hook. */
extern uint8_t vm_debug_active;
uint8_t interpreter_debug_match(uint8_t pt, ProtothreadContext *ctx, uint32_t *work);

void interpreter_debug_new_program(void);

/* DBG-02: scalar math shared with the VM, no writable VM state. */
ErrorCode vm_scalar(uint8_t code, uint32_t a, uint32_t b, uint32_t *value);
ErrorCode vm_eval_verified_condition(uint8_t pt, const uint8_t *code, uint8_t len, int32_t *result,
                                     uint32_t *work);

uint8_t interpreter_debug_after(uint8_t pt, ProtothreadContext *ctx, TurnResult next);

void interpreter_debug_reset(uint8_t pt);

#if defined(SBB_EXPERIMENT_VM_STATUS_REVISION) && SBB_EXPERIMENT_VM_STATUS_REVISION
#define VM_STATUS_DIRTY() interpreter_status_changed()
#else
#define VM_STATUS_DIRTY() ((void)0)
#endif
