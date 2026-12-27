/** Bounded read-only condition expressions. Backlog: DBG-02; manual 7.7.
 * Operands are self-contained in eight scratch cells: LOAD_L/G expose the
 * selected PT's read-only values, never its live operand stack or stores. */
#include <string.h>
#include "interpreter_private.h"
#include "isa.h"
#define CELLS 8u

static int scalar(uint8_t op)
{
    return (op >= OP_ADD_I && op <= OP_NEG_I) || (op >= OP_ADD_F && op <= OP_F2I) ||
           (op >= OP_EQ_I && op <= OP_SHR);
}

static int allowed(uint8_t op)
{
    return op == OP_PUSH_I8 || op == OP_PUSH_I32 || op == OP_PUSH_F32 || op == OP_PUSH_K ||
           op == OP_PUSH_B || op == OP_LOAD_L || op == OP_LOAD_G || scalar(op) || op == OP_JMP ||
           op == OP_JZ || op == OP_JNZ || op == OP_HALT;
}

ErrorCode interpreter_validate_condition(const uint8_t *code, uint8_t len)
{
    if (len > 64 || (!code && len))
    {
        return DBG_INVALID_CONDITION;
    }
    if (!len)
    {
        return ERR_OK;
    }
    uint8_t starts[65] = {0};
    uint16_t depths[65] = {1};
    starts[len] = 1;

    /* Decode all bytes, including dead branches, before considering flow. */
    for (unsigned pc = 0; pc < len;)
    {
        uint8_t op = code[pc];
        uint8_t n = opcode_table[op].operand_bytes;
        if (n == OPCODE_INVALID || !allowed(op) || pc + 1u + n > len)
        {
            return DBG_INVALID_CONDITION;
        }
        const uint8_t *arg = code + pc + 1;
        if ((op == OP_LOAD_L && arg[0] >= VM_LOCALS) ||
            (op == OP_PUSH_K && rd16(arg) >= package.nConstants) ||
            (op == OP_PUSH_B && rd16(arg) >= package.nBuffers))
        {
            return DBG_INVALID_CONDITION;
        }
        starts[pc] = 1;
        pc += 1u + n;
    }

    for (unsigned pc = 0; pc < len; pc += 1u + opcode_table[code[pc]].operand_bytes)
    {
        uint8_t op = code[pc];
        unsigned next = pc + 1u + opcode_table[op].operand_bytes;
        unsigned jump = 0;
        if (op == OP_JMP || op == OP_JZ || op == OP_JNZ)
        {
            int32_t offset = (int16_t)rd16(code + pc + 1);
            if (offset < 0 || (jump = next + (uint32_t)offset) > len || !starts[jump])
            {
                return DBG_INVALID_CONDITION;
            }
        }
        unsigned pops = opcode_table[op].pops;
        unsigned pushes = opcode_table[op].pushes;

        for (unsigned depth = 0; depth <= CELLS; depth++)
        {
            if (depths[pc] & (1u << depth))
            {
                if (depth < pops || depth - pops + pushes > CELLS)
                {
                    return DBG_INVALID_CONDITION;
                }
                unsigned after = depth - pops + pushes;
                if (op == OP_HALT)
                {
                    if (!depth)
                    {
                        return DBG_INVALID_CONDITION;
                    }
                    continue;
                }
                if (op == OP_JMP || op == OP_JZ || op == OP_JNZ)
                {
                    depths[jump] |= (uint16_t)(1u << after);
                }
                if (op != OP_JMP)
                {
                    depths[next] |= (uint16_t)(1u << after);
                }
            }
        }
    }
    if (depths[len] & 1u)
    {
        return DBG_INVALID_CONDITION;
    }
    return ERR_OK;
}

/* Caller has verified every instruction/edge/index. Still bound execution and
 * stack accesses locally, so data-dependent errors cannot trap the real PT. */
ErrorCode vm_eval_verified_condition(uint8_t pt, const uint8_t *code, uint8_t len, int32_t *result,
                                     uint32_t *work)
{
    uint32_t stack[CELLS];
    unsigned sp = 0;
    unsigned pc = 0;
    unsigned steps = 0;
    *result = 0;
    if (!len)
    {
        *result = 1;
        return ERR_OK;
    }

    while (pc < len && steps++ < 64)
    {
        ++*work;
        uint8_t op = code[pc];
        const uint8_t *arg = code + pc + 1;
        unsigned next = pc + 1u + opcode_table[op].operand_bytes;
        if (op == OP_HALT)
        {
            break;
        }
        unsigned pops = opcode_table[op].pops;
        unsigned pushes = opcode_table[op].pushes;
        if (sp < pops || sp - pops + pushes > CELLS)
        {
            return DBG_INVALID_CONDITION;
        }
        uint32_t value = 0;
        unsigned base = sp - pops;
        if (op == OP_JMP || op == OP_JZ || op == OP_JNZ)
        {
            if (op == OP_JMP || ((stack[--sp] == 0) == (op == OP_JZ)))
            {
                next += (uint16_t)rd16(arg);
            }
        }
        else if (scalar(op))
        {
            int conditionMatches;
            if (pops == 2)
            {
                conditionMatches =
                    (vm_scalar(op, stack[base], stack[base + 1], &value) != ERR_OK) != 0;
            }
            else
            {
                conditionMatches = (vm_scalar(op, stack[base], 0, &value) != ERR_OK) != 0;
            }
            if (conditionMatches)
            {
                return DBG_INVALID_CONDITION;
            }
            stack[base] = value;
            sp = base + 1;
        }
        else
        {
            switch (op)
            {
                case OP_PUSH_I8:
                    value = (uint32_t)(int32_t)(int8_t)arg[0];
                    break;
                case OP_PUSH_I32:
                case OP_PUSH_F32:
                    value = rd32(arg);
                    break;
                case OP_PUSH_K:
                    value = rd32(package.constants + CONSTANT_ENTRY * rd16(arg) + 4);
                    break;
                case OP_PUSH_B:
                    value = rd16(arg);
                    break;
                case OP_LOAD_L:
                    value = contexts[pt].locals[arg[0]];
                    break;
                case OP_LOAD_G:
                    value = globals[arg[0]];
                    break;
                default:
                    return DBG_INVALID_CONDITION;
            }
            stack[sp++] = value;
        }
        pc = next;
    }
    if (!sp || steps > 64)
    {
        return DBG_INVALID_CONDITION;
    }
    *result = (int32_t)stack[sp - 1];
    return ERR_OK;
}

ErrorCode interpreter_eval_condition(uint8_t pt, const uint8_t *code, uint8_t len, int32_t *result)
{
    if (!result)
    {
        return SYS_INVALID_VALUE;
    }
    *result = 0;
    if (pt >= context_count)
    {
        return DBG_INVALID_POSITION;
    }
    ErrorCode err = interpreter_validate_condition(code, len);
    if (err != ERR_OK)
    {
        return err;
    }
    uint32_t work = 0;
    return vm_eval_verified_condition(pt, code, len, result, &work);
}
