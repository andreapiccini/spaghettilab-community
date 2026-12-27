/* VM-03/DBG-01: same execution semantics; instantiated with/without debug. */
#ifndef VM_TURN_INIT
#define VM_TURN_INIT ctx->instr_count = 0;
#define VM_TURN_DEFAULT_INIT
#endif
#ifndef VM_TURN_EXHAUSTED
#define VM_TURN_EXHAUSTED
#define VM_TURN_DEFAULT_EXHAUSTED
#endif
static ErrorCode VM_TURN_FUNCTION(uint8_t pt, TurnResult *result VM_TURN_PARAMETERS)
{
    if (result == NULL || pt >= context_count || contexts[pt].state != PT_READY)
    {
        return SYS_INVALID_VALUE;
    }
    ProtothreadContext *ctx = &contexts[pt];
    const uint32_t start = chapterCodeOffset(ctx->chapter);
    const uint32_t end = start + chapterCodeSize(ctx->chapter);
#if defined(SBB_DIAG_DEADLINE_TRACE) && SBB_DIAG_DEADLINE_TRACE
    if (pt == 0)
    {
        hal_deadline_trace_resume(); /* Before the first instruction after wait. */
    }
#endif
#if defined(SBB_DIAG_R2_CAUSAL_TIMING) && SBB_DIAG_R2_CAUSAL_TIMING
    if (pt == 0)
    {
        hal_causal_entry();
    }
#endif
    ctx->state = PT_RUNNING;
    VM_TURN_INIT
    VM_DEBUG_BEGIN

    for (;;)
    {
        if (ctx->instr_count >= VM_TURN_LIMIT)
        {
            VM_TURN_EXHAUSTED
            ctx->state = PT_READY;
            *result = TURN_READY;
            return ERR_OK;
        }
        VM_TURN_POLL
        const uint32_t at = ctx->pc;
        if (at < start || at >= end)
        {
            *result = trap(pt, ctx, VM_OUT_OF_BOUNDS, at);
            VM_DEBUG_ERROR
            return ERR_OK;
        }
        VM_DEBUG_CHECK
        const uint8_t code = package.code[at];
#if defined(SBB_EXPERIMENT_R2_OPERAND_CACHE) && SBB_EXPERIMENT_R2_OPERAND_CACHE
        const uint8_t operand_bytes = operandLengths[code];
#else
        const uint8_t operand_bytes = opcode_table[code].operand_bytes;
#endif
        if (operand_bytes == OPCODE_INVALID || at + 1u + operand_bytes > end)
        {
            *result = trap(pt, ctx, VM_INVALID_CODE, at);
            VM_DEBUG_ERROR
            return ERR_OK;
        }
        const uint8_t *operands = &package.code[at + 1u];
        ctx->pc = at + 1u + operand_bytes;
        ctx->instr_count++;
        TurnResult next = TURN_CONTINUE;
        ErrorCode err = ERR_OK;
#if defined(SBB_DIAG_TIMER_RESIDUAL_MINI) && SBB_DIAG_TIMER_RESIDUAL_MINI &&                       \
    !defined(SBB_DIAG_MINI_PREFIX)
        hal_timer_mini_phase(0x04000004u | ((uint32_t)pt << 16) | ((uint32_t)code << 8));
#endif
        switch (code)
        {
            case OP_YIELD:
                next = TURN_READY;
                break;
            case OP_HALT:
                next = TURN_FINISHED;
                break;
            case OP_JMP:
            case OP_JZ:
            case OP_JNZ:
            case OP_CALL:
            case OP_RET:
                err = run_control(ctx, code, operands, &next);
                break;
            case OP_SYSCALL:
#if defined(SBB_DIAG_R2_SYSCALL_CONTEXT_TRACE) && SBB_DIAG_R2_SYSCALL_CONTEXT_TRACE
                hal_deadline_syscall_enter(pt, at, rd16(operands));
#endif
#if defined(SBB_DIAG_R2_LATENCY_LIGHT) && SBB_DIAG_R2_LATENCY_LIGHT
                hal_latency_light_span(0x10000u + rd16(operands));
#endif
                err = run_service(ctx, rd16(operands), &next);
#if defined(SBB_DIAG_R2_LATENCY_LIGHT) && SBB_DIAG_R2_LATENCY_LIGHT
                hal_latency_light_span(405);
#endif
#if defined(SBB_DIAG_R2_SYSCALL_CONTEXT_TRACE) && SBB_DIAG_R2_SYSCALL_CONTEXT_TRACE
                hal_deadline_syscall_exit(); /* Before all error/wait/debug exits. */
#endif
                break;
            default:
                err = run_local(ctx, code, operands);
                break;
        }
        if (err != ERR_OK)
        {
            *result = trap(pt, ctx, err, at);
            VM_DEBUG_ERROR
            return ERR_OK;
        }
        VM_DEBUG_AFTER
        if (next != TURN_CONTINUE)
        {
            if (next == TURN_READY)
            {
                ctx->state = PT_READY;
            }
            else
            {
                if (next == TURN_WAITING)
                {
                    ctx->state = PT_WAITING;
                }
                else
                {
                    ctx->state = PT_DONE;
                }
            }
            if (ctx->state == PT_DONE)
            {
                VM_STATUS_DIRTY();
            }
            *result = next;
            return ERR_OK;
        }
#ifdef VM_TURN_SERVICE_POLL
        VM_TURN_SERVICE_POLL
#endif
    }
}

#ifdef VM_TURN_DEFAULT_INIT
#undef VM_TURN_INIT
#undef VM_TURN_DEFAULT_INIT
#endif
#ifdef VM_TURN_DEFAULT_EXHAUSTED
#undef VM_TURN_EXHAUSTED
#undef VM_TURN_DEFAULT_EXHAUSTED
#endif
