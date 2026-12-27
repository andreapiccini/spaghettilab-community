/** MEAS-01: undeclared access traps; operational failure is a result status. */
#include <string.h>
#include "interpreter_private.h"
#include "meter.h"
#include "generator.h"

static ErrorCode permissionMode(ProtothreadContext *ctx, uint32_t row, RowMode mode)
{
    if (row >= 16)
    {
        return IO_NOT_DECLARED;
    }
    uint8_t declared = 0;

    for (unsigned i = 0; i < package.nResources; ++i)
    {
        const uint8_t *e = package.resources + 8 * i;
        if (e[0] == 1 && e[1] == row && (rd16(e + 4) == ctx->chapter || rd16(e + 4) == 0xffff))
        {
            declared = 1;
            if (rd16(e + 2) == mode)
            {
                return ERR_OK;
            }
        }
    }
    if (declared)
    {
        return IO_ROW_MODE;
    }
    else
    {
        return IO_NOT_DECLARED;
    }
}

ErrorCode svc_measure_level(ProtothreadContext *ctx, TurnResult *result)
{
    (void)result;
    uint32_t row = ARG(ctx, 1, 0);
    ErrorCode err = permissionMode(ctx, row, ROW_MODE_INPUT);
    if (err != ERR_OK)
    {
        return err;
    }
    uint8_t value = 0;
    err = meter_measure_level(ptOf(ctx), (RowId)row, &value);
    --ctx->sp;
    (void)push(ctx, value);
    return push(ctx, err);
}

ErrorCode svc_measure_voltage(ProtothreadContext *ctx, TurnResult *result)
{
    (void)result;
    uint32_t row = ARG(ctx, 1, 0);
    ErrorCode err = permissionMode(ctx, row, ROW_MODE_INPUT);
    if (err != ERR_OK)
    {
        return err;
    }
    float value = 0;
    err = meter_measure_voltage(ptOf(ctx), (RowId)row, &value);
    uint32_t bits;
    memcpy(&bits, &value, 4);
    --ctx->sp;
    (void)push(ctx, bits);
    return push(ctx, err);
}

ErrorCode svc_start_continuous(ProtothreadContext *ctx, TurnResult *result)
{
    (void)result;
    uint32_t row = ARG(ctx, 4, 0);
    uint32_t kind = ARG(ctx, 4, 1);
    uint32_t ms = ARG(ctx, 4, 2);
    uint32_t topic = ARG(ctx, 4, 3);
    ErrorCode err = permissionMode(ctx, row, ROW_MODE_INPUT);
    if (err != ERR_OK)
    {
        return err;
    }
    uint16_t target;
    err = interpreter_owned_topic(ctx, topic, &target);
    if (err != ERR_OK)
    {
        return err;
    }
    if (kind > 1 || !ms || ms > UINT32_MAX / 1000u)
    {
        return VM_INVALID_ARGUMENT;
    }
    err = meter_start_continuous(ptOf(ctx), (RowId)row, (uint8_t)kind, ms, target);
    ctx->sp -= 4;
    return push(ctx, err);
}

ErrorCode svc_stop_measure(ProtothreadContext *ctx, TurnResult *result)
{
    (void)result;
    uint32_t row = ARG(ctx, 1, 0);
    ErrorCode err = permissionMode(ctx, row, ROW_MODE_INPUT);
    if (err != ERR_OK)
    {
        return err;
    }
    err = meter_stop_for(ptOf(ctx), (RowId)row);
    if (err == ERR_OK)
    {
        --ctx->sp;
    }
    return err;
}

ErrorCode svc_measure_frequency(ProtothreadContext *ctx, TurnResult *result)
{
    uint32_t row = ARG(ctx, 2, 0);
    uint32_t ms = ARG(ctx, 2, 1);
    ErrorCode err = permissionMode(ctx, row, ROW_MODE_INPUT);
    if (err != ERR_OK)
    {
        return err;
    }
    if (!ms || ms > 1000)
    {
        return VM_INVALID_ARGUMENT;
    }
    uint16_t id;
    err = interpreter_begin_operation(ptOf(ctx), (ms + 20) * 1000u, &id);
    if (err != ERR_OK)
    {
        return err;
    }
    ctx->result_count = 2;
    err = meter_measure_frequency(ptOf(ctx), (RowId)row, ms, id);
    ctx->sp -= 2;
    if (err == ERR_OK)
    {
        *result = TURN_WAITING;
        return ERR_OK;
    }
    interpreter_release_operation(id);
    ctx->operation_id = 0;
    ctx->wait_reason = WAIT_NONE;
    ctx->state = PT_RUNNING;
    (void)push(ctx, 0);
    return push(ctx, err);
}

ErrorCode svc_set_reference(ProtothreadContext *ctx, TurnResult *result)
{
    uint32_t row = ARG(ctx, 2, 0);
    uint32_t bits = ARG(ctx, 2, 1);
    float volts;
    memcpy(&volts, &bits, 4);
    ErrorCode err = permissionMode(ctx, row, ROW_MODE_NET);
    if (err != ERR_OK)
    {
        return err;
    }
    uint16_t id;
    err = interpreter_begin_operation(ptOf(ctx), 50000, &id);
    if (err != ERR_OK)
    {
        return err;
    }
    ctx->result_count = 2;
    err = generator_reference_begin(ptOf(ctx), (RowId)row, volts, id);
    ctx->sp -= 2;
    if (err == ERR_OK)
    {
        *result = TURN_WAITING;
        return ERR_OK;
    }
    interpreter_release_operation(id);
    ctx->operation_id = 0;
    ctx->wait_reason = WAIT_NONE;
    ctx->state = PT_RUNNING;
    (void)push(ctx, 0);
    return push(ctx, err);
}

ErrorCode svc_generator_stop(ProtothreadContext *ctx, TurnResult *result)
{
    (void)result;
    uint32_t row = ARG(ctx, 1, 0);
    ErrorCode err = permissionMode(ctx, row, ROW_MODE_NET);
    if (err == IO_ROW_MODE)
    {
        err = permissionMode(ctx, row, ROW_MODE_OUTPUT);
    }
    if (err != ERR_OK)
    {
        return err;
    }
    err = generator_stop_for(ptOf(ctx), (RowId)row);
    if (err == ERR_OK)
    {
        --ctx->sp;
    }
    return err;
}

ErrorCode svc_square_wave(ProtothreadContext *ctx, TurnResult *result)
{
    (void)result;
    uint32_t row = ARG(ctx, 3, 0);
    uint32_t bits = ARG(ctx, 3, 1);
    uint32_t duty = ARG(ctx, 3, 2);
    ErrorCode err = permissionMode(ctx, row, ROW_MODE_OUTPUT);
    if (err != ERR_OK)
    {
        return err;
    }
    float hz;
    float actual = 0;
    memcpy(&hz, &bits, 4);
    if (duty > 100)
    {
        err = MEAS_OUT_OF_RANGE;
    }
    else
    {
        err = generator_square_wave(ptOf(ctx), (RowId)row, hz, (uint8_t)duty, &actual);
    }
    memcpy(&bits, &actual, 4);
    ctx->sp -= 3;
    (void)push(ctx, bits);
    return push(ctx, err);
}
