/** IO-02: pin family. Resource/mode errors propagate as VM traps. */
#include <string.h>
#include "interpreter_private.h"
#include "io_access.h"

ErrorCode svc_pin_write(ProtothreadContext *ctx, TurnResult *result)
{
    (void)result;
    uint32_t row = ARG(ctx, 2, 0);
    uint32_t level = ARG(ctx, 2, 1);
    if (row >= 16)
    {
        return IO_NOT_DECLARED;
    }
    if (level > 1)
    {
        return VM_INVALID_ARGUMENT;
    }
    ErrorCode err = io_access_pin_write(ptOf(ctx), ctx->chapter, (RowId)row, (uint8_t)level);
    if (err == ERR_OK)
    {
        ctx->sp -= 2;
    }
    return err;
}

ErrorCode svc_pin_read(ProtothreadContext *ctx, TurnResult *result)
{
    (void)result;
    uint32_t row = ARG(ctx, 1, 0);
    if (row >= 16)
    {
        return IO_NOT_DECLARED;
    }
    uint8_t level;
    ErrorCode err = io_access_pin_read(ptOf(ctx), ctx->chapter, (RowId)row, &level);
    if (err != ERR_OK)
    {
        return err;
    }
    --ctx->sp;
    return push(ctx, level);
}

ErrorCode svc_pin_voltage(ProtothreadContext *ctx, TurnResult *result)
{
    (void)result;
    uint32_t row = ARG(ctx, 1, 0);
    if (row >= 16)
    {
        return IO_NOT_DECLARED;
    }
    float volts;
    ErrorCode err = io_access_pin_voltage(ptOf(ctx), ctx->chapter, (RowId)row, &volts);
    if (err != ERR_OK)
    {
        return err;
    }
    uint32_t bits;
    memcpy(&bits, &volts, 4);
    --ctx->sp;
    return push(ctx, bits);
}

#include "hal_platform_services.h"
#include "decisions.h"

/* IO-03: the seven argument cells remain intact while arbitration waits.
 * Timeout includes time queued for the resource; a retry keeps its deadline. */
ErrorCode svc_bus_transfer(ProtothreadContext *ctx, TurnResult *result)
{
    uint32_t bus = ARG(ctx, 7, 0);
    uint32_t address = ARG(ctx, 7, 1);
    uint32_t tx = ARG(ctx, 7, 2);
    uint32_t tx_len = ARG(ctx, 7, 3);
    uint32_t rx = ARG(ctx, 7, 4);
    uint32_t rx_len = ARG(ctx, 7, 5);
    uint32_t ms = ARG(ctx, 7, 6);
    if (bus < BUS_I2C_USER || bus > BUS_UART_EXP || address > UINT16_MAX)
    {
        return IO_NOT_DECLARED;
    }
    if (tx >= package.nBuffers || rx >= package.nBuffers || tx_len > UINT16_MAX ||
        rx_len > UINT16_MAX || tx_len > buffers[tx].size || rx_len > buffers[rx].size ||
        (!tx_len && !rx_len) || ms > UINT32_MAX / 1000u)
    {
        return VM_INVALID_ARGUMENT;
    }
    if (!ms)
    {
        ms = D15_BUS_TIMEOUT_MS;
    }
    uint64_t deadline;
    if (ctx->retry_pending)
    {
        deadline = ctx->retry_deadline;
    }
    else
    {
        deadline = hal_time_us() + (uint64_t)ms * 1000u;
    }
    uint16_t id;
    ErrorCode err = interpreter_begin_operation(ptOf(ctx), ms * 1000u, &id);
    if (err != ERR_OK)
    {
        return err;
    }
    ctx->wake_us = deadline;
    ctx->result_count = 1;
    if ((int64_t)(hal_time_us() - deadline) >= 0)
    {
        err = IO_TIMEOUT;
    }
    else
    {
        err = io_access_bus_transfer(ptOf(ctx),
                                     ctx->chapter,
                                     (BusId)bus,
                                     (uint16_t)address,
                                     buffers[tx].data,
                                     (uint16_t)tx_len,
                                     buffers[rx].data,
                                     (uint16_t)rx_len,
                                     id);
    }
    if (err == IO_BUSY)
    {
        return IO_BUSY;
    }
    if (err == ERR_OK)
    {
        (void)io_access_set_deadline(id, deadline);
        ctx->sp -= 7;
        *result = TURN_WAITING;
        return ERR_OK;
    }
    (void)interpreter_release_operation(id);
    ctx->operation_id = 0;
    ctx->wait_reason = WAIT_NONE;
    ctx->state = PT_RUNNING;
    if (err == IO_NOT_DECLARED || err == IO_ROW_MODE)
    {
        return err;
    }
    ctx->sp -= 7;
    return push(ctx, err);
}

/* IO-04: program buffers may be unaligned; middleware stages aligned words. */
static ErrorCode pulseService(ProtothreadContext *ctx, TurnResult *result, uint8_t rx)
{
    unsigned args;
    if (rx)
    {
        args = 5;
    }
    else
    {
        args = 3;
    }
    uint32_t row = ARG(ctx, args, 0);
    uint32_t buffer = ARG(ctx, args, 1);
    uint32_t count = ARG(ctx, args, 2);
    uint32_t ms;
    if (rx)
    {
        ms = ARG(ctx, args, 3);
    }
    else
    {
        ms = 0;
    }
    uint32_t idle;
    if (rx)
    {
        idle = ARG(ctx, args, 4);
    }
    else
    {
        idle = 0;
    }
    if (row >= 16)
    {
        return IO_NOT_DECLARED;
    }
    if (buffer >= package.nBuffers || (int32_t)count <= 0 || ms > UINT32_MAX / 1000u ||
        (rx && (int32_t)idle <= 0))
    {
        return VM_INVALID_ARGUMENT;
    }
    if (count > 256)
    {
        ctx->sp -= args;
        if (rx)
        {
            (void)push(ctx, 0);
        }
        return push(ctx, IO_SEQUENCE_TOO_LONG);
    }
    if ((uint64_t)count * 4 > buffers[buffer].size)
    {
        return VM_INVALID_ARGUMENT;
    }
    if (!ms)
    {
        ms = D15_PULSE_TIMEOUT_MS;
    }
    uint64_t deadline;
    if (ctx->retry_pending)
    {
        deadline = ctx->retry_deadline;
    }
    else
    {
        deadline = hal_time_us() + (uint64_t)ms * 1000u;
    }
    uint16_t id;
    ErrorCode err = interpreter_begin_operation(ptOf(ctx), ms * 1000u, &id);
    if (err != ERR_OK)
    {
        return err;
    }
    ctx->wake_us = deadline;
    if (rx)
    {
        ctx->result_count = 2;
    }
    else
    {
        ctx->result_count = 1;
    }
    uint64_t now = hal_time_us();
    if ((int64_t)(now - deadline) >= 0)
    {
        err = IO_TIMEOUT;
    }
    else
    {
        if (rx)
        {
            err = io_access_pulse_receive(ptOf(ctx),
                                          ctx->chapter,
                                          (RowId)row,
                                          buffers[buffer].data,
                                          (uint16_t)count,
                                          idle,
                                          (uint32_t)(deadline - now),
                                          id);
        }
        else
        {
            err = io_access_pulse_send(
                ptOf(ctx), ctx->chapter, (RowId)row, buffers[buffer].data, (uint16_t)count, id);
        }
    }
    if (err == IO_BUSY)
    {
        return err;
    }
    if (err == ERR_OK)
    {
        (void)io_access_set_deadline(id, deadline);
        ctx->sp -= args;
        *result = TURN_WAITING;
        return ERR_OK;
    }
    (void)interpreter_release_operation(id);
    ctx->operation_id = 0;
    ctx->wait_reason = WAIT_NONE;
    ctx->state = PT_RUNNING;
    if (err == IO_NOT_DECLARED || err == IO_ROW_MODE)
    {
        return err;
    }
    ctx->sp -= args;
    if (rx)
    {
        (void)push(ctx, 0);
    }
    return push(ctx, err);
}

ErrorCode svc_pulse_send(ProtothreadContext *ctx, TurnResult *result)
{
    return pulseService(ctx, result, 0);
}

ErrorCode svc_pulse_receive(ProtothreadContext *ctx, TurnResult *result)
{
    return pulseService(ctx, result, 1);
}
