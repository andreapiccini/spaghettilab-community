/** DEV-01: binding is a driver-only, no-side-effect snapshot service. */
#include "interpreter_private.h"
#include "device_registry.h"

ErrorCode svc_binding(ProtothreadContext *ctx, TurnResult *result)
{
    (void)result;
    uint32_t field = ARG(ctx, 1, 0);
    if (ctx->device == VM_NO_DEVICE || package.chapters[ctx->chapter * CHAPTER_ENTRY] != 1)
    {
        return IO_NOT_DECLARED;
    }
    if (field > 5)
    {
        return VM_INVALID_ARGUMENT;
    }
    uint32_t value;
    ErrorCode err = device_registry_binding(ptOf(ctx), (uint8_t)field, &value);
    if (err != ERR_OK)
    {
        return err;
    }
    --ctx->sp;
    return push(ctx, value);
}

#include "hal_platform_services.h"
#include "decisions.h"

static ErrorCode driver(ProtothreadContext *ctx)
{
    if (ctx->device != VM_NO_DEVICE && package.chapters[ctx->chapter * CHAPTER_ENTRY] == 1)
    {
        return ERR_OK;
    }
    else
    {
        return IO_NOT_DECLARED;
    }
}

ErrorCode svc_device_command(ProtothreadContext *ctx, TurnResult *result)
{
    uint32_t device = ARG(ctx, 3, 0);
    uint32_t command = ARG(ctx, 3, 1);
    uint32_t arg = ARG(ctx, 3, 2);
    if (device > UINT16_MAX || command > UINT16_MAX)
    {
        return VM_INVALID_ARGUMENT;
    }
    uint16_t id;
    ErrorCode err =
        interpreter_begin_operation(ptOf(ctx), D36_REMOTE_COMMAND_TIMEOUT_MS * 1000u, &id);
    if (err != ERR_OK)
    {
        return err;
    }
    ctx->result_count = 2;
    err = device_registry_submit(
        ptOf(ctx), id, ctx->wake_us, (uint16_t)device, (uint16_t)command, (int32_t)arg);
    ctx->sp -= 3;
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

ErrorCode svc_next_command(ProtothreadContext *ctx, TurnResult *result)
{
    ErrorCode err = driver(ctx);
    if (err != ERR_OK)
    {
        return err;
    }
    uint32_t ms = ARG(ctx, 1, 0);
    if (ms > UINT32_MAX / 1000u)
    {
        return VM_INVALID_ARGUMENT;
    }
    if (!ms)
    {
        ms = D36_REMOTE_COMMAND_TIMEOUT_MS;
    }
    Command command;
    err = device_registry_next_command(ptOf(ctx), &command);
    if (err != ERR_OK && err != DEV_NO_COMMAND)
    {
        return err;
    }
    --ctx->sp;
    if (err == ERR_OK)
    {
        (void)push(ctx, command.command);
        (void)push(ctx, (uint32_t)command.argument);
        (void)push(ctx, command.token);
        return push(ctx, ERR_OK);
    }
    ctx->wait_reason = WAIT_COMMAND;
    ctx->wake_us = hal_time_us() + (uint64_t)ms * 1000u;
    ctx->result_count = 4;
    *result = TURN_WAITING;
    return ERR_OK;
}

ErrorCode svc_command_reply(ProtothreadContext *ctx, TurnResult *result)
{
    (void)result;
    ErrorCode err = driver(ctx);
    if (err != ERR_OK)
    {
        return err;
    }
    uint32_t token = ARG(ctx, 3, 0);
    uint32_t value = ARG(ctx, 3, 1);
    uint32_t status = ARG(ctx, 3, 2);
    if (token > UINT16_MAX || status > UINT16_MAX)
    {
        return VM_INVALID_ARGUMENT;
    }
    ctx->sp -= 3;
    if (!token)
    {
        return ERR_OK; /* internal reinit has no waiting caller */
    }
    err = device_registry_reply_from(ptOf(ctx), (uint16_t)token, (int32_t)value, (ErrorCode)status);
    if (err == DEV_UNKNOWN)
    {
        return ERR_OK; /* late/duplicate reply has no current recipient */
    }
    if (err == DEV_COMMAND_REJECTED)
    {
        return IO_NOT_DECLARED;
    }
    else
    {
        return err;
    }
}

ErrorCode interpreter_take_command(uint8_t pt)
{
    ProtothreadContext *ctx;
    if (interpreter_context(pt, &ctx) != ERR_OK || ctx->state != PT_WAITING ||
        ctx->wait_reason != WAIT_COMMAND)
    {
        return SYS_INVALID_VALUE;
    }
    Command command;
    ErrorCode err = device_registry_next_command(pt, &command);
    if (err != ERR_OK)
    {
        return err;
    }
    const uint32_t values[4] = {
        command.command,
        (uint32_t)command.argument,
        command.token,
        ERR_OK,
    };
    return interpreter_resume(pt, values, 4);
}

ErrorCode svc_report_error(ProtothreadContext *ctx, TurnResult *result)
{
    (void)result;
    ErrorCode err = driver(ctx);
    if (err != ERR_OK)
    {
        return err;
    }
    uint32_t code = ARG(ctx, 1, 0);
    if (code < 0x8000 || code > 0xffff)
    {
        return VM_INVALID_ARGUMENT;
    }
    err = device_registry_report_error(ptOf(ctx), (ErrorCode)code);
    if (err == ERR_OK)
    {
        --ctx->sp;
    }
    return err;
}
