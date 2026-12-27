/**
 * @file ops_local.c
 * @brief Local instructions of the interpreter (manual 7.7 "Istruzioni").
 *
 * Backlog: VM-02. Stack cells are 32-bit and untyped: reals are moved
 * between uint32_t and float with memcpy (never pointer casts); integer
 * add / sub / mul / neg are computed in uint32_t so wrap-around is defined
 * C, then read back as int32_t. The stack is checked BEFORE any change, so
 * on error the context is left as it was (the trap shows the real state).
 */
#include <stdint.h>
#include <string.h>

#include "interpreter_private.h"
#include "isa.h"

/* Stack check before the instruction: pops cells taken, pushes cells left. */
static ErrorCode need(const ProtothreadContext *ctx, unsigned pops, unsigned pushes)
{
    if (ctx->sp < pops || ctx->sp - pops + pushes > VM_STACK_CELLS)
    {
        return VM_STACK;
    }
    return ERR_OK;
}

/* Top cells, without popping: a = second from top, b = top. */
#define TOP(n) (ctx->stack[ctx->sp - 1u - (n)])

/* Backlog: VM-02. Buffer reference (index) -> buffer, or NULL. */
static const VmBuffer *bufferOf(uint32_t ref)
{
    if (ref >= package.nBuffers || ref >= VM_MAX_BUFFERS)
    {
        return NULL;
    }
    return &buffers[ref];
}

/* Backlog: VM-02. */
#if defined(SBB_EXPERIMENT_FLASH_LOCAL_IRAM) && SBB_EXPERIMENT_FLASH_LOCAL_IRAM
static ErrorCode run_local_other(ProtothreadContext *, uint8_t, const uint8_t *);

ErrorCode run_local(ProtothreadContext *ctx, uint8_t code, const uint8_t *operands)
{
    ErrorCode err;
    switch (code)
    {
#include "ops_local_fast.inc"
        default:
            return run_local_other(ctx, code, operands);
    }
}

#define SBB_LOCAL_ENTRY static __attribute__((noinline)) ErrorCode run_local_other
#else
#define SBB_LOCAL_ENTRY ErrorCode run_local
#endif
SBB_LOCAL_ENTRY(ProtothreadContext *ctx, uint8_t code, const uint8_t *operands)
{
    ErrorCode err;
    switch (code)
    {
#if !defined(SBB_EXPERIMENT_FLASH_LOCAL_IRAM) || !SBB_EXPERIMENT_FLASH_LOCAL_IRAM
#define SBB_LOCAL_FAST_PUSH_ONLY
#include "ops_local_fast.inc"
#undef SBB_LOCAL_FAST_PUSH_ONLY
#endif
        case OP_PUSH_K:
        {
            const uint16_t k = rd16(operands);
            if (k >= package.nConstants)
            {
                return VM_OUT_OF_BOUNDS;
            }
            return push(ctx, rd32(package.constants + k * CONSTANT_ENTRY + 4));
        }
        case OP_PUSH_B:
        {
            const uint16_t b = rd16(operands);
            if (bufferOf(b) == NULL)
            {
                return VM_OUT_OF_BOUNDS;
            }
            return push(ctx, b);
        }
        case OP_DUP:
            if ((err = need(ctx, 1, 2)) != ERR_OK)
            {
                return err;
            }
            ctx->stack[ctx->sp] = TOP(0);
            ctx->sp++;
            return ERR_OK;
        case OP_DROP:
            if ((err = need(ctx, 1, 0)) != ERR_OK)
            {
                return err;
            }
            ctx->sp--;
            return ERR_OK;
        case OP_SWAP:
        {
            if ((err = need(ctx, 2, 2)) != ERR_OK)
            {
                return err;
            }
            const uint32_t t = TOP(0);
            TOP(0) = TOP(1);
            TOP(1) = t;
            return ERR_OK;
        }
#if !defined(SBB_EXPERIMENT_FLASH_LOCAL_IRAM) || !SBB_EXPERIMENT_FLASH_LOCAL_IRAM
#define SBB_LOCAL_FAST_ACCESS_ONLY
#include "ops_local_fast.inc"
#undef SBB_LOCAL_FAST_ACCESS_ONLY
#endif
        case OP_ADD_I:
        case OP_SUB_I:
        case OP_MUL_I:
        case OP_DIV_I:
        case OP_MOD_I:
        case OP_NEG_I:
        case OP_EQ_I:
        case OP_NE_I:
        case OP_LT_I:
        case OP_LE_I:
        case OP_AND:
        case OP_OR:
        case OP_XOR:
        case OP_SHL:
        case OP_SHR:
        case OP_NOT:
        case OP_ADD_F:
        case OP_SUB_F:
        case OP_MUL_F:
        case OP_DIV_F:
        case OP_NEG_F:
        case OP_EQ_F:
        case OP_NE_F:
        case OP_LT_F:
        case OP_LE_F:
        case OP_I2F:
        case OP_F2I:
        {
            unsigned pops = opcode_table[code].pops;
            if ((err = need(ctx, pops, 1)) != ERR_OK)
            {
                return err;
            }
            unsigned base = ctx->sp - pops;
            uint32_t value;
            uint32_t selectedB;
            if (pops == 2)
            {
                selectedB = ctx->stack[base + 1];
            }
            else
            {
                selectedB = 0;
            }
            err = vm_scalar(code, ctx->stack[base], selectedB, &value);
            if (err != ERR_OK)
            {
                return err;
            }
            ctx->stack[base] = value;
            ctx->sp = (uint8_t)(base + 1);
            return ERR_OK;
        }
        case OP_BUF_GET:
        {
            if ((err = need(ctx, 2, 1)) != ERR_OK)
            {
                return err;
            }
            const VmBuffer *buf = bufferOf(TOP(1));
            const uint32_t i = TOP(0);
            if (buf == NULL || i >= buf->size)
            {
                return VM_OUT_OF_BOUNDS;
            }
            ctx->sp--;
            TOP(0) = buf->data[i];
            return ERR_OK;
        }
        case OP_BUF_SET:
        {
            if ((err = need(ctx, 3, 0)) != ERR_OK)
            {
                return err;
            }
            const VmBuffer *buf = bufferOf(TOP(2));
            const uint32_t i = TOP(1);
            if (buf == NULL || i >= buf->size)
            {
                return VM_OUT_OF_BOUNDS;
            }
            buf->data[i] = (uint8_t)TOP(0);
            ctx->sp -= 3;
            return ERR_OK;
        }
        case OP_BUF_LEN:
        {
            if ((err = need(ctx, 1, 1)) != ERR_OK)
            {
                return err;
            }
            const VmBuffer *buf = bufferOf(TOP(0));
            if (buf == NULL)
            {
                return VM_OUT_OF_BOUNDS;
            }
            TOP(0) = buf->size;
            return ERR_OK;
        }
        default:
            return VM_INVALID_CODE;
    }
}
