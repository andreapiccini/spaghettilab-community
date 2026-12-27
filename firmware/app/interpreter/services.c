/**
 * @file services.c
 * @brief SYSCALL dispatch (manual 7.8 "dati_8_servizi").
 *
 * Backlog: VM-03 (stub), VM-05. run_service finds the id in the generated
 * service_table (binary search), checks that the stack holds the arguments
 * and has room for the results, then calls svc_<name>. Every service of the
 * table is api_level 1, the only level so far, so no per-service level check
 * is needed yet. Each later ticket adds its svc_<family>.c and one case here.
 */
#include <stddef.h>

#include "interpreter_private.h"
#include "services.h"
#include "io_access.h"
#include "hal_platform_services.h"

#ifdef SBB_DEMO_TEST_SERVICES
/* SYS-03: real blocking wait, not a bytecode loop that the VM budget yields.
 * System/Safety remain schedulable and must reset the stalled Runtime. */
static HalQueue *blockQueue;

ErrorCode demoBlockServiceInit(void)
{
    return hal_queue_create(1, sizeof(HalCompletion), &blockQueue);
}

static void demoBlock(void)
{
    HalCompletion ignored;

    for (;;)
    {
        (void)hal_queue_receive(blockQueue, &ignored, 1000000);
    }
}
#endif
static const ServiceInfo *findService(uint16_t id)
{
    unsigned low = 0;
    unsigned high = service_count;

    while (low < high)
    {
        const unsigned mid = (low + high) / 2u;
        if (service_table[mid].id < id)
        {
            low = mid + 1u;
        }
        else
        {
            high = mid;
        }
    }
    if (low < service_count && service_table[low].id == id)
    {
        return &service_table[low];
    }
    else
    {
        return NULL;
    }
}

/* Backlog: VM-05. */
static ErrorCode dispatch(ProtothreadContext *ctx, uint16_t id, TurnResult *result)
{
#ifdef SBB_DEMO_TEST_SERVICES
    if (id == 0xfff0)
    {
        demoBlock();
        return ERR_OK;
    }
#endif
    const ServiceInfo *info = findService(id);
    if (info == NULL)
    {
        return VM_UNKNOWN_SERVICE;
    }
    if (ctx->sp < info->arg_count ||
        (unsigned)(ctx->sp - info->arg_count + info->result_count) > VM_STACK_CELLS)
    {
        return VM_STACK;
    }
    switch (id)
    {
        case SERVICE_LOG1:
            return svc_log1(ctx, result);
        case SERVICE_LOG2:
            return svc_log2(ctx, result);
        case SERVICE_SQUARE_WAVE:
            return svc_square_wave(ctx, result);
        case SERVICE_SET_REFERENCE:
            return svc_set_reference(ctx, result);
        case SERVICE_GENERATOR_STOP:
            return svc_generator_stop(ctx, result);
        case SERVICE_MEASURE_FREQUENCY:
            return svc_measure_frequency(ctx, result);
        case SERVICE_START_CONTINUOUS:
            return svc_start_continuous(ctx, result);
        case SERVICE_STOP_MEASURE:
            return svc_stop_measure(ctx, result);
        case SERVICE_MEASURE_LEVEL:
            return svc_measure_level(ctx, result);
        case SERVICE_MEASURE_VOLTAGE:
            return svc_measure_voltage(ctx, result);
        case SERVICE_PULSE_SEND:
            return svc_pulse_send(ctx, result);
        case SERVICE_PULSE_RECEIVE:
            return svc_pulse_receive(ctx, result);
        case SERVICE_DEVICE_COMMAND:
            return svc_device_command(ctx, result);
        case SERVICE_NEXT_COMMAND:
            return svc_next_command(ctx, result);
        case SERVICE_COMMAND_REPLY:
            return svc_command_reply(ctx, result);
        case SERVICE_REPORT_ERROR:
            return svc_report_error(ctx, result);
        case SERVICE_BINDING:
            return svc_binding(ctx, result);
        case SERVICE_BUS_TRANSFER:
            return svc_bus_transfer(ctx, result);
        case SERVICE_PIN_WRITE:
            return svc_pin_write(ctx, result);
        case SERVICE_PIN_READ:
            return svc_pin_read(ctx, result);
        case SERVICE_PIN_VOLTAGE:
            return svc_pin_voltage(ctx, result);
        case SERVICE_CONFIGURE_ROW:
            return svc_configure_row(ctx, result);
        case SERVICE_ROW_STATE:
            return svc_row_state(ctx, result);
        case SERVICE_RECOVER:
            return svc_recover(ctx, result);
        case SERVICE_TIME_NOW:
            return svc_time_now(ctx, result);
        case SERVICE_WAIT_US:
            return svc_wait_us(ctx, result);
        case SERVICE_WAIT_MS:
            return svc_wait_ms(ctx, result);
        case SERVICE_WAIT_UNTIL:
            return svc_wait_until(ctx, result);
        case SERVICE_PUBLISH:
            return svc_publish(ctx, result);
        case SERVICE_PUBLISH_BYTES:
            return svc_publish_bytes(ctx, result);
        case SERVICE_READ:
            return svc_read(ctx, result);
        case SERVICE_WAIT_TOPIC:
            return svc_wait_topic(ctx, result);
        case SERVICE_SET_FILTER:
            return svc_set_filter(ctx, result);
        case SERVICE_BUF_GET16:
            return svc_buf_get16(ctx, result);
        case SERVICE_BUF_SET16:
            return svc_buf_set16(ctx, result);
        case SERVICE_BUF_CRC8:
            return svc_buf_crc8(ctx, result);
        case SERVICE_BUF_COPY:
            return svc_buf_copy(ctx, result);
        case SERVICE_BUF_FILL:
            return svc_buf_fill(ctx, result);
        default:
            return VM_UNKNOWN_SERVICE; /* in the table, implemented by a later ticket */
    }
}

/* IO-01: an arbitration wait consumes no arguments/results. The grant's
 * completion resumes the context without pushing cells; retry checks every
 * permission again before touching hardware. SYSCALL is opcode + u16 id. */
ErrorCode run_service(ProtothreadContext *ctx, uint16_t id, TurnResult *result)
{
    if (ctx->retry_pending && (int64_t)(hal_time_us() - ctx->retry_deadline) >= 0)
    {
        const ServiceInfo *info = findService(id);
        if (!info || ctx->sp < info->arg_count)
        {
            return VM_STACK;
        }
        io_access_cancel_pt(ptOf(ctx));
        ctx->retry_pending = 0;
        ctx->sp -= info->arg_count;
        if (info->result_count == 2)
        {
            (void)push(ctx, 0);
        }
        return push(ctx, IO_TIMEOUT);
    }
    ErrorCode err = dispatch(ctx, id, result);
    if (err != IO_BUSY)
    {
        ctx->retry_pending = 0;
        return err;
    }
    if (ctx->wait_reason != WAIT_OPERATION || !ctx->operation_id || ctx->pc < 3)
    {
        return VM_INVALID_ARGUMENT;
    }
    ctx->retry_pending = 1;
    ctx->retry_service = id;
    ctx->retry_deadline = ctx->wake_us;
    ctx->pc -= 3;
    ctx->result_count = 0;
    *result = TURN_WAITING;
    return ERR_OK;
}

ErrorCode interpreter_expire_retry(uint8_t pt, ErrorCode status)
{
    ProtothreadContext *ctx;
    if (interpreter_context(pt, &ctx) != ERR_OK || !ctx->retry_pending)
    {
        return SYS_INVALID_VALUE;
    }
    const ServiceInfo *info = findService(ctx->retry_service);
    if (!info || ctx->sp < info->arg_count)
    {
        return VM_STACK;
    }
    ctx->retry_pending = 0;
    ctx->pc += 3;
    ctx->sp -= info->arg_count;
    uint32_t selectedElement;
    if (info->result_count == 1)
    {
        selectedElement = status;
    }
    else
    {
        selectedElement = 0;
    }
    const uint32_t values[2] = {
        selectedElement,
        status,
    };
    return interpreter_resume(pt, values, info->result_count);
}
