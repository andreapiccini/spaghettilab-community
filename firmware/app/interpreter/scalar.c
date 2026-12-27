/** Shared read-only scalar operations. Backlog: VM-02, DBG-02. */
#include <math.h>
#include <string.h>
#include "interpreter_private.h"
#include "isa.h"

static float asF(uint32_t v)
{
    float f;
    memcpy(&f, &v, sizeof f);
    return f;
}

static uint32_t fromF(float f)
{
    uint32_t v;
    memcpy(&v, &f, sizeof v);
    return v;
}

/* Backlog: VM-02. F2I: NaN -> 0, saturate at the limits, else truncate. */
static int32_t floatToInt(float f)
{
    if (isnan(f))
    {
        return 0;
    }
    if (f >= 2147483648.0f)
    {
        return INT32_MAX;
    }
    if (f <= -2147483648.0f)
    {
        return INT32_MIN;
    }
    return (int32_t)f; /* C truncates toward zero */
}

ErrorCode vm_scalar(uint8_t code, uint32_t ua, uint32_t ub, uint32_t *value)
{
    int32_t a = (int32_t)ua;
    int32_t b = (int32_t)ub;
    uint32_t r;
    switch (code)
    {
        case OP_ADD_I:
            r = ua + ub;
            break;
        case OP_SUB_I:
            r = ua - ub;
            break;
        case OP_MUL_I:
            r = ua * ub;
            break;
        case OP_DIV_I:
        case OP_MOD_I:
            if (!b)
            {
                return VM_DIVISION_BY_ZERO;
            }
            if (a == INT32_MIN && b == -1)
            {
                if (code == OP_DIV_I)
                {
                    r = (uint32_t)INT32_MIN;
                }
                else
                {
                    r = 0;
                }
            }
            else
            {
                if (code == OP_DIV_I)
                {
                    r = (uint32_t)(a / b);
                }
                else
                {
                    r = (uint32_t)(a % b);
                }
            }
            break;
        case OP_NEG_I:
            r = 0u - ua;
            break;
        case OP_EQ_I:
            r = a == b;
            break;
        case OP_NE_I:
            r = a != b;
            break;
        case OP_LT_I:
            r = a < b;
            break;
        case OP_LE_I:
            r = a <= b;
            break;
        case OP_AND:
            r = ua & ub;
            break;
        case OP_OR:
            r = ua | ub;
            break;
        case OP_XOR:
            r = ua ^ ub;
            break;
        case OP_NOT:
            r = ~ua;
            break;
        case OP_SHL:
            r = ua << (ub & 31u);
            break;
        case OP_SHR:
            r = ua >> (ub & 31u);
            break;
        case OP_ADD_F:
            r = fromF(asF(ua) + asF(ub));
            break;
        case OP_SUB_F:
            r = fromF(asF(ua) - asF(ub));
            break;
        case OP_MUL_F:
            r = fromF(asF(ua) * asF(ub));
            break;
        case OP_DIV_F:
            r = fromF(asF(ua) / asF(ub));
            break;
        case OP_NEG_F:
            r = fromF(-asF(ua));
            break;
        case OP_EQ_F:
            r = asF(ua) == asF(ub);
            break;
        case OP_NE_F:
            r = asF(ua) != asF(ub);
            break;
        case OP_LT_F:
            r = asF(ua) < asF(ub);
            break;
        case OP_LE_F:
            r = asF(ua) <= asF(ub);
            break;
        case OP_I2F:
            r = fromF((float)a);
            break;
        case OP_F2I:
            r = (uint32_t)floatToInt(asF(ua));
            break;
        default:
            return VM_INVALID_CODE;
    }
    *value = r;
    return ERR_OK;
}
