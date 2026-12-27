/** Runtime-owned VM breakpoint machinery. Backlog: DBG-01, D19. */
#include <string.h>
#include <stdatomic.h>
#include "interpreter_private.h"
#include "isa.h"
#include "diagnostics.h"
#include "system_tables.h"
#include "error_codes.h"
static Breakpoint points[16];
static uint16_t enabled;
static uint16_t warned;
static DebugHook hook;
static uint8_t stopped_bp[MAX_PROTOTHREADS];
static uint8_t skip_once[MAX_PROTOTHREADS];
static uint32_t skip_pc[MAX_PROTOTHREADS];
uint8_t vm_debug_active;
static atomic_uint program_epoch;

uint32_t interpreter_program_epoch(void)
{
    return atomic_load(&program_epoch);
}

void interpreter_debug_new_program(void)
{
    interpreter_clear_debug();
    atomic_fetch_add(&program_epoch, 1);
}

static void activity(void)
{
    vm_debug_active = enabled != 0;

    for (unsigned i = 0; i < context_count; i++)
    {
        if (contexts[i].debug_flags || skip_once[i])
        {
            vm_debug_active = 1;
        }
    }
}

void interpreter_clear_debug(void)
{
    enabled = warned = 0;
    memset(points, 0, sizeof points);
    memset(stopped_bp, 0, sizeof stopped_bp);
    memset(skip_once, 0, sizeof skip_once);

    for (unsigned i = 0; i < context_count; i++)
    {
        contexts[i].debug_flags = 0;
    }
    vm_debug_active = 0;
}

ErrorCode interpreter_set_debug_hook(DebugHook callback)
{
    hook = callback;
    return ERR_OK;
}

ErrorCode interpreter_is_instruction_start(uint8_t pt, uint32_t pc)
{
    if (pt >= context_count || !package.code)
    {
        return DBG_INVALID_POSITION;
    }
    uint32_t start = chapterCodeOffset(contexts[pt].chapter);
    uint32_t end = start + chapterCodeSize(contexts[pt].chapter);
    if (pc < start || pc >= end)
    {
        return DBG_INVALID_POSITION;
    }

    for (uint32_t at = start; at < end;)
    {
        uint8_t n = opcode_table[package.code[at]].operand_bytes;
        if (n == OPCODE_INVALID || at + 1u + n > end)
        {
            return DBG_INVALID_POSITION;
        }
        if (at == pc)
        {
            return ERR_OK;
        }
        at += 1u + n;
    }
    return DBG_INVALID_POSITION;
}

ErrorCode interpreter_set_breakpoint(const Breakpoint *bp)
{
    if (!bp || bp->id >= 16)
    {
        return DBG_INVALID_POSITION;
    }
    ErrorCode err = interpreter_is_instruction_start(bp->protothread, bp->pc);
    if (err != ERR_OK)
    {
        return err;
    }
    err = interpreter_validate_condition(bp->condition, bp->condition_len);
    if (err != ERR_OK)
    {
        return err;
    }
    points[bp->id] = *bp;
    points[bp->id].count = 0;
    warned &= (uint16_t)~(1u << bp->id);
    enabled |= (uint16_t)(1u << bp->id);
    activity();
    return ERR_OK;
}

ErrorCode interpreter_remove_breakpoint(uint8_t id)
{
    if (id >= 16 || !(enabled & (1u << id)))
    {
        return DBG_INVALID_POSITION;
    }
    enabled &= (uint16_t)~(1u << id);
    memset(&points[id], 0, sizeof points[id]);
    activity();
    return ERR_OK;
}

uint8_t interpreter_debug_match(uint8_t pt, ProtothreadContext *ctx, uint32_t *work)
{
    if (ctx->debug_flags & 1u)
    {
        ctx->state = PT_READY;
        return 1;
    }
    if (ctx->debug_flags & 2u)
    {
        return 0; /* a Step always executes its one instruction */
    }
    if (skip_once[pt])
    {
        skip_once[pt] = 0;
        activity();
        if (skip_pc[pt] == ctx->pc)
        {
            return 0;
        }
    }
#if defined(SBB_EXPERIMENT_VM_BUS_RETRY) && SBB_EXPERIMENT_VM_BUS_RETRY
    /* Explicit pause/step above still apply. Do not recount a begun syscall. */
    if (vm_bus_retry_mask & (UINT32_C(1) << pt))
    {
        return 0;
    }
#endif
    for (unsigned i = 0; i < 16; i++)
    {
        if ((enabled & (1u << i)) && points[i].protothread == pt && points[i].pc == ctx->pc)
        {
            Breakpoint *point = &points[i];
            int32_t truth;
            ++*work;
            if (vm_eval_verified_condition(
                    pt, point->condition, point->condition_len, &truth, work) != ERR_OK)
            {
                if (!(warned & (1u << i)))
                {
                    diagnostics_log(LOG_WARNING,
                                    LOG_SOURCE_DEBUG_CONTROL,
                                    DBG_INVALID_CONDITION,
                                    pt,
                                    (int32_t)ctx->pc);
                }
                warned |= (uint16_t)(1u << i);
                continue;
            }
            warned &= (uint16_t)~(1u << i);
            if (!truth)
            {
                continue;
            }
            if (point->count < UINT16_MAX)
            {
                point->count++;
            }
            if (point->count < point->count_target)
            {
                continue;
            }
            if (point->log_only)
            {
                diagnostics_log(LOG_INFO,
                                LOG_SOURCE_DEBUG_CONTROL,
                                LOG_MSG_BREAKPOINT_HIT,
                                pt,
                                (int32_t)ctx->pc);
                continue;
            }
            stopped_bp[pt] = 1;
            ctx->debug_flags |= 1;
            ctx->state = PT_READY;
            if (hook)
            {
                hook(pt, ctx->pc, (uint8_t)i);
            }
            return 1;
        }
    }
    return 0;
}

/* DBG-03: flags are orthogonal to the scheduler's actual wait/terminal state. */
void interpreter_debug_reset(uint8_t pt)
{
    stopped_bp[pt] = skip_once[pt] = 0;
    activity();
}

static ErrorCode pauseContext(uint8_t pt, uint8_t reason)
{
    if (pt >= context_count)
    {
        return DBG_INVALID_POSITION;
    }
    ProtothreadContext *ctx = &contexts[pt];
    if (ctx->state != PT_READY && ctx->state != PT_WAITING)
    {
        return PRG_STATE_NOT_ALLOWED;
    }
    if (ctx->debug_flags & 1u)
    {
        return ERR_OK;
    }
    ctx->debug_flags = 1;
    stopped_bp[pt] = skip_once[pt] = 0;
    activity();
    if (hook)
    {
        hook(pt, ctx->pc, reason);
    }
    return ERR_OK;
}

ErrorCode interpreter_debug_watch_pause(uint8_t pt)
{
    return pauseContext(pt, DEBUG_HOOK_WATCH);
}

ErrorCode interpreter_debug_control(uint8_t pt, DebugCommand command)
{
    if (pt >= context_count)
    {
        return DBG_INVALID_POSITION;
    }
    if ((unsigned)command > DEBUG_STEP)
    {
        return SYS_INVALID_VALUE;
    }
    ProtothreadContext *ctx = &contexts[pt];
    if (ctx->state != PT_READY && ctx->state != PT_WAITING)
    {
        return PRG_STATE_NOT_ALLOWED;
    }
    if (command == DEBUG_PAUSE)
    {
        return pauseContext(pt, DEBUG_HOOK_PAUSE);
    }
    else if (command == DEBUG_STEP)
    {
        if (!(ctx->debug_flags & 1u))
        {
            return PRG_STATE_NOT_ALLOWED;
        }
        ctx->debug_flags = 2;
        stopped_bp[pt] = skip_once[pt] = 0;
        activity();
    }
    else
    {
        if ((ctx->debug_flags & 1u) && stopped_bp[pt])
        {
            skip_once[pt] = 1;
            skip_pc[pt] = ctx->pc;
        }
        stopped_bp[pt] = 0;
        ctx->debug_flags = 0;
        activity();
        /* A pending skip also requires the debug instantiation for one turn. */
        if (skip_once[pt])
        {
            vm_debug_active = 1;
        }
    }
    return ERR_OK;
}

uint8_t interpreter_debug_after(uint8_t pt, ProtothreadContext *ctx, TurnResult next)
{
    if (!(ctx->debug_flags & 2u))
    {
        return 0;
    }
#if defined(SBB_EXPERIMENT_VM_BUS_RETRY) && SBB_EXPERIMENT_VM_BUS_RETRY
    if (vm_bus_retry_mask & (UINT32_C(1) << pt))
    {
        return 0; /* Step waits for commit. */
    }
#endif
    ctx->debug_flags = 1;
    stopped_bp[pt] = skip_once[pt] = 0;
    if (next == TURN_ERROR)
    {
        ctx->state = PT_ERROR;
    }
    else
    {
        if (next == TURN_FINISHED)
        {
            ctx->state = PT_DONE;
        }
        else
        {
            if (next == TURN_WAITING)
            {
                ctx->state = PT_WAITING;
            }
            else
            {
                ctx->state = PT_READY;
            }
        }
    }
    if (ctx->state == PT_DONE || ctx->state == PT_ERROR)
    {
        VM_STATUS_DIRTY();
    }
    activity();
    if (hook)
    {
        hook(pt, ctx->pc, DEBUG_HOOK_STEP);
    }
    return 1;
}

ErrorCode interpreter_debug_snapshot(uint8_t pt, InterpreterVariables *snapshot)
{
    if (!snapshot)
    {
        return SYS_INVALID_VALUE;
    }
    if (pt >= context_count)
    {
        return DBG_INVALID_POSITION;
    }
    const ProtothreadContext *ctx = &contexts[pt];
    if (!(ctx->debug_flags & 1u) && ctx->state != PT_DONE && ctx->state != PT_ERROR)
    {
        return PRG_STATE_NOT_ALLOWED;
    }
    if (ctx->sp > VM_STACK_CELLS)
    {
        return VM_STACK;
    }
    memset(snapshot, 0, sizeof *snapshot);
    snapshot->sp = ctx->sp;
    snapshot->state = ctx->state;
    snapshot->debug_flags = ctx->debug_flags;
    snapshot->pc = ctx->pc;
    snapshot->error = ctx->error_code;
    snapshot->error_pc = ctx->error_pc;
    memcpy(snapshot->stack, ctx->stack, ctx->sp * sizeof *ctx->stack);
    memcpy(snapshot->locals, ctx->locals, sizeof ctx->locals);
    memcpy(snapshot->globals, globals, sizeof globals);
    return ERR_OK;
}
