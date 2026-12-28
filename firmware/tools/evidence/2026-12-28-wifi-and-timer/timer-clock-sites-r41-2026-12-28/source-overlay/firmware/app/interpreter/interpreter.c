/**
 * @file interpreter.c
 * @brief Package in memory and protothread contexts.
 *
 * Backlog: VM-01, VM-03 (interpreter_run_turn), VM-06 (traps). The package was verified before
 * (PRG-02); here only the limits of manual 7.1 and the section bounds are checked, so that a bad
 * package can never make the interpreter read outside it.
 */
#include <string.h>

#include "decisions.h"
#include "diagnostics.h"
#include "error_codes.h"
#include "meter.h"
#include "generator.h"
#include "internal_bus.h"
#include "hal_platform_services.h"
#include "isa.h"
#include "system_tables.h"
#include "interpreter.h"
#include "interpreter_private.h"
#include "io_access.h"

#if defined(SBB_EXPERIMENT_VM_PUBLISH_WORKER) && SBB_EXPERIMENT_VM_PUBLISH_WORKER
#include "runtime_services.h"
#include "services.h"
#endif
#define HEADER_BYTES 16u
#define INDEX_BYTES 64u
#define SECTION_COUNT 8u
#define CHAPTER_KIND_PROTOTHREAD 0u
#define CHAPTER_KIND_DRIVER 1u
#define CHAPTER_FLAG_AUTOSTART 0x01u
#define BUFFER_FLAG_BIG 0x01u

Package package;
ProtothreadContext contexts[MAX_PROTOTHREADS];
uint8_t context_count;
#if defined(SBB_EXPERIMENT_VM_STATUS_REVISION) && SBB_EXPERIMENT_VM_STATUS_REVISION
static uint32_t status_revision;

uint32_t interpreter_status_revision(void)
{
    return status_revision;
}

void interpreter_status_changed(void)
{
    ++status_revision;
}
#endif
#if defined(SBB_EXPERIMENT_VM_BUS_RETRY) && SBB_EXPERIMENT_VM_BUS_RETRY
uint32_t vm_bus_retry_mask;
_Static_assert(MAX_PROTOTHREADS <= 32, "Bus retry bitmap must cover every context");

void interpreter_cancel_bus_retries(void)
{
#if defined(SBB_EXPERIMENT_VM_PUBLISH_WORKER) && SBB_EXPERIMENT_VM_PUBLISH_WORKER
    runtime_services_publish_retire(255);
#endif
    vm_bus_retry_mask = 0;
}
#endif
uint32_t globals[VM_GLOBALS];
uint8_t fast_buffers[VM_FAST_BUFFER_BYTES];
VmBuffer buffers[VM_MAX_BUFFERS];
uint8_t pt_subscriber[MAX_PROTOTHREADS];

static uint8_t pending_operations[4096];
static uint16_t next_operation;
static uint8_t *big_zone;
static uint32_t big_zone_size;
#if defined(SBB_EXPERIMENT_VM_CODE_FAST_TAIL) && SBB_EXPERIMENT_VM_CODE_FAST_TAIL
volatile uint32_t sbb_vm_code_tail_bytes;
volatile uint32_t sbb_vm_code_tail_offset;
volatile uint32_t sbb_vm_code_tail_available;
#endif

#if defined(SBB_EXPERIMENT_VM_CODE_PSRAM) && SBB_EXPERIMENT_VM_CODE_PSRAM
static uint8_t *codeMirror;
volatile uint32_t sbb_vm_code_copy_bytes;
volatile uint32_t sbb_vm_code_copy_error;
volatile uint32_t sbb_vm_code_copy_address;

static ErrorCode retireCodeMirror(void)
{
    if (!codeMirror)
    {
        return ERR_OK;
    }
    ErrorCode err = hal_big_free(codeMirror);
    if (err == ERR_OK)
    {
        codeMirror = NULL;
    }
    return err;
}
#endif

#if defined(SBB_EXPERIMENT_R2_OPERAND_CACHE) && SBB_EXPERIMENT_R2_OPERAND_CACHE
/* Runtime owns Load and execution; immutable until the next Load. */
static uint8_t operandLengths[256];
#endif

static const uint16_t entry_size[SECTION_COUNT] = {
    16,
    8,
    8,
    8,
    12,
    8,
    4,
    1,
};

/* Backlog: FND-01, VM-01. */
ErrorCode interpreter_init(void)
{
#if defined(SBB_EXPERIMENT_VM_CODE_PSRAM) && SBB_EXPERIMENT_VM_CODE_PSRAM
    ErrorCode retired = retireCodeMirror();
    if (retired != ERR_OK)
    {
        return retired;
    }
#endif
    VM_STATUS_DIRTY();
#if defined(SBB_EXPERIMENT_VM_BUS_RETRY) && SBB_EXPERIMENT_VM_BUS_RETRY
    interpreter_cancel_bus_retries();
#endif
    (void)io_access_load(NULL, 0);
    memset(pending_operations, 0, sizeof pending_operations);
    next_operation = 1;
    memset(&package, 0, sizeof package);
    memset(contexts, 0, sizeof contexts);
    context_count = 0;
    interpreter_debug_new_program();
    interpreter_set_debug_hook(NULL);
#ifdef SBB_DEMO_TEST_SERVICES
    return demoBlockServiceInit();
#else
    return ERR_OK;
#endif
}

/* Backlog: VM-01. */
ErrorCode interpreter_set_big_zone(uint8_t *memory, uint32_t size)
{
    big_zone = memory;
    if (memory != NULL)
    {
        big_zone_size = size;
    }
    else
    {
        big_zone_size = 0;
    }
    return ERR_OK;
}

/* Backlog: VM-01. Fill `package` with pointers to the 8 sections. */
static ErrorCode readSections(const uint8_t *base, uint32_t size)
{
    if (base == NULL || size < HEADER_BYTES + INDEX_BYTES || rd32(base + 8) > size)
    {
        return PRG_VERIFY_FAILED;
    }
    const uint8_t *section[SECTION_COUNT];
    uint16_t count[SECTION_COUNT];

    for (unsigned i = 0; i < SECTION_COUNT; i++)
    {
        const uint8_t *entry = base + HEADER_BYTES + 8u * i;
        const uint32_t offset = rd32(entry);
        count[i] = rd16(entry + 4);
        const uint64_t end = (uint64_t)offset + (uint64_t)count[i] * entry_size[i];
        if (rd16(entry + 6) != entry_size[i] || end > size)
        {
            return PRG_VERIFY_FAILED;
        }
        section[i] = base + offset;
    }
    package = (Package){
        .base = base,
        .size = size,
        .chapters = section[0],
        .functions = section[1],
        .constants = section[2],
        .buffers = section[3],
        .topics = section[4],
        .resources = section[5],
        .commands = section[6],
        .code = section[7],
        .nChapters = count[0],
        .n_functions = count[1],
        .nConstants = count[2],
        .nBuffers = count[3],
        .nTopics = count[4],
        .nResources = count[5],
        .nCommands = count[6],
        .code_size = count[7],
    };
    return ERR_OK;
}

/* Backlog: VM-01. Small buffers one after the other in fast_buffers, big
 * ones in the big zone. */
static ErrorCode assignBuffers(void)
{
    uint32_t fastUsed = 0;
    uint32_t bigUsed = 0;
    if (package.nBuffers > VM_MAX_BUFFERS)
    {
        return PRG_LIMITS;
    }
    memset(buffers, 0, sizeof buffers);

    for (uint16_t i = 0; i < package.nBuffers; i++)
    {
        const uint8_t *entry = package.buffers + i * BUFFER_ENTRY;
        const uint32_t size = rd32(entry);
        if (entry[4] & BUFFER_FLAG_BIG)
        {
            if (size > big_zone_size - bigUsed || bigUsed + size > VM_BIG_BUFFER_BYTES)
            {
                return PRG_LIMITS;
            }
            buffers[i] = (VmBuffer){big_zone + bigUsed, size};
            bigUsed += size;
        }
        else
        {
            if (size > VM_FAST_BUFFER_BYTES - fastUsed)
            {
                return PRG_LIMITS;
            }
            buffers[i] = (VmBuffer){fast_buffers + fastUsed, size};
            fastUsed += size;
        }
    }
    memset(fast_buffers, 0, fastUsed);
    if (bigUsed > 0)
    {
        memset(big_zone, 0, bigUsed);
    }
    return ERR_OK;
}

/* Backlog: VM-01. */
/* Validate package views before execution. An optional internal copy may use
 * only the undeclared fast-buffer tail; declared buffer capacity is preserved. */
ErrorCode interpreter_load(const uint8_t *packageBytes, uint32_t size)
{
    VM_STATUS_DIRTY();
#if defined(SBB_EXPERIMENT_VM_BUS_RETRY) && SBB_EXPERIMENT_VM_BUS_RETRY
    interpreter_cancel_bus_retries();
#endif
    interpreter_debug_new_program();
    context_count = 0;
#if defined(SBB_EXPERIMENT_VM_CODE_PSRAM) && SBB_EXPERIMENT_VM_CODE_PSRAM
    ErrorCode retired = retireCodeMirror();
    if (retired != ERR_OK)
    {
        return retired;
    }
    sbb_vm_code_copy_bytes = sbb_vm_code_copy_error = sbb_vm_code_copy_address = 0;
#endif
    ErrorCode err = readSections(packageBytes, size);
    if (err != ERR_OK)
    {
        memset(&package, 0, sizeof package);
        return err;
    }
    if (package.code_size > VM_CODE_BYTES || package.nTopics > VM_MAX_TOPICS)
    {
        return PRG_LIMITS;
    }
    unsigned protothreads = 0;

    for (uint16_t c = 0; c < package.nChapters; c++)
    {
        const uint8_t *entry = package.chapters + c * CHAPTER_ENTRY;
        if ((uint64_t)rd32(entry + 4) + rd32(entry + 8) > package.code_size)
        {
            return PRG_VERIFY_FAILED;
        }
        if (entry[0] == CHAPTER_KIND_PROTOTHREAD)
        {
            protothreads++;
        }
    }
    if (protothreads > MAX_PROTOTHREADS)
    {
        return PRG_LIMITS;
    }
    err = assignBuffers();
    if (err != ERR_OK)
    {
        return err;
    }
    err = io_access_load(package.resources, package.nResources);
    if (err != ERR_OK)
    {
        return err;
    }
#if defined(SBB_EXPERIMENT_R2_OPERAND_CACHE) && SBB_EXPERIMENT_R2_OPERAND_CACHE
    for (unsigned op = 0; op < 256; ++op)
    {
        operandLengths[op] = opcode_table[op].operand_bytes;
    }
#endif
    memset(globals, 0, sizeof globals);
    memset(contexts, 0, sizeof contexts);
    memset(pt_subscriber, NO_SUBSCRIBER, sizeof pt_subscriber);

    for (uint16_t c = 0; c < package.nChapters; c++)
    {
        const uint8_t *entry = package.chapters + c * CHAPTER_ENTRY;
        if (entry[0] != CHAPTER_KIND_PROTOTHREAD)
        {
            continue;
        }
        ProtothreadContext *ctx = &contexts[context_count];
        ctx->chapter = c;
        ctx->device = VM_NO_DEVICE;
        (void)interpreter_reset_context(context_count);
        if ((entry[1] & CHAPTER_FLAG_AUTOSTART))
        {
            ctx->state = PT_READY;
        }
        else
        {
            ctx->state = PT_DONE;
        }
        context_count++;
    }
#if defined(SBB_EXPERIMENT_VM_CODE_FAST_TAIL) && SBB_EXPERIMENT_VM_CODE_FAST_TAIL
    uint32_t assigned = 0;

    for (uint16_t i = 0; i < package.nBuffers; ++i)
    {
        if (!(package.buffers[i * BUFFER_ENTRY + 4] & BUFFER_FLAG_BIG))
        {
            assigned += buffers[i].size;
        }
    }
    sbb_vm_code_tail_bytes = 0;
    sbb_vm_code_tail_offset = assigned;
    if (assigned <= sizeof fast_buffers)
    {
        sbb_vm_code_tail_available = sizeof fast_buffers - assigned;
    }
    else
    {
        sbb_vm_code_tail_available = 0;
    }
    if (assigned <= sizeof fast_buffers && package.code_size <= sizeof fast_buffers - assigned)
    {
        memcpy(fast_buffers + assigned, package.code, package.code_size);
        package.code = fast_buffers + assigned;
        sbb_vm_code_tail_bytes = package.code_size;
    }
#endif
#if defined(SBB_EXPERIMENT_VM_CODE_PSRAM) && SBB_EXPERIMENT_VM_CODE_PSRAM
    if (package.code_size)
    {
        void *copy = NULL;
        ErrorCode copied = hal_big_alloc(package.code_size, &copy);
        sbb_vm_code_copy_error = copied;
        if (copied == ERR_OK)
        {
            memcpy(copy, package.code, package.code_size);
            codeMirror = copy;
            package.code = copy;
            sbb_vm_code_copy_bytes = package.code_size;
            sbb_vm_code_copy_address = (uint32_t)(uintptr_t)copy;
        }
    }
#endif
#if defined(SBB_DIAG_NATIVE_TIMER_PHASE) && SBB_DIAG_NATIVE_TIMER_PHASE
    hal_native_timer_reset();
#endif
#if defined(SBB_DIAG_TIMER_PERF) && SBB_DIAG_TIMER_PERF
    hal_timer_perf_reset();
#endif
#if defined(SBB_DIAG_TIMER_RESIDUAL_MINI) && SBB_DIAG_TIMER_RESIDUAL_MINI
    hal_timer_mini_reset();
#endif
#if defined(SBB_DIAG_FLASH_CACHE_PROBE) && SBB_DIAG_FLASH_CACHE_PROBE
    hal_flash_cache_probe_reset();
#endif
    return ERR_OK;
}

/* Backlog: VM-01. */
ErrorCode interpreter_reset_context(uint8_t pt)
{
#if defined(SBB_DIAG_DEADLINE_TRACE) && SBB_DIAG_DEADLINE_TRACE
    if (pt == 0)
    {
        hal_deadline_trace_cancel();
    }
#endif
    if (pt >= MAX_PROTOTHREADS || package.chapters == NULL)
    {
        return SYS_INVALID_VALUE;
    }
    ProtothreadContext *ctx = &contexts[pt];
    const uint16_t chapter = ctx->chapter;
#if defined(SBB_EXPERIMENT_VM_BUS_RETRY) && SBB_EXPERIMENT_VM_BUS_RETRY
#if defined(SBB_EXPERIMENT_VM_PUBLISH_WORKER) && SBB_EXPERIMENT_VM_PUBLISH_WORKER
    runtime_services_publish_retire(pt);
#endif
    vm_bus_retry_mask &= ~(UINT32_C(1) << pt);
#endif
    const uint16_t device = ctx->device;
    VM_STATUS_DIRTY();
    memset(ctx, 0, sizeof *ctx);
    ctx->chapter = chapter;
    ctx->device = device;
    ctx->pc = chapterCodeOffset(chapter);
    ctx->state = PT_READY;
    ctx->wait_reason = WAIT_NONE;
    interpreter_debug_reset(pt);
    return ERR_OK;
}

/* Backlog: VM-01. */
ErrorCode interpreter_context(uint8_t pt, ProtothreadContext **context)
{
    if (context == NULL || pt >= context_count)
    {
        return SYS_INVALID_VALUE;
    }
    *context = &contexts[pt];
    return ERR_OK;
}

/* Backlog: VM-01. */
ErrorCode interpreter_count(uint8_t *count)
{
    if (count == NULL)
    {
        return SYS_INVALID_VALUE;
    }
    *count = context_count;
    return ERR_OK;
}

/* Backlog: VM-01. */
ErrorCode interpreter_driver_info(uint16_t chapter, uint16_t *class_id)
{
    if (!class_id || chapter >= package.nChapters ||
        package.chapters[chapter * CHAPTER_ENTRY] != CHAPTER_KIND_DRIVER)
    {
        return SYS_INVALID_VALUE;
    }
    *class_id = rd16(package.chapters + chapter * CHAPTER_ENTRY + 2);
    return ERR_OK;
}

ErrorCode interpreter_add_instance(uint16_t chapter, uint16_t device, uint8_t *pt)
{
    if (pt == NULL || chapter >= package.nChapters ||
        package.chapters[chapter * CHAPTER_ENTRY] != CHAPTER_KIND_DRIVER)
    {
        return SYS_INVALID_VALUE;
    }
    if (context_count >= MAX_PROTOTHREADS)
    {
        return PRG_LIMITS;
    }
    contexts[context_count].chapter = chapter;
    contexts[context_count].device = device;
    (void)interpreter_reset_context(context_count);
    *pt = context_count++;
    VM_STATUS_DIRTY();
    return ERR_OK;
}

/* Backlog: VM-03, VM-06. Trap: only this protothread stops. Saves the code
 * and the instruction position, publishes protothread_error (0x0006: pt u8,
 * 0, code u16, position u32) and writes an error record in the log (D67). */
static TurnResult trap(uint8_t pt, ProtothreadContext *ctx, ErrorCode err, uint32_t at)
{
#if defined(SBB_EXPERIMENT_VM_BUS_RETRY) && SBB_EXPERIMENT_VM_BUS_RETRY
#if defined(SBB_EXPERIMENT_VM_PUBLISH_WORKER) && SBB_EXPERIMENT_VM_PUBLISH_WORKER
    runtime_services_publish_retire(pt);
#endif
    vm_bus_retry_mask &= ~(UINT32_C(1) << pt);
#endif
    meter_cancel_pt(pt);
    generator_cancel_pt(pt);
    ctx->error_code = err;
    ctx->error_pc = at;
    ctx->state = PT_ERROR;
    VM_STATUS_DIRTY();
    const uint8_t event[8] = {
        pt,
        0,
        (uint8_t)err,
        (uint8_t)(err >> 8),
        (uint8_t)at,
        (uint8_t)(at >> 8),
        (uint8_t)(at >> 16),
        (uint8_t)(at >> 24),
    };
    (void)internal_bus_publish(
        TOPIC_PROTOTHREAD_ERROR, LOG_SOURCE_INTERPRETER, event, sizeof event);
    diagnostics_log(LOG_ERROR, LOG_SOURCE_INTERPRETER, err, pt, (int32_t)at);
    return TURN_ERROR;
}

#if defined(SBB_EXPERIMENT_VM_PUBLISH_WORKER) && SBB_EXPERIMENT_VM_PUBLISH_WORKER
ErrorCode interpreter_publication_done(uint8_t pt, uint32_t epoch, uint32_t pc, uint8_t args,
                                       ErrorCode status)
{
#if defined(SBB_DIAG_R2_LATENCY_LIGHT) && SBB_DIAG_R2_LATENCY_LIGHT
    hal_latency_light_span(830);
#endif
    if (pt >= context_count || epoch != interpreter_program_epoch() || pc < 3 ||
        pc > package.code_size)
    {
        return HAL_EMPTY;
    }
    ProtothreadContext *ctx = &contexts[pt];
    uint32_t bit = UINT32_C(1) << pt;
    if (ctx->state != PT_WAITING || ctx->wait_reason != WAIT_PUBLICATION || ctx->pc != pc ||
        !(vm_bus_retry_mask & bit) || ctx->sp < args)
    {
        return HAL_EMPTY;
    }
    uint16_t service = rd16(package.code + pc - 2);
    if (package.code[pc - 3] != OP_SYSCALL || !((args == 2 && service == SERVICE_PUBLISH) ||
                                                (args == 3 && service == SERVICE_PUBLISH_BYTES)))
    {
        return HAL_EMPTY;
    }
#if defined(SBB_DIAG_R2_LATENCY_LIGHT) && SBB_DIAG_R2_LATENCY_LIGHT
    hal_latency_light_span(831);
#endif
    ctx->wait_reason = WAIT_NONE;
    ctx->wake_us = 0;
    ctx->state = PT_READY;
    if (status == HAL_BUSY)
    {
        ctx->pc -= 3;
        return ERR_OK;
    } /* No commit: retry same arguments. */
    vm_bus_retry_mask &= ~bit;
    if (status != ERR_OK)
    {
        (void)trap(pt, ctx, status, pc - 3);
        (void)interpreter_debug_after(pt, ctx, TURN_ERROR);
        return ERR_OK;
    }
    ctx->sp -= args;
#if defined(SBB_DIAG_R2_LATENCY_LIGHT) && SBB_DIAG_R2_LATENCY_LIGHT
    hal_latency_light_span(832);
#endif
    (void)interpreter_debug_after(pt, ctx, TURN_CONTINUE);
#if defined(SBB_DIAG_R2_LATENCY_LIGHT) && SBB_DIAG_R2_LATENCY_LIGHT
    hal_latency_light_span(833);
#endif
    return ERR_OK;
}
#endif

/* Backlog: VM-03. */
/* DBG-01: select once per turn. The fast instantiation contains no debug
 * branch, table access or hook call at any instruction. */
#define VM_TURN_PARAMETERS
#define VM_TURN_LIMIT D10_INSTRUCTIONS_PER_TURN
#define VM_TURN_POLL
#define VM_TURN_FUNCTION run_fast
#define VM_DEBUG_BEGIN
#define VM_DEBUG_ERROR
#define VM_DEBUG_AFTER
#define VM_DEBUG_CHECK
#include "turn_loop.inc"
#undef VM_DEBUG_CHECK
#undef VM_DEBUG_BEGIN
#undef VM_DEBUG_ERROR
#undef VM_DEBUG_AFTER
#undef VM_TURN_FUNCTION
#define VM_TURN_FUNCTION run_debug
#define VM_DEBUG_BEGIN uint32_t debug_work = 0;
#define VM_DEBUG_ERROR (void)interpreter_debug_after(pt, ctx, TURN_ERROR);
#define VM_DEBUG_AFTER                                                                             \
    if (interpreter_debug_after(pt, ctx, next))                                                    \
    {                                                                                              \
        if (next == TURN_FINISHED)                                                                 \
        {                                                                                          \
            *result = TURN_FINISHED;                                                               \
        }                                                                                          \
        else                                                                                       \
        {                                                                                          \
            *result = TURN_WAITING;                                                                \
        }                                                                                          \
        return ERR_OK;                                                                             \
    }                                                                                              \
    if (next == TURN_CONTINUE && debug_work >= D10_INSTRUCTIONS_PER_TURN)                          \
    {                                                                                              \
        next = TURN_READY;                                                                         \
    }
#define VM_DEBUG_CHECK                                                                             \
    if (interpreter_debug_match(pt, ctx, &debug_work))                                             \
    {                                                                                              \
        *result = TURN_WAITING;                                                                    \
        return ERR_OK;                                                                             \
    }
#include "turn_loop.inc"
#undef VM_DEBUG_CHECK
#undef VM_DEBUG_BEGIN
#undef VM_DEBUG_ERROR
#undef VM_DEBUG_AFTER
#undef VM_TURN_FUNCTION
#undef VM_TURN_PARAMETERS
#undef VM_TURN_LIMIT
#undef VM_TURN_POLL
#if defined(SBB_EXPERIMENT_DEADLINE_TIMER) && SBB_EXPERIMENT_DEADLINE_TIMER
#define VM_TURN_PARAMETERS , uint16_t limit, uint8_t preempt
#define VM_TURN_LIMIT limit
#define VM_TURN_POLL                                                                               \
    if (preempt && ctx->instr_count && !(ctx->instr_count & 63u) && hal_deadline_pending())        \
    {                                                                                              \
        ctx->state = PT_READY;                                                                     \
        *result = TURN_READY;                                                                      \
        return ERR_OK;                                                                             \
    }
#define VM_TURN_FUNCTION run_fast_deadline
#define VM_DEBUG_BEGIN
#define VM_DEBUG_ERROR
#define VM_DEBUG_AFTER
#define VM_DEBUG_CHECK
#include "turn_loop.inc"
#undef VM_DEBUG_CHECK
#undef VM_DEBUG_BEGIN
#undef VM_DEBUG_ERROR
#undef VM_DEBUG_AFTER
#undef VM_TURN_FUNCTION
#define VM_TURN_FUNCTION run_debug_deadline
#define VM_DEBUG_BEGIN uint32_t debug_work = 0;
#define VM_DEBUG_ERROR (void)interpreter_debug_after(pt, ctx, TURN_ERROR);
#define VM_DEBUG_AFTER                                                                             \
    if (interpreter_debug_after(pt, ctx, next))                                                    \
    {                                                                                              \
        if (next == TURN_FINISHED)                                                                 \
        {                                                                                          \
            *result = TURN_FINISHED;                                                               \
        }                                                                                          \
        else                                                                                       \
        {                                                                                          \
            *result = TURN_WAITING;                                                                \
        }                                                                                          \
        return ERR_OK;                                                                             \
    }                                                                                              \
    if (next == TURN_CONTINUE && debug_work >= D10_INSTRUCTIONS_PER_TURN)                          \
    {                                                                                              \
        next = TURN_READY;                                                                         \
    }
#define VM_DEBUG_CHECK                                                                             \
    if (interpreter_debug_match(pt, ctx, &debug_work))                                             \
    {                                                                                              \
        *result = TURN_WAITING;                                                                    \
        return ERR_OK;                                                                             \
    }
#include "turn_loop.inc"
#undef VM_DEBUG_CHECK
#undef VM_DEBUG_BEGIN
#undef VM_DEBUG_ERROR
#undef VM_DEBUG_AFTER
#undef VM_TURN_FUNCTION
#undef VM_TURN_PARAMETERS
#undef VM_TURN_LIMIT
#undef VM_TURN_POLL
/* Constant-policy versions of the same loop. No per-instruction dynamic
 * budget/preemption policy branch on the normal timed or priority paths. */
#define VM_TURN_PARAMETERS
#define VM_TURN_LIMIT D10_INSTRUCTIONS_PER_TURN
#define VM_TURN_POLL                                                                               \
    if (ctx->instr_count && !(ctx->instr_count & 63u) && hal_deadline_pending())                   \
    {                                                                                              \
        ctx->state = PT_READY;                                                                     \
        *result = TURN_READY;                                                                      \
        return ERR_OK;                                                                             \
    }
#define VM_TURN_FUNCTION run_fast_preempt
#define VM_DEBUG_BEGIN
#define VM_DEBUG_ERROR
#define VM_DEBUG_AFTER
#define VM_DEBUG_CHECK
#include "turn_loop.inc"
#undef VM_TURN_FUNCTION
#undef VM_TURN_LIMIT
#undef VM_TURN_POLL
#define VM_TURN_FUNCTION run_fast_priority
#define VM_TURN_LIMIT 64u
#define VM_TURN_POLL
#include "turn_loop.inc"
#undef VM_TURN_FUNCTION
#undef VM_TURN_LIMIT
#undef VM_TURN_POLL
#undef VM_TURN_PARAMETERS
#undef VM_DEBUG_CHECK
#undef VM_DEBUG_AFTER
#undef VM_DEBUG_ERROR
#undef VM_DEBUG_BEGIN

ErrorCode interpreter_run_deadline_turn(uint8_t pt, TurnResult *result, uint16_t limit,
                                        uint8_t preempt)
{
    if (!limit || limit > D10_INSTRUCTIONS_PER_TURN)
    {
        return SYS_INVALID_VALUE;
    }
    if (vm_debug_active)
    {
        return run_debug_deadline(pt, result, limit, preempt);
    }
    if (preempt && limit == D10_INSTRUCTIONS_PER_TURN)
    {
        return run_fast_preempt(pt, result);
    }
    if (!preempt && limit == 64u)
    {
        return run_fast_priority(pt, result);
    }
    return run_fast_deadline(pt, result, limit, preempt);
}
#endif
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
/* Same instruction loop and services, with a resumable logical D10 turn.
 * YIELD/wait/trap/debug close the fragment normally. Only a safe budget/pending
 * suspension keeps the logical count, so no instruction or budget is repeated. */
#if defined(SBB_DIAG_R2_CAUSAL_TIMING) && SBB_DIAG_R2_CAUSAL_TIMING
#define CAUSAL_IRQ_OBSERVED() hal_causal_observed()
#else
#define CAUSAL_IRQ_OBSERVED() ((void)0)
#endif
#define VM_TURN_PARAMETERS , uint16_t limit, uint8_t preempt, uint8_t *continuation
#if (defined(SBB_EXPERIMENT_R2_DEADLINE_SAFEPOINTS) && SBB_EXPERIMENT_R2_DEADLINE_SAFEPOINTS) ||   \
    (defined(SBB_EXPERIMENT_R2_ORDINARY_IRQ_PREEMPT) && SBB_EXPERIMENT_R2_ORDINARY_IRQ_PREEMPT) || \
    (defined(SBB_EXPERIMENT_R2_INSTRUCTION_IRQ_POLL_ONLY) &&                                       \
     SBB_EXPERIMENT_R2_INSTRUCTION_IRQ_POLL_ONLY)
#define VM_FRAGMENT_START uint32_t fragment_start = ctx->instr_count;
#define VM_TURN_POLL                                                                               \
    if (preempt && ctx->instr_count != fragment_start && hal_deadline_pending())                   \
    {                                                                                              \
        CAUSAL_IRQ_OBSERVED();                                                                     \
        *continuation = 1;                                                                         \
        ctx->state = PT_READY;                                                                     \
        *result = TURN_READY;                                                                      \
        return ERR_OK;                                                                             \
    }
#else
#define VM_FRAGMENT_START
#define VM_TURN_POLL                                                                               \
    if (preempt && ctx->instr_count &&                                                             \
        !(ctx->instr_count & (SBB_RUNTIME_FRAGMENT_INSTRUCTIONS - 1u)) && hal_deadline_pending())  \
    {                                                                                              \
        CAUSAL_IRQ_OBSERVED();                                                                     \
        *continuation = 1;                                                                         \
        ctx->state = PT_READY;                                                                     \
        *result = TURN_READY;                                                                      \
        return ERR_OK;                                                                             \
    }
#endif
#define VM_TURN_INIT                                                                               \
    if (!*continuation)                                                                            \
    {                                                                                              \
        ctx->instr_count = 0;                                                                      \
    }                                                                                              \
    VM_FRAGMENT_START                                                                              \
    uint32_t stop = ctx->instr_count + limit;                                                      \
    if (stop > D10_INSTRUCTIONS_PER_TURN)                                                          \
    {                                                                                              \
        stop = D10_INSTRUCTIONS_PER_TURN;                                                          \
    }                                                                                              \
    *continuation = 0;
#define VM_TURN_LIMIT stop
#define VM_TURN_EXHAUSTED *continuation = ctx->instr_count < D10_INSTRUCTIONS_PER_TURN;
#if defined(SBB_EXPERIMENT_R2_POST_SERVICE_POLL) && SBB_EXPERIMENT_R2_POST_SERVICE_POLL
#define VM_TURN_SERVICE_POLL                                                                       \
    if (code == OP_SYSCALL && ctx->instr_count < D10_INSTRUCTIONS_PER_TURN &&                      \
        hal_deadline_pending())                                                                    \
    {                                                                                              \
        *continuation = 1;                                                                         \
        ctx->state = PT_READY;                                                                     \
        *result = TURN_READY;                                                                      \
        return ERR_OK;                                                                             \
    }
#endif
#if defined(SBB_EXPERIMENT_DEBUG_FRAGMENT_COLD_SPLIT) && SBB_EXPERIMENT_DEBUG_FRAGMENT_COLD_SPLIT
/* Keep the public dispatcher small; this canonical loop stays in hot RAM. */
static ErrorCode __attribute__((noinline)) run_fast_fragment(uint8_t pt, TurnResult *result,
                                                             uint16_t limit, uint8_t preempt,
                                                             uint8_t *continuation);
#endif
#define VM_TURN_FUNCTION run_fast_fragment
#define VM_DEBUG_BEGIN
#define VM_DEBUG_ERROR
#define VM_DEBUG_AFTER
#define VM_DEBUG_CHECK
#include "turn_loop.inc"
#undef VM_TURN_FUNCTION
#undef VM_DEBUG_BEGIN
#undef VM_DEBUG_ERROR
#undef VM_DEBUG_AFTER
#undef VM_DEBUG_CHECK
static uint32_t fragment_debug_work[MAX_PROTOTHREADS];
#undef VM_TURN_INIT
#define VM_TURN_INIT                                                                               \
    if (!*continuation)                                                                            \
    {                                                                                              \
        ctx->instr_count = 0;                                                                      \
        fragment_debug_work[pt] = 0;                                                               \
    }                                                                                              \
    VM_FRAGMENT_START                                                                              \
    uint32_t stop = ctx->instr_count + limit;                                                      \
    if (stop > D10_INSTRUCTIONS_PER_TURN)                                                          \
    {                                                                                              \
        stop = D10_INSTRUCTIONS_PER_TURN;                                                          \
    }                                                                                              \
    *continuation = 0;
#if defined(SBB_EXPERIMENT_DEBUG_FRAGMENT_COLD_SPLIT) && SBB_EXPERIMENT_DEBUG_FRAGMENT_COLD_SPLIT
/* Keep the same debug loop available without inlining it into the hot loop. */
static ErrorCode __attribute__((noinline)) run_debug_fragment(uint8_t pt, TurnResult *result,
                                                              uint16_t limit, uint8_t preempt,
                                                              uint8_t *continuation);
#endif
#define VM_TURN_FUNCTION run_debug_fragment
#define VM_DEBUG_BEGIN uint32_t debug_work = fragment_debug_work[pt];
#define VM_DEBUG_ERROR (void)interpreter_debug_after(pt, ctx, TURN_ERROR);
#define VM_DEBUG_AFTER                                                                             \
    fragment_debug_work[pt] = debug_work;                                                          \
    if (interpreter_debug_after(pt, ctx, next))                                                    \
    {                                                                                              \
        *continuation = 0;                                                                         \
        if (next == TURN_FINISHED)                                                                 \
        {                                                                                          \
            *result = TURN_FINISHED;                                                               \
        }                                                                                          \
        else                                                                                       \
        {                                                                                          \
            *result = TURN_WAITING;                                                                \
        }                                                                                          \
        return ERR_OK;                                                                             \
    }                                                                                              \
    if (next == TURN_CONTINUE && debug_work >= D10_INSTRUCTIONS_PER_TURN)                          \
    {                                                                                              \
        next = TURN_READY;                                                                         \
    }
#define VM_DEBUG_CHECK                                                                             \
    if (interpreter_debug_match(pt, ctx, &debug_work))                                             \
    {                                                                                              \
        fragment_debug_work[pt] = debug_work;                                                      \
        *continuation = 0;                                                                         \
        *result = TURN_WAITING;                                                                    \
        return ERR_OK;                                                                             \
    }
#include "turn_loop.inc"
#undef VM_TURN_FUNCTION
#ifdef VM_TURN_SERVICE_POLL
#undef VM_TURN_SERVICE_POLL
#endif
#undef VM_TURN_PARAMETERS
#undef VM_TURN_LIMIT
#undef VM_TURN_INIT
#undef VM_TURN_EXHAUSTED
#undef VM_FRAGMENT_START
#undef VM_TURN_POLL
#undef VM_DEBUG_BEGIN
#undef VM_DEBUG_ERROR
#undef VM_DEBUG_AFTER
#undef VM_DEBUG_CHECK

/* A continuation belongs to the same logical turn. Keep its instruction
 * and debug accounting across fragments instead of granting a fresh budget. */
ErrorCode interpreter_run_fragment(uint8_t pt, TurnResult *result, uint16_t limit, uint8_t preempt,
                                   uint8_t *continuation)
{
    if (!continuation || !limit || limit > D10_INSTRUCTIONS_PER_TURN)
    {
        return SYS_INVALID_VALUE;
    }
    if (vm_debug_active)
    {
        return run_debug_fragment(pt, result, limit, preempt, continuation);
    }
    else
    {
        return run_fast_fragment(pt, result, limit, preempt, continuation);
    }
}
#endif
ErrorCode interpreter_run_turn(uint8_t pt, TurnResult *result)
{
    if (vm_debug_active)
    {
        return run_debug(pt, result);
    }
    else
    {
        return run_fast(pt, result);
    }
}

/* Backlog: SCH-02. Scheduler never writes a stack beyond its limit. */
ErrorCode interpreter_resume(uint8_t pt, const uint32_t *values, uint8_t count)
{
    if (pt >= context_count || contexts[pt].state != PT_WAITING || count > 4 ||
        (count != 0 && values == NULL))
    {
        return SYS_INVALID_VALUE;
    }
    ProtothreadContext *ctx = &contexts[pt];
    if ((unsigned)ctx->sp + count > VM_STACK_CELLS)
    {
        (void)trap(pt, ctx, VM_STACK, ctx->pc);
        return VM_STACK;
    }
    if (count)
    {
        memcpy(ctx->result, values, count * sizeof *values);
        memcpy(ctx->stack + ctx->sp, values, count * sizeof *values);
    }
#if defined(SBB_DIAG_DEADLINE_TRACE) && SBB_DIAG_DEADLINE_TRACE
    if (pt == 0 && ctx->wait_reason == WAIT_TIME)
    {
        hal_deadline_trace_ready();
    }
#endif
#if defined(SBB_DIAG_R2_CAUSAL_TIMING) && SBB_DIAG_R2_CAUSAL_TIMING
    if (pt == 0 && ctx->wait_reason == WAIT_TIME)
    {
        hal_causal_ready();
    }
#endif
#if defined(SBB_DIAG_TIMER_PERF) && SBB_DIAG_TIMER_PERF
    if (pt == 0 && ctx->wait_reason == WAIT_TIME)
    {
        sbb_perf_ready_due = (uint32_t)ctx->wake_us;
        sbb_perf_ready = 1;
    }
#endif
#if defined(SBB_DIAG_TIMER_RESIDUAL_MINI) && SBB_DIAG_TIMER_RESIDUAL_MINI
    if (pt == 0 && ctx->wait_reason == WAIT_TIME)
    {
        hal_timer_mini_ready((uint32_t)ctx->wake_us);
    }
#endif
    ctx->sp += count;
    ctx->result_count = count;
    ctx->wait_reason = WAIT_NONE;
    ctx->wake_us = 0;
    ctx->operation_id = 0;
    ctx->state = PT_READY;
    return ERR_OK;
}

/* Backlog: SCH-04. */
ErrorCode interpreter_autostart(uint8_t pt, uint8_t *enabled)
{
    if (pt >= context_count || enabled == NULL)
    {
        return SYS_INVALID_VALUE;
    }
    const ProtothreadContext *ctx = &contexts[pt];
    *enabled = ctx->device != VM_NO_DEVICE ||
               (package.chapters[ctx->chapter * CHAPTER_ENTRY + 1] & CHAPTER_FLAG_AUTOSTART);
    return ERR_OK;
}

/* VM-05/SCH-03: one id per outstanding operation, including timed-out HAL
 * work until its completion/cancellation is acknowledged. Runtime owns it. */
ErrorCode interpreter_begin_operation(uint8_t pt, uint32_t timeout_us, uint16_t *id)
{
    ProtothreadContext *ctx;
    if (!timeout_us || !id || interpreter_context(pt, &ctx) != ERR_OK)
    {
        return SYS_INVALID_VALUE;
    }
    if ((ctx->state != PT_READY && ctx->state != PT_RUNNING) || ctx->operation_id)
    {
        return PRG_STATE_NOT_ALLOWED;
    }

    for (unsigned attempt = 0; attempt < 0x7fffu; attempt++)
    {
        uint16_t candidate = next_operation;
        if (candidate == 0x7fff)
        {
            next_operation = 1;
        }
        else
        {
            next_operation = candidate + 1;
        }
        uint8_t mask = (uint8_t)(1u << (candidate & 7u));
        if (pending_operations[candidate >> 3] & mask)
        {
            continue;
        }
        pending_operations[candidate >> 3] |= mask;
        *id = ctx->operation_id = candidate;
        ctx->wait_reason = WAIT_OPERATION;
        ctx->wake_us = hal_time_us() + timeout_us;
        ctx->result_count = 2;
        ctx->state = PT_WAITING;
        return ERR_OK;
    }
    return PRG_LIMITS;
}

ErrorCode interpreter_release_operation(uint16_t id)
{
    if (id == 0 || id >= 0x8000u)
    {
        return SYS_INVALID_VALUE;
    }
    pending_operations[id >> 3] &= (uint8_t)~(1u << (id & 7u));
    return ERR_OK;
}

/* PRG-03/04: old HAL operations remain reserved until completion/cancel. */
ErrorCode interpreter_unload(void)
{
#if defined(SBB_DIAG_NATIVE_TIMER_PHASE) && SBB_DIAG_NATIVE_TIMER_PHASE
    hal_native_timer_stop();
#endif

#if defined(SBB_DIAG_TIMER_PERF) && SBB_DIAG_TIMER_PERF
    hal_timer_perf_stop();
#endif
#if defined(SBB_DIAG_FLASH_CACHE_PROBE) && SBB_DIAG_FLASH_CACHE_PROBE
    hal_flash_cache_probe_freeze();
#endif

    VM_STATUS_DIRTY();
#if defined(SBB_EXPERIMENT_VM_BUS_RETRY) && SBB_EXPERIMENT_VM_BUS_RETRY
    interpreter_cancel_bus_retries();
#endif
#if defined(SBB_DIAG_DEADLINE_TRACE) && SBB_DIAG_DEADLINE_TRACE
    hal_deadline_trace_cancel();
#endif
    interpreter_debug_new_program();
    (void)io_access_load(NULL, 0);
    memset(&package, 0, sizeof package);
    memset(contexts, 0, sizeof contexts);
    memset(pt_subscriber, NO_SUBSCRIBER, sizeof pt_subscriber);
    memset(globals, 0, sizeof globals);
    context_count = 0;
#if defined(SBB_EXPERIMENT_VM_CODE_PSRAM) && SBB_EXPERIMENT_VM_CODE_PSRAM
    return retireCodeMirror();
#else
    return ERR_OK;
#endif
}
