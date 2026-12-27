/** LOG-03: user log ids cannot impersonate catalogue/system messages. */
#include "interpreter_private.h"
#include "diagnostics.h"

static ErrorCode logValues(ProtothreadContext *ctx, unsigned args)
{
    uint32_t level = ARG(ctx, args, 0);
    uint32_t message = ARG(ctx, args, 1);
    if (level > LOG_DEBUG || message < 0x8000 || message > 0xefff)
    {
        return VM_INVALID_ARGUMENT;
    }
    int32_t first = (int32_t)ARG(ctx, args, 2);
    int32_t second;
    if (args == 4)
    {
        second = (int32_t)ARG(ctx, args, 3);
    }
    else
    {
        second = 0;
    }
    ctx->sp -= (uint8_t)args;
    diagnostics_log((LogLevel)level, (uint8_t)(0x80 + ptOf(ctx)), (uint16_t)message, first, second);
    return ERR_OK;
}

ErrorCode svc_log1(ProtothreadContext *ctx, TurnResult *result)
{
    (void)result;
    return logValues(ctx, 3);
}

ErrorCode svc_log2(ProtothreadContext *ctx, TurnResult *result)
{
    (void)result;
    return logValues(ctx, 4);
}
