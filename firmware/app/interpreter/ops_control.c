/**
 * @file ops_control.c
 * @brief Jumps, calls and returns (manual 7.7). Backlog: VM-03 (stub), VM-04.
 *
 * Targets were verified at load time (PRG-02); a wrong one is still caught
 * cheaply here (function index) or by interpreter_run_turn (pc outside the
 * chapter -> VM_OUT_OF_BOUNDS). Return addresses live in their own stack
 * (8 levels, D86), never on the value stack; locals are shared by all the
 * functions of the protothread.
 */
#include "interpreter_private.h"
#include "isa.h"

#define FUNCTION_ENTRY_CHAPTER 0u
#define FUNCTION_ENTRY_OFFSET 4u

/* Backlog: VM-04. ctx->pc already points to the next instruction. */
ErrorCode run_control(ProtothreadContext *ctx, uint8_t code, const uint8_t *operands,
                      TurnResult *result)
{
    uint32_t v;
    ErrorCode err;
    switch (code)
    {
        case OP_JMP:
            ctx->pc += (uint32_t)(int32_t)(int16_t)rd16(operands);
            return ERR_OK;
        case OP_JZ:
        case OP_JNZ:
            if ((err = pop(ctx, &v)) != ERR_OK)
            {
                return err;
            }
            if ((v == 0) == (code == OP_JZ))
            {
                ctx->pc += (uint32_t)(int32_t)(int16_t)rd16(operands);
            }
            return ERR_OK;
        case OP_CALL:
        {
            const uint16_t f = rd16(operands);
            if (f >= package.n_functions)
            {
                return VM_OUT_OF_BOUNDS;
            }
            const uint8_t *entry = package.functions + f * FUNCTION_ENTRY;
            if (rd16(entry + FUNCTION_ENTRY_CHAPTER) != ctx->chapter)
            {
                return VM_OUT_OF_BOUNDS;
            }
            if (ctx->rsp >= VM_RETURN_LEVELS)
            {
                return VM_NESTING;
            }
            ctx->return_stack[ctx->rsp++] = ctx->pc;
            ctx->pc = chapterCodeOffset(ctx->chapter) + rd32(entry + FUNCTION_ENTRY_OFFSET);
            return ERR_OK;
        }
        case OP_RET:
            if (ctx->rsp == 0)
            {
                *result = TURN_FINISHED; /* RET without caller: protothread done */
            }
            else
            {
                ctx->pc = ctx->return_stack[--ctx->rsp];
            }
            return ERR_OK;
        default:
            return VM_INVALID_CODE;
    }
}
