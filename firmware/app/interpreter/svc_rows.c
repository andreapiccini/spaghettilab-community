/** Declared-row services. Backlog: ROW-02. */
#include "interpreter_private.h"
#include "row_manager.h"
#include "safety_supervisor.h"

static int declared(uint32_t row, uint16_t chapter)
{
    if (row >= 16)
    {
        return 0;
    }

    for (unsigned i = 0; i < package.nResources; ++i)
    {
        const uint8_t *e = package.resources + 8 * i;
        if (e[0] == 1 && e[1] == row && (rd16(e + 4) == chapter || rd16(e + 4) == 0xffff))
        {
            return 1;
        }
    }
    return 0;
}

ErrorCode svc_configure_row(ProtothreadContext *ctx, TurnResult *result)
{
    uint32_t row = ARG(ctx, 2, 0);
    uint32_t mode = ARG(ctx, 2, 1);
    if (!declared(row, ctx->chapter))
    {
        return IO_NOT_DECLARED;
    }
    if (mode > ROW_MODE_NET)
    {
        return VM_INVALID_ARGUMENT;
    }
    if (mode != ROW_MODE_FREE)
    {
        uint8_t permitted = 0;

        for (unsigned i = 0; i < package.nResources; ++i)
        {
            const uint8_t *e = package.resources + 8 * i;
            if (e[0] == 1 && e[1] == row && rd16(e + 2) == mode &&
                (rd16(e + 4) == ctx->chapter || rd16(e + 4) == 0xffff))
            {
                permitted = 1;
            }
        }
        if (!permitted)
        {
            return IO_ROW_MODE;
        }
    }
    uint16_t id;
    ErrorCode err = interpreter_begin_operation(ptOf(ctx), 1000000, &id);
    if (err != ERR_OK)
    {
        return err;
    }
    ctx->result_count = 1;
    err = row_manager_configure_row((RowId)row, (RowMode)mode, OWNER_PROTOTHREAD(ptOf(ctx)), id);
    ctx->sp -= 2;
    if (err == ERR_OK)
    {
        *result = TURN_WAITING;
        return ERR_OK;
    }
    /* Operational refusal is a result, not a bytecode/resource trap. */
    (void)interpreter_release_operation(id);
    ctx->operation_id = 0;
    ctx->wait_reason = WAIT_NONE;
    ctx->state = PT_RUNNING;
    return push(ctx, err);
}

ErrorCode svc_row_state(ProtothreadContext *ctx, TurnResult *result)
{
    (void)result;
    uint32_t row = ARG(ctx, 1, 0);
    if (!declared(row, ctx->chapter))
    {
        return IO_NOT_DECLARED;
    }
    RowStatus status;
    ErrorCode err = row_manager_row_state((RowId)row, &status);
    if (err != ERR_OK)
    {
        return err;
    }
    ctx->sp--;
    return push(ctx, status.state);
}

/* SAF-04: cause/isolation/rate checks live in Safety. */
ErrorCode svc_recover(ProtothreadContext *ctx, TurnResult *result)
{
    (void)result;
    return push(ctx, safety_supervisor_recover(OWNER_PROTOTHREAD(ptOf(ctx))));
}
