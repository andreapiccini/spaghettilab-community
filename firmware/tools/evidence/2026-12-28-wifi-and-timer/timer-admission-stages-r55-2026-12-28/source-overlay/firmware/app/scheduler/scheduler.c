#if defined(SBB_EXPERIMENT_VM_STATUS_REVISION) && SBB_EXPERIMENT_VM_STATUS_REVISION
#define STATUS_DIRTY() interpreter_status_changed()
#else
#define STATUS_DIRTY() ((void)0)
#endif
/** Round-robin execution and waits. Backlog: SCH-01..04; D11, D12, D85. */
#include "io_access.h"
#include "device_registry.h"
#include "meter.h"
#include "generator.h"
#include <limits.h>
#include <string.h>
#include <stddef.h>
#include <stdatomic.h>
#include "scheduler.h"
#include "runtime_services.h"
#include "decisions.h"
#include "diagnostics.h"
#include "error_codes.h"
#include "hal_platform_services.h"
#include "internal_bus.h"
#include "interpreter.h"
#include "row_manager.h"
#include "system_tables.h"

#if defined(SBB_DIAG_R2_LATENCY_LIGHT) && SBB_DIAG_R2_LATENCY_LIGHT
#define LIGHT_SPAN(n) hal_latency_light_span(n)
#else
#define LIGHT_SPAN(n) ((void)0)
#endif

typedef struct
{
    RuntimeCommand command;
    uint32_t token;
    SchedulerReply reply;
} SchedulerQueuedCommand;
#if defined(SBB_EXPERIMENT_ROW_ADMISSION_SNAPSHOT) && SBB_EXPERIMENT_ROW_ADMISSION_SNAPSHOT
#define scheduler_rows_detach_status row_manager_runtime_detach_status
#else
#define scheduler_rows_detach_status row_manager_detach_status
#endif
static HalQueue *commands;
static HalQueue *runtime;
static void (*command_handler)(const RuntimeCommand *);
static void (*debug_handler)(void);
static void (*debug_pause_handler)(uint16_t, uint32_t);
static uint32_t program_epoch;
static uint8_t (*run_guard)(void);
static uint8_t cursor;
static uint8_t paused;
static uint8_t stopped;
static uint8_t ran;
static uint8_t rows_bound;
static uint8_t configuration_held;
#if defined(SBB_EXPERIMENT_R2_POST_WAKE_DISPATCH) && SBB_EXPERIMENT_R2_POST_WAKE_DISPATCH
static uint8_t deadline_allowed(void);
#endif

#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
/* Only Runtime owns these ledgers; no duplicate program/PC/stack state. */
static uint8_t r2ServiceAllowed(void)
{
    ErrorCode state = runtime_services_admission();
    /* NULL-queue standalone fixtures omit hardware ownership, as for rows.
     * An initialized but not started worker NEVER grants admission. */
    return state == ERR_OK || (!rows_bound && state == HAL_NOT_SUPPORTED);
}

static uint8_t logical_open[MAX_PROTOTHREADS];
static uint32_t logical_us[MAX_PROTOTHREADS];
#if defined(SBB_EXPERIMENT_R2_DEADLINE_CONTINUATION) && SBB_EXPERIMENT_R2_DEADLINE_CONTINUATION
static void r2FinishUrgency(uint8_t pt, const ProtothreadContext *ctx);
#endif
static ErrorCode r2_run(uint8_t pt, TurnResult *result, uint16_t limit, uint8_t preempt)
{
    if (!logical_open[pt])
    {
        logical_us[pt] = 0;
    }
    uint64_t start = hal_time_us();
#if defined(SBB_DIAG_R2_CRITICAL_WINDOW_TRACE) && SBB_DIAG_R2_CRITICAL_WINDOW_TRACE
    hal_critical_window_fragment_begin(pt, start);
#endif
    ErrorCode err = interpreter_run_fragment(pt, result, limit, preempt, &logical_open[pt]);
    uint64_t span = hal_time_us() - start;
    uint64_t total = (uint64_t)logical_us[pt] + span;
#if defined(SBB_DIAG_R2_CRITICAL_WINDOW_TRACE) && SBB_DIAG_R2_CRITICAL_WINDOW_TRACE
    hal_critical_window_fragment_end(start + span);
#endif
    if (total > UINT32_MAX)
    {
        logical_us[pt] = UINT32_MAX;
    }
    else
    {
        logical_us[pt] = (uint32_t)total;
    }
    ProtothreadContext *ctx;
    interpreter_context(pt, &ctx);
    if (logical_us[pt] > ctx->turn_us_max)
    {
        ctx->turn_us_max = logical_us[pt];
        STATUS_DIRTY();
    }
#if defined(SBB_EXPERIMENT_R2_DEADLINE_CONTINUATION) && SBB_EXPERIMENT_R2_DEADLINE_CONTINUATION
    r2FinishUrgency(pt, ctx);
#endif
    return err;
}
#endif

#if defined(SBB_EXPERIMENT_DEADLINE_TIMER) && SBB_EXPERIMENT_DEADLINE_TIMER
static uint64_t urgent_time[MAX_PROTOTHREADS];
static uint32_t urgent_mask;
static uint8_t deadline_ready;
static uint8_t deadline_failed;
static uint8_t urgent_cursor;
static atomic_uint deadline_commands_pending;
_Static_assert(MAX_PROTOTHREADS <= 32, "deadline bitmap must cover every context");

static void noteDue(uint8_t pt, uint64_t time)
{
    if (deadline_ready)
    {
        urgent_mask |= UINT32_C(1) << pt;
        urgent_time[pt] = time;
    }
}
#if defined(SBB_EXPERIMENT_R2_DEADLINE_CONTINUATION) && SBB_EXPERIMENT_R2_DEADLINE_CONTINUATION
static void r2FinishUrgency(uint8_t pt, const ProtothreadContext *ctx)
{
    /* A quantum is not a new logical turn. Explicit wait/yield, error,
     * D10 exhaustion or debug suspension releases the inherited deadline. */
    if (!logical_open[pt] || ctx->state != PT_READY || (ctx->debug_flags & 1u))
    {
        urgent_mask &= ~(UINT32_C(1) << pt);
    }
}
#endif

#endif

/* Called outside the bus lock, in any publisher's context. Only notify:
 * context state and interpreter stacks belong exclusively to runtime. */
void scheduler_on_event(uint8_t subscriber)
{
    (void)subscriber;
    if (runtime != NULL)
    {
        const HalCompletion wake = {HAL_OPERATION_WAKE, ERR_OK, 0};
        (void)hal_queue_send(runtime, &wake);
    }
}

ErrorCode scheduler_init(HalQueue *runtime_queue)
{
    runtime = runtime_queue;
#if defined(SBB_EXPERIMENT_DEADLINE_TIMER) && SBB_EXPERIMENT_DEADLINE_TIMER
    deadline_ready = deadline_failed = urgent_cursor = 0;
    urgent_mask = 0;
    atomic_store(&deadline_commands_pending, 0);
#endif
    rows_bound =
        runtime_queue != NULL; /* standalone NULL initialization omits hardware ownership */
    command_handler = NULL;
    debug_handler = NULL;
    debug_pause_handler = NULL;
    run_guard = NULL;
    program_epoch = 0;
    cursor = paused = stopped = ran = configuration_held = 0;
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
    memset(logical_open, 0, sizeof logical_open);
    memset(logical_us, 0, sizeof logical_us);
#endif
    ErrorCode err = hal_queue_create(16, sizeof(SchedulerQueuedCommand), &commands);
    if (err == ERR_OK)
    {
        err = internal_bus_set_wake_hook(scheduler_on_event);
    }
    return err;
}

ErrorCode scheduler_bind_runtime(HalQueue *queue)
{
    runtime = queue;
    return ERR_OK;
}

ErrorCode scheduler_make_ready(uint8_t pt)
{
    return interpreter_resume(pt, NULL, 0);
}

/* The hardware alarm may wake us early. Only each context's real deadline
 * permits resumption; the alarm itself must never make a user wait shorter. */
static void wake_waits(void)
{
    uint8_t count;
    (void)interpreter_count(&count);
    uint64_t now = hal_time_us();

    for (uint8_t pt = 0; pt < count; pt++)
    {
        ProtothreadContext *ctx;
        (void)interpreter_context(pt, &ctx);
        if (ctx->state != PT_WAITING)
        {
            continue;
        }
#if defined(SBB_EXPERIMENT_VM_PUBLISH_WORKER) && SBB_EXPERIMENT_VM_PUBLISH_WORKER
        if (ctx->wait_reason == WAIT_PUBLICATION)
        {
            continue;
        }
#endif
        if (ctx->wait_reason == WAIT_COMMAND)
        {
            if ((int64_t)(now - ctx->wake_us) >= 0)
            {
#if defined(SBB_EXPERIMENT_DEADLINE_TIMER) && SBB_EXPERIMENT_DEADLINE_TIMER
                noteDue(pt, ctx->wake_us);
#endif
                const uint32_t timeout[4] = {
                    0,
                    0,
                    0,
                    IO_TIMEOUT,
                };
                interpreter_resume(pt, timeout, 4);
            }
            else
            {
                (void)interpreter_take_command(pt);
            }
            continue;
        }
        uint32_t result[2] = {
            0,
            ERR_OK,
        };
        if (ctx->wait_reason == WAIT_TOPIC && interpreter_take_topic(pt, &result[0]) == ERR_OK)
        {
            (void)interpreter_resume(pt, result, 2);
        }
        else if ((ctx->wait_reason != WAIT_TOPIC || ctx->wake_us != UINT64_MAX) &&
                 (int64_t)(now - ctx->wake_us) >= 0)
        {
#if defined(SBB_EXPERIMENT_DEADLINE_TIMER) && SBB_EXPERIMENT_DEADLINE_TIMER
            noteDue(pt, ctx->wake_us);
#endif
            if (ctx->wait_reason == WAIT_TIME)
            {
                (void)interpreter_resume(pt, NULL, 0);
            }
            else if (ctx->wait_reason == WAIT_TOPIC)
            {
                result[1] = IO_TIMEOUT;
                (void)interpreter_resume(pt, result, 2);
            }
            else if (ctx->wait_reason == WAIT_OPERATION)
            {
                if (io_access_cancel_wait(ctx->operation_id) == 1)
                {
                    (void)interpreter_release_operation(ctx->operation_id);
                }
                ErrorCode deviceTimeout = device_registry_timeout_status(ctx->operation_id);
                uint8_t device = device_registry_cancel_operation(ctx->operation_id);
                if (device == 1)
                {
                    interpreter_release_operation(ctx->operation_id);
                }
                uint8_t measure = meter_cancel_operation(ctx->operation_id);
                measure |= generator_cancel_operation(ctx->operation_id);
                uint8_t io = io_access_cancel_operation(ctx->operation_id);
                (void)row_manager_cancel_operation(ctx->operation_id, 0);
                if (ctx->retry_pending)
                {
                    (void)interpreter_expire_retry(pt, IO_TIMEOUT);
                    continue;
                }
                if (measure || device || io == 3)
                {
                    result[0] = 0;
                }
                else
                {
                    if (io)
                    {
                        result[0] = IO_TIMEOUT;
                    }
                    else
                    {
                        result[0] = HAL_TIMEOUT;
                    }
                }
                if (measure || device || io == 3)
                {
                    if (device)
                    {
                        result[1] = deviceTimeout;
                    }
                    else
                    {
                        result[1] = IO_TIMEOUT;
                    }
                }
                (void)interpreter_resume(pt, result, ctx->result_count);
            }
        }
    }

}

ErrorCode scheduler_wait_operation(uint8_t pt, uint32_t timeout_us, uint16_t *id)
{
    return interpreter_begin_operation(pt, timeout_us, id);
}

ErrorCode scheduler_operation_done(uint16_t operation_id, ErrorCode status, uint16_t length)
{
    if (operation_id == 0 || operation_id >= 0x8000u)
    {
        return SYS_INVALID_VALUE;
    }
    HalCompletion completion = {operation_id, status, length};
    uint8_t io = io_access_on_completion(&completion);
    status = completion.status;
    length = completion.length;
    uint32_t measured[2];
    uint8_t measure = meter_take_result(operation_id, status, length, measured);
    uint8_t generated = !measure && generator_take_result(operation_id, measured);
    measure |= generated;
    ErrorCode deviceTimeout = device_registry_timeout_status(operation_id);
    uint32_t deviceValues[2];
    uint8_t device = device_registry_take_result(operation_id, deviceValues);
    (void)interpreter_release_operation(operation_id);
    uint8_t count;
    (void)interpreter_count(&count);

    for (uint8_t pt = 0; pt < count; pt++)
    {
        ProtothreadContext *ctx;
        (void)interpreter_context(pt, &ctx);
        if (ctx->state != PT_WAITING || ctx->wait_reason != WAIT_OPERATION ||
            ctx->operation_id != operation_id)
        {
            continue;
        }
        uint32_t selectedElement;
        if (measure)
        {
            selectedElement = measured[0];
        }
        else
        {
            if (device)
            {
                selectedElement = deviceValues[0];
            }
            else
            {
                if (io == 3)
                {
                    selectedElement = length;
                }
                else
                {
                    selectedElement = status;
                }
            }
        }
        uint32_t selectedElement2;
        if (measure)
        {
            selectedElement2 = measured[1];
        }
        else
        {
            if (device)
            {
                selectedElement2 = deviceValues[1];
            }
            else
            {
                if (io == 3)
                {
                    selectedElement2 = status;
                }
                else
                {
                    selectedElement2 = length;
                }
            }
        }
        const uint32_t result[2] = {
            selectedElement,
            selectedElement2,
        };
        /* Arrival after the deadline is a timeout, even before the next scan. */
        if ((int64_t)(hal_time_us() - ctx->wake_us) >= 0)
        {
            if (generated)
            {
                generator_cancel_pt(pt);
            }
            (void)row_manager_cancel_operation(operation_id, 1);
            if (ctx->retry_pending)
            {
                (void)io_access_cancel_wait(operation_id);
                return interpreter_expire_retry(pt, IO_TIMEOUT);
            }
            uint32_t selectedElement3;
            if (measure || device || io == 3)
            {
                selectedElement3 = 0;
            }
            else
            {
                if (io)
                {
                    selectedElement3 = IO_TIMEOUT;
                }
                else
                {
                    selectedElement3 = HAL_TIMEOUT;
                }
            }
            uint32_t selectedElement22;
            if (device)
            {
                selectedElement22 = deviceTimeout;
            }
            else
            {
                if (measure || io == 3)
                {
                    selectedElement22 = IO_TIMEOUT;
                }
                else
                {
                    selectedElement22 = 0;
                }
            }
            const uint32_t timeout[2] = {
                selectedElement3,
                selectedElement22,
            };
            return interpreter_resume(pt, timeout, ctx->result_count);
        }
        row_manager_complete_operation(operation_id);
        return interpreter_resume(pt, result, ctx->result_count);
    }
    row_manager_complete_operation(operation_id);
    return ERR_OK; /* stale or cancelled completion */
}

ErrorCode scheduler_command(SchedulerCommand command, uint32_t token, SchedulerReply reply)
{
    if ((unsigned)command > CMD_DEBUG)
    {
        return SYS_INVALID_VALUE;
    }
    const SchedulerQueuedCommand item = {{.kind = (uint8_t)command}, token, reply};
    ErrorCode err = hal_queue_send(commands, &item);
    if (err == ERR_OK)
    {
#if defined(SBB_EXPERIMENT_DEADLINE_TIMER) && SBB_EXPERIMENT_DEADLINE_TIMER
        atomic_store_explicit(&deadline_commands_pending, 1, memory_order_release);
#endif
        scheduler_on_event(0);
    }
    return err;
}

static ErrorCode execute(SchedulerCommand command)
{
    if (configuration_held && command != CMD_STOP)
    {
        return PRG_STATE_NOT_ALLOWED;
    }
    uint8_t count;
    (void)interpreter_count(&count);
    if (count == 0)
    {
        return PRG_STATE_NOT_ALLOWED;
    }
    if (command == CMD_DEBUG)
    {
        return PRG_STATE_NOT_ALLOWED;
    }
    if (command == CMD_PAUSE_ALL)
    {
        if (paused || stopped)
        {
            return PRG_STATE_NOT_ALLOWED;
        }
#if defined(SBB_DIAG_DEADLINE_TRACE) && SBB_DIAG_DEADLINE_TRACE
        hal_deadline_trace_cancel();
#endif
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
        runtime_services_invalidate();
#endif
        paused = 1;
        device_registry_pause(1);
        meter_pause(1);
#if defined(SBB_EXPERIMENT_R2_DEADLINE_CONTINUATION) && SBB_EXPERIMENT_R2_DEADLINE_CONTINUATION
        urgent_mask = 0;
        hal_deadline_cancel();
#endif
    }
    else if (command == CMD_STOP)
    {
        if (stopped)
        {
            return PRG_STATE_NOT_ALLOWED;
        }
#if defined(SBB_EXPERIMENT_VM_BUS_RETRY) && SBB_EXPERIMENT_VM_BUS_RETRY
        interpreter_cancel_bus_retries();
#endif
#if defined(SBB_DIAG_DEADLINE_TRACE) && SBB_DIAG_DEADLINE_TRACE
        hal_deadline_trace_cancel();
#endif
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
        runtime_services_invalidate();
#endif
        meter_capture_cancel();

        for (uint8_t pt = 0; pt < count; pt++)
        {
            ProtothreadContext *ctx;
            (void)interpreter_context(pt, &ctx);
            if (io_access_cancel_wait(ctx->operation_id) == 1)
            {
                (void)interpreter_release_operation(ctx->operation_id);
            }
            if (device_registry_cancel_operation(ctx->operation_id) == 1)
            {
                interpreter_release_operation(ctx->operation_id);
            }
            (void)io_access_cancel_operation(ctx->operation_id);
            io_access_cancel_pt(pt);
            meter_cancel_pt(pt);
            generator_cancel_pt(pt);
            ctx->retry_pending = 0;
            ctx->state = PT_DONE;
            STATUS_DIRTY();
            ctx->wait_reason = WAIT_NONE;
            ctx->operation_id = 0;
        }
        device_registry_cancel_all();
        paused = 0;
        stopped = 1;
#if defined(SBB_EXPERIMENT_R2_DEADLINE_CONTINUATION) && SBB_EXPERIMENT_R2_DEADLINE_CONTINUATION
        urgent_mask = 0;
        hal_deadline_cancel();
#endif
        if (rows_bound)
        {
            return row_manager_detach_all();
        }
        else
        {
            return ERR_OK;
        }
    }
    else if (command == CMD_RESUME_ALL)
    {
        if (!paused || stopped)
        {
            return PRG_STATE_NOT_ALLOWED;
        }
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
        runtime_services_invalidate();
#endif
        paused = 0;
        device_registry_pause(0);
        meter_pause(0); /* resume without rewinding suspended waits */
    }
    else
    {
        if (!stopped && ran)
        {
            return PRG_STATE_NOT_ALLOWED;
        }
        if (io_access_quiescent() != ERR_OK || device_registry_quiescent() != ERR_OK ||
            meter_quiescent() != ERR_OK || generator_quiescent() != ERR_OK)
        {
            return HAL_BUSY;
        }
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
        runtime_services_invalidate();
#endif
        for (uint8_t pt = 0; pt < count; pt++)
        {
            uint8_t enabled;
            (void)interpreter_autostart(pt, &enabled);
            if (enabled)
            {
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
                logical_open[pt] = 0;
                logical_us[pt] = 0;
#endif
                (void)interpreter_reset_context(pt);
            }
        }
        (void)device_registry_start();
        meter_pause(0);
        stopped = 0;
    }
    return ERR_OK;
}

#if defined(SBB_EXPERIMENT_VM_PUBLISH_WORKER) && SBB_EXPERIMENT_VM_PUBLISH_WORKER
void scheduler_poll_async_services(void)
{
    RuntimePublishOutput output;
    if (runtime_services_publish_take(&output) && !output.retired)
    {
        LIGHT_SPAN(820);
        ErrorCode err = interpreter_publication_done(
            output.pt, output.epoch, output.continuation_pc, output.arg_count, output.result);
        LIGHT_SPAN(821);
        if (err != ERR_OK)
        {
            diagnostics_log(
                LOG_WARNING, LOG_SOURCE_SCHEDULER, err, output.pt, (int32_t)output.continuation_pc);
        }
    }
}
#endif
#if (defined(SBB_DIAG_TIMER_PERF) && SBB_DIAG_TIMER_PERF) ||                                       \
    (defined(SBB_EXPERIMENT_COMMAND_DRAIN_COLD_SPLIT) && SBB_EXPERIMENT_COMMAND_DRAIN_COLD_SPLIT)
__attribute__((noipa)) static void drainCommandsNonempty(void)
{
#include "drain_nonempty.inc"
}
#endif
#if ((defined(SBB_EXPERIMENT_VM_PUBLISH_WORKER) && SBB_EXPERIMENT_VM_PUBLISH_WORKER) ||            \
     (defined(SBB_EXPERIMENT_SCHEDULER_COMMAND_EMPTY_HINT) &&                                      \
      SBB_EXPERIMENT_SCHEDULER_COMMAND_EMPTY_HINT)) &&                                             \
    defined(__GNUC__) && !defined(__clang__)
__attribute__((noipa)) /* Keep the exact audited IRAM symbol, no $part$ clone. */
#endif
static void
drain_commands(void)
{
#if defined(SBB_EXPERIMENT_VM_PUBLISH_WORKER) && SBB_EXPERIMENT_VM_PUBLISH_WORKER
    scheduler_poll_async_services();
    if (runtime_services_publish_pending())
    {
        return; /* Keep command wake/queue until atomic service retires. */
    }
#endif
#if defined(SBB_EXPERIMENT_SCHEDULER_COMMAND_EMPTY_HINT) &&                                        \
    SBB_EXPERIMENT_SCHEDULER_COMMAND_EMPTY_HINT
    if (!atomic_exchange_explicit(&deadline_commands_pending, 0, memory_order_acq_rel))
    {
        return;
    }
#elif defined(SBB_EXPERIMENT_DEADLINE_TIMER) && SBB_EXPERIMENT_DEADLINE_TIMER
    atomic_store_explicit(&deadline_commands_pending, 0, memory_order_release);
#endif
#if (defined(SBB_DIAG_TIMER_PERF) && SBB_DIAG_TIMER_PERF) ||                                       \
    (defined(SBB_EXPERIMENT_COMMAND_DRAIN_COLD_SPLIT) && SBB_EXPERIMENT_COMMAND_DRAIN_COLD_SPLIT)
    drainCommandsNonempty();
#else
#include "drain_nonempty.inc"
#endif
}

uint32_t scheduler_wait_us(void)
{
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
    if (!r2ServiceAllowed())
    {
        return 1000u; /* Startup waits for the worker notice. */
    }
#endif
    if (rows_bound && scheduler_rows_detach_status() != ERR_OK)
    {
        return 1000;
    }
    uint32_t wait = 1000u;
    if (paused || stopped)
    {
        return wait;
    }
    uint8_t count;
    (void)interpreter_count(&count);
    const uint64_t now = hal_time_us();

    for (uint8_t pt = 0; pt < count; pt++)
    {
        ProtothreadContext *ctx;
        (void)interpreter_context(pt, &ctx);
        if (ctx->state == PT_READY && !(ctx->debug_flags & 1u))
        {
            return 0;
        }
#if defined(SBB_EXPERIMENT_VM_PUBLISH_WORKER) && SBB_EXPERIMENT_VM_PUBLISH_WORKER
        if (ctx->wait_reason == WAIT_PUBLICATION)
        {
            continue;
        }
#endif
        if (ctx->state != PT_WAITING ||
            (ctx->wait_reason == WAIT_TOPIC && ctx->wake_us == UINT64_MAX))
        {
            continue;
        }
        const int64_t delta = (int64_t)(ctx->wake_us - now);
        if (delta <= 0)
        {
            return 0;
        }
        if ((uint64_t)delta < wait)
        {
            wait = (uint32_t)delta;
        }
    }
    return wait;
}

#if defined(SBB_EXPERIMENT_ROUND_ACCOUNTING_IRAM) && SBB_EXPERIMENT_ROUND_ACCOUNTING_IRAM
/* Same bookkeeping and command order; keep the pre-checkpoint prefix in RAM. */
static void __attribute__((noinline)) recordOrdinaryTurn(uint8_t pt, ProtothreadContext *ctx,
                                                         uint64_t turnStart, uint64_t *slowestUs,
                                                         uint8_t *slowestPt)
{
    uint64_t elapsed = hal_time_us() - turnStart;
    if (elapsed > *slowestUs)
    {
        *slowestUs = elapsed;
        *slowestPt = pt;
    }
    if (elapsed > ctx->turn_us_max)
    {
        if (elapsed > UINT32_MAX)
        {
            ctx->turn_us_max = UINT32_MAX;
        }
        else
        {
            ctx->turn_us_max = (uint32_t)elapsed;
        }
        STATUS_DIRTY();
    }
}
#endif

ErrorCode scheduler_round(void)
{
#if defined(SBB_DIAG_NATIVE_TIMER_PHASE) && SBB_DIAG_NATIVE_TIMER_PHASE
    sbb_native_timer_state.pollBefore = hal_native_timer_cycles();
    scheduler_native_timer_poll();
    sbb_native_timer_state.pollAfter = hal_native_timer_cycles();
#endif
    const uint64_t start = hal_time_us();
    uint8_t slowestPt = 0;
    uint64_t slowestUs = 0;
    LIGHT_SPAN(401);
    NATIVE_TIMER_MARK(401);
    drain_commands();
    LIGHT_SPAN(402);
    NATIVE_TIMER_MARK(402);
#if defined(SBB_EXPERIMENT_DEADLINE_TIMER) && SBB_EXPERIMENT_DEADLINE_TIMER
    if (deadline_failed)
    {
        return HAL_IO;
    }
    ErrorCode deadlineResult = scheduler_deadline_refresh();
    if (deadlineResult != ERR_OK)
    {
        return deadlineResult;
    }
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2 &&                             \
    (!defined(SBB_EXPERIMENT_R2_POST_WAKE_DISPATCH) || !SBB_EXPERIMENT_R2_POST_WAKE_DISPATCH)
    deadlineResult = scheduler_executor_checkpoint();
#if defined(SBB_DIAG_NATIVE_TIMER_PHASE) && SBB_DIAG_NATIVE_TIMER_PHASE
    sbb_native_timer_state.pollBefore = hal_native_timer_cycles();
    scheduler_native_timer_poll();
    sbb_native_timer_state.pollAfter = hal_native_timer_cycles();
#endif
    if (deadlineResult != ERR_OK)
    {
        return deadlineResult;
    }
#endif
#endif
    LIGHT_SPAN(403);
    NATIVE_TIMER_MARK(403);
    if (
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
        r2ServiceAllowed() &&
#endif
        !configuration_held && !paused && !stopped && (!run_guard || run_guard()) &&
        (!rows_bound || scheduler_rows_detach_status() == ERR_OK))
    {
        LIGHT_SPAN(404);
        NATIVE_TIMER_MARK(404);
        wake_waits();
#if defined(SBB_EXPERIMENT_R2_POST_WAKE_DISPATCH) && SBB_EXPERIMENT_R2_POST_WAKE_DISPATCH
        /* Dispatch the expirations we just discovered through the bounded
         * urgent path, before the ordinary D10 loop. Same checkpoint, moved. */
        uint32_t dispatchEpoch = program_epoch;
        deadlineResult = scheduler_executor_checkpoint();
#if defined(SBB_DIAG_NATIVE_TIMER_PHASE) && SBB_DIAG_NATIVE_TIMER_PHASE
        sbb_native_timer_state.pollBefore = hal_native_timer_cycles();
        scheduler_native_timer_poll();
        sbb_native_timer_state.pollAfter = hal_native_timer_cycles();
#endif
        if (deadlineResult != ERR_OK)
        {
            return deadlineResult;
        }
        if (dispatchEpoch != program_epoch || !deadline_allowed())
        {
            return ERR_OK;
        }
#endif
        uint8_t count;
        (void)interpreter_count(&count);
        uint8_t first;
        if (count)
        {
            first = cursor % count;
        }
        else
        {
            first = 0;
        }
#if defined(SBB_EXPERIMENT_DEADLINE_TIMER) && SBB_EXPERIMENT_DEADLINE_TIMER
        uint8_t urgent = UINT8_MAX;

        for (uint8_t n = 0; n < count; ++n)
        {
            uint8_t candidate = (uint8_t)((first + n) % count);
            if ((urgent_mask & (UINT32_C(1) << candidate)) &&
                (urgent == UINT8_MAX ||
                 (int64_t)(urgent_time[candidate] - urgent_time[urgent]) < 0))
            {
                urgent = candidate;
            }
        }
        if (urgent != UINT8_MAX)
        {
            first = urgent;
        }
#endif
        uint32_t epoch = program_epoch;
        for (uint8_t i = 0; i < count && !paused && !stopped && epoch == program_epoch &&
#if defined(SBB_EXPERIMENT_R2_DEADLINE_CONTINUATION) && SBB_EXPERIMENT_R2_DEADLINE_CONTINUATION
                            !urgent_mask && /* checkpoint already supplied one ordinary fragment */
#endif
                            (!rows_bound || scheduler_rows_detach_status() == ERR_OK);
             i++)
        {
            const uint8_t pt = (uint8_t)((first + i) % count);
            ProtothreadContext *ctx;
            (void)interpreter_context(pt, &ctx);
            if (ctx->state != PT_READY || (ctx->debug_flags & 1u))
            {
                continue;
            }
            TurnResult result;
            const uint64_t turnStart = hal_time_us();
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
#if !defined(SBB_EXPERIMENT_R2_DEADLINE_CONTINUATION) || !SBB_EXPERIMENT_R2_DEADLINE_CONTINUATION
            urgent_mask &= ~(UINT32_C(1) << pt);
#endif
            LIGHT_SPAN(405);
            NATIVE_TIMER_MARK(405);
            (void)r2_run(
                pt, &result, D10_INSTRUCTIONS_PER_TURN, deadline_ready && hal_deadline_active());
#elif defined(SBB_EXPERIMENT_DEADLINE_TIMER) && SBB_EXPERIMENT_DEADLINE_TIMER
            urgent_mask &= ~(UINT32_C(1) << pt);
            if (deadline_ready && hal_deadline_active())
            {
                (void)interpreter_run_deadline_turn(pt, &result, D10_INSTRUCTIONS_PER_TURN, 1);
            }
            else
            {
                (void)interpreter_run_turn(pt, &result);
            }
#else
            (void)interpreter_run_turn(pt, &result);
#endif
            LIGHT_SPAN(406);
            NATIVE_TIMER_MARK(406);
            ran = 1;
#if defined(SBB_EXPERIMENT_ROUND_ACCOUNTING_IRAM) && SBB_EXPERIMENT_ROUND_ACCOUNTING_IRAM
            recordOrdinaryTurn(pt, ctx, turnStart, &slowestUs, &slowestPt);
#else
            uint64_t elapsed = hal_time_us() - turnStart;
            if (elapsed > slowestUs)
            {
                slowestUs = elapsed;
                slowestPt = pt;
            }
            if (elapsed > ctx->turn_us_max)
            {
                if (elapsed > UINT32_MAX)
                {
                    ctx->turn_us_max = UINT32_MAX;
                }
                else
                {
                    ctx->turn_us_max = (uint32_t)elapsed;
                }
                STATUS_DIRTY();
            }
#endif
            cursor = (uint8_t)((pt + 1u) % count);
            LIGHT_SPAN(407);
            NATIVE_TIMER_MARK(407);
            drain_commands();
            LIGHT_SPAN(408);
            NATIVE_TIMER_MARK(408);
#if defined(SBB_EXPERIMENT_DEADLINE_TIMER) && SBB_EXPERIMENT_DEADLINE_TIMER
            deadlineResult = scheduler_deadline_refresh();
            if (deadlineResult != ERR_OK)
            {
                return deadlineResult;
            }
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
            deadlineResult = scheduler_executor_checkpoint();
#if defined(SBB_DIAG_NATIVE_TIMER_PHASE) && SBB_DIAG_NATIVE_TIMER_PHASE
            sbb_native_timer_state.pollBefore = hal_native_timer_cycles();
            scheduler_native_timer_poll();
            sbb_native_timer_state.pollAfter = hal_native_timer_cycles();
#endif
            if (deadlineResult != ERR_OK)
            {
                return deadlineResult;
            }
#endif
#endif
        }
    }
    LIGHT_SPAN(410);
    NATIVE_TIMER_MARK(410);
    const uint64_t elapsed = hal_time_us() - start;
    if (elapsed > D12_SLOW_ROUND_US)
    {
        int32_t selectedArg1;
        if (elapsed > INT32_MAX)
        {
            selectedArg1 = INT32_MAX;
        }
        else
        {
            selectedArg1 = (int32_t)elapsed;
        }
        diagnostics_log(LOG_WARNING, LOG_SOURCE_SCHEDULER, 0xF004, slowestPt, selectedArg1);
    }
#if defined(SBB_DIAG_NATIVE_TIMER_PHASE) && SBB_DIAG_NATIVE_TIMER_PHASE
    sbb_native_timer_state.pollBefore = hal_native_timer_cycles();
    scheduler_native_timer_poll();
    sbb_native_timer_state.pollAfter = hal_native_timer_cycles();
#endif
    return ERR_OK;
}

ErrorCode scheduler_post_command(const RuntimeCommand *command)
{
    if (command == NULL || command->kind > CMD_SET_ROWS)
    {
        return SYS_INVALID_VALUE;
    }
    const SchedulerQueuedCommand item = {*command, 0, NULL};
    ErrorCode err = hal_queue_send(commands, &item);
    if (err == ERR_OK)
    {
#if defined(SBB_EXPERIMENT_DEADLINE_TIMER) && SBB_EXPERIMENT_DEADLINE_TIMER
        atomic_store_explicit(&deadline_commands_pending, 1, memory_order_release);
#endif
        scheduler_on_event(0);
    }
    return err;
}

ErrorCode scheduler_next_wake(uint64_t *wake_us)
{
    if (wake_us == NULL)
    {
        return SYS_INVALID_VALUE;
    }
    *wake_us = hal_time_us() + scheduler_wait_us();
    return ERR_OK;
}

/* PRG-03: called only by runtime, never by comm or a bus callback. */
void scheduler_set_command_handler(void (*handler)(const RuntimeCommand *))
{
    command_handler = handler;
}

ErrorCode scheduler_stop_all(void)
{
    return execute(CMD_STOP);
}

ErrorCode scheduler_start_all(void)
{
    return execute(CMD_START);
}

void scheduler_program_changed(void)
{
#if defined(SBB_DIAG_DEADLINE_TRACE) && SBB_DIAG_DEADLINE_TRACE
    hal_deadline_trace_cancel();
#endif
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
    runtime_services_invalidate();
    memset(logical_open, 0, sizeof logical_open);
    memset(logical_us, 0, sizeof logical_us);
#endif
    program_epoch++;
    cursor = paused = ran = 0;
    stopped = 1;
#if defined(SBB_DIAG_R2_CRITICAL_WINDOW_TRACE) && SBB_DIAG_R2_CRITICAL_WINDOW_TRACE
    hal_critical_window_program(program_epoch);
#endif
#if defined(SBB_EXPERIMENT_DEADLINE_TIMER) && SBB_EXPERIMENT_DEADLINE_TIMER
    urgent_mask = 0;
    hal_deadline_cancel();
#endif
}

uint8_t scheduler_execution_enabled(void)
{
    return !stopped;
}

void scheduler_set_run_guard(uint8_t (*guard)(void))
{
    run_guard = guard;
}

void scheduler_set_debug_handler(void (*handler)(void))
{
    debug_handler = handler;
}

void scheduler_set_debug_pause_handler(void (*handler)(uint16_t, uint32_t))
{
    debug_pause_handler = handler;
}

uint8_t scheduler_globally_paused(void)
{
    return paused;
}

ErrorCode scheduler_pause_all(void)
{
    return execute(CMD_PAUSE_ALL);
}

void scheduler_configuration_hold(uint8_t held)
{
    configuration_held = held != 0;
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
    if (held)
    {
        runtime_services_invalidate();
    }
#endif
#if defined(SBB_EXPERIMENT_DEADLINE_TIMER) && SBB_EXPERIMENT_DEADLINE_TIMER
    if (held)
    {
        urgent_mask = 0;
        hal_deadline_cancel();
#if defined(SBB_DIAG_DEADLINE_TRACE) && SBB_DIAG_DEADLINE_TRACE
        hal_deadline_trace_cancel();
#endif
    }
#endif
}

#if defined(SBB_EXPERIMENT_DEADLINE_TIMER) && SBB_EXPERIMENT_DEADLINE_TIMER
static uint8_t deadline_allowed(void)
{
    return
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
        r2ServiceAllowed() &&
#endif
        !deadline_failed && !configuration_held && !paused && !stopped &&
        (!run_guard || run_guard()) && (!rows_bound || scheduler_rows_detach_status() == ERR_OK);
}

ErrorCode scheduler_deadline_start(HalQueue *queue)
{
    ErrorCode err = hal_deadline_init(queue);
    deadline_ready = err == ERR_OK;
    return err;
}

ErrorCode scheduler_deadline_refresh(void)
{
    if (!deadline_ready)
    {
        return ERR_OK;
    }
    if (!deadline_allowed())
    {
        hal_deadline_cancel();
        urgent_mask = 0;
        if (deadline_failed)
        {
            return HAL_IO;
        }
        else
        {
            return ERR_OK;
        }
    }
    uint8_t count;
    interpreter_count(&count);
    uint64_t earliest = UINT64_MAX;

    for (uint8_t pt = 0; pt < count; ++pt)
    {
        ProtothreadContext *ctx;
        interpreter_context(pt, &ctx);
        if (ctx->state != PT_READY || ctx->debug_flags & 1u)
        {
            urgent_mask &= ~(UINT32_C(1) << pt);
        }
#if defined(SBB_EXPERIMENT_VM_PUBLISH_WORKER) && SBB_EXPERIMENT_VM_PUBLISH_WORKER
        if (ctx->wait_reason == WAIT_PUBLICATION)
        {
            continue;
        }
#endif
        if (ctx->state != PT_WAITING ||
            (ctx->wait_reason == WAIT_TOPIC && ctx->wake_us == UINT64_MAX))
        {
            continue;
        }
        if (earliest == UINT64_MAX || (int64_t)(ctx->wake_us - earliest) < 0)
        {
            earliest = ctx->wake_us;
        }
    }
    if (urgent_mask)
    {
        earliest = hal_time_us();
    }
    if (earliest == UINT64_MAX)
    {
        hal_deadline_cancel();
        return ERR_OK;
    }
    ErrorCode err = hal_deadline_arm(earliest);
    if (err != ERR_OK)
    {
        deadline_failed = 1;
    }
    return err;
}
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
/* Apply commands at a turn boundary, then serve expired waits with bounded
 * fragments. Ordinary work still gets a turn, so frequent deadlines cannot
 * monopolize the VM. No service lock is retained across user execution. */
#if defined(SBB_EXPERIMENT_EARLY_WAKE_HANDOFF) && SBB_EXPERIMENT_EARLY_WAKE_HANDOFF
static __attribute__((noinline)) void deadlineAcknowledge(void)
{
#if defined(SBB_DIAG_NATIVE_TIMER_PHASE) && SBB_DIAG_NATIVE_TIMER_PHASE
    sbb_native_timer_state.liveCycles[3] = hal_native_timer_cycles();
    sbb_native_timer_state.liveSequence[3] = sbb_native_timer_state.waitSequence;
#endif
    hal_deadline_ack();
    if (!hal_deadline_pending())
    {
        return;
    }
    uint64_t started = hal_time_us();

    /* Yield to commands, stop or the retry budget. The original deadline
     * check still prevents an early user instruction. */
    while (hal_deadline_pending() && hal_time_us() - started < 64u)
    {
        if (atomic_load_explicit(&deadline_commands_pending, memory_order_acquire) ||
            !deadline_allowed())
        {
            break;
        }
        hal_deadline_ack();
    }
}
#endif

ErrorCode scheduler_executor_checkpoint(void)
{
#if defined(SBB_DIAG_NATIVE_TIMER_PHASE) && SBB_DIAG_NATIVE_TIMER_PHASE
    sbb_native_timer_state.liveCycles[1] = hal_native_timer_cycles();
    sbb_native_timer_state.liveSequence[1] = sbb_native_timer_state.waitSequence;
#endif
#if defined(SBB_DIAG_R2_CHECKPOINT_STAGES) && SBB_DIAG_R2_CHECKPOINT_STAGES
    hal_latency_light_span(900u + hal_deadline_pending());
#endif
    if (!deadline_ready)
    {
        return ERR_OK;
    }
    if (!deadline_failed && !hal_deadline_pending() && !urgent_mask &&
        !atomic_load_explicit(&deadline_commands_pending, memory_order_acquire))
    {
#if defined(SBB_DIAG_R2_CHECKPOINT_STAGES) && SBB_DIAG_R2_CHECKPOINT_STAGES
        hal_latency_light_span(909);
#endif
        return ERR_OK;
    }
#if defined(SBB_DIAG_R2_CAUSAL_TIMING) && SBB_DIAG_R2_CAUSAL_TIMING
    if (hal_deadline_pending())
    {
        hal_causal_checkpoint(0);
    }
#endif
    drain_commands();
#if defined(SBB_DIAG_NATIVE_TIMER_PHASE) && SBB_DIAG_NATIVE_TIMER_PHASE
    sbb_native_timer_state.liveCycles[2] = hal_native_timer_cycles();
    sbb_native_timer_state.liveSequence[2] = sbb_native_timer_state.waitSequence;
#endif

    uint32_t epoch = program_epoch;
    uint32_t served = 0;
#if defined(SBB_DIAG_R2_CHECKPOINT_STAGES) && SBB_DIAG_R2_CHECKPOINT_STAGES
    hal_latency_light_span(902);
#endif
#if defined(SBB_DIAG_R2_CAUSAL_TIMING) && SBB_DIAG_R2_CAUSAL_TIMING
    hal_causal_checkpoint(1);
#endif
#if defined(SBB_DIAG_R2_CHECKPOINT_STAGES) && SBB_DIAG_R2_CHECKPOINT_STAGES
    uint8_t permitted = deadline_allowed();
    uint32_t selectedSpan;
    if (permitted)
    {
        selectedSpan = 903;
    }
    else
    {
        selectedSpan = 904;
    }
    hal_latency_light_span(selectedSpan);
    if (!permitted)
    {
        hal_deadline_cancel();
        urgent_mask = 0;
        if (deadline_failed)
        {
            return HAL_IO;
        }
        else
        {
            return ERR_OK;
        }
    }
#else
    if (!deadline_allowed())
    {
        hal_deadline_cancel();
        urgent_mask = 0;
        if (deadline_failed)
        {
            return HAL_IO;
        }
        else
        {
            return ERR_OK;
        }
    }
#endif
#if defined(SBB_DIAG_R2_CAUSAL_TIMING) && SBB_DIAG_R2_CAUSAL_TIMING
    hal_causal_checkpoint(2);
#endif
#if defined(SBB_EXPERIMENT_EARLY_WAKE_HANDOFF) && SBB_EXPERIMENT_EARLY_WAKE_HANDOFF
    deadlineAcknowledge();
#else
    hal_deadline_ack();
#endif
#if defined(SBB_DIAG_R2_CHECKPOINT_STAGES) && SBB_DIAG_R2_CHECKPOINT_STAGES
    hal_latency_light_span(905);
#endif
    wake_waits();
#if defined(SBB_DIAG_R2_CHECKPOINT_STAGES) && SBB_DIAG_R2_CHECKPOINT_STAGES
    hal_latency_light_span(906);
#endif
    uint8_t count;
    interpreter_count(&count);
#if defined(SBB_EXPERIMENT_R2_FIRST_RESUME_DISPATCH) && SBB_EXPERIMENT_R2_FIRST_RESUME_DISPATCH
    uint32_t remainder = 0;
    uint8_t firstLeft = count;

    /* At most count first steps plus count continuations: <=count*16
     * instructions. A NEW wait may reuse a PT, never an old ready turn. */
    for (unsigned n = 0; n < 2u * count; ++n)
    {
        drain_commands();
        if (!deadline_allowed() || epoch != program_epoch)
        {
            break;
        }
        uint8_t chosen = UINT8_MAX;
        uint8_t fresh = 0;

        for (unsigned pass = 0; pass < 2 && chosen == UINT8_MAX; ++pass)
        {
            uint32_t eligible;
            if (pass)
            {
                eligible = remainder;
            }
            else
            {
                if (firstLeft)
                {
                    eligible = urgent_mask;
                }
                else
                {
                    eligible = 0;
                }
            }

            for (uint8_t i = 0; i < count; ++i)
            {
                uint8_t pt = (uint8_t)((urgent_cursor + i) % count);
                ProtothreadContext *ctx;
                interpreter_context(pt, &ctx);
                if (!(eligible & (UINT32_C(1) << pt)) || ctx->state != PT_READY ||
                    (ctx->debug_flags & 1u) || (pass && !logical_open[pt]))
                {
                    continue;
                }
                if (chosen == UINT8_MAX || (int64_t)(urgent_time[pt] - urgent_time[chosen]) < 0)
                {
                    chosen = pt;
                }
            }
            if (chosen != UINT8_MAX)
            {
                fresh = !pass;
            }
        }
        if (chosen == UINT8_MAX)
        {
            break;
        }
        uint32_t bit = UINT32_C(1) << chosen;
        served |= bit;
        remainder &= ~bit;
        if (fresh)
        {
            urgent_mask &= ~bit;
            --firstLeft;
        }
        urgent_cursor = (uint8_t)((chosen + 1u) % count);
#if defined(SBB_DIAG_R2_CHECKPOINT_STAGES) && SBB_DIAG_R2_CHECKPOINT_STAGES
        hal_latency_light_span(907);
#endif
        TurnResult result;
        uint16_t selectedLimit;
        if (fresh)
        {
            selectedLimit = 1;
        }
        else
        {
            selectedLimit = SBB_RUNTIME_FRAGMENT_INSTRUCTIONS - 1u;
        }
        ErrorCode err = r2_run(chosen, &result, selectedLimit, 0);
        ran = 1;
        if (err != ERR_OK)
        {
            return err;
        }
        if (epoch != program_epoch)
        {
            break;
        }
        if (fresh && result == TURN_READY && logical_open[chosen])
        {
            remainder |= bit;
        }
        wake_waits();
    }
#else
#if defined(SBB_EXPERIMENT_R2_DEADLINE_FIRST_STEP) && SBB_EXPERIMENT_R2_DEADLINE_FIRST_STEP
    uint32_t remainder = 0;
#endif
    for (unsigned n = 0; n < count; ++n)
    {
        drain_commands();
        if (!deadline_allowed() || epoch != program_epoch)
        {
            break;
        }
        uint8_t chosen = UINT8_MAX;

        for (uint8_t i = 0; i < count; ++i)
        {
            uint8_t pt = (uint8_t)((urgent_cursor + i) % count);
            ProtothreadContext *ctx;
            interpreter_context(pt, &ctx);
            if (
#if !defined(SBB_EXPERIMENT_R2_DEADLINE_REENTRY) || !SBB_EXPERIMENT_R2_DEADLINE_REENTRY
                (served & (UINT32_C(1) << pt)) ||
#endif
                !(urgent_mask & (UINT32_C(1) << pt)) || ctx->state != PT_READY ||
                (ctx->debug_flags & 1u))
            {
                continue;
            }
            if (chosen == UINT8_MAX || (int64_t)(urgent_time[pt] - urgent_time[chosen]) < 0)
            {
                chosen = pt;
            }
        }
        if (chosen == UINT8_MAX)
        {
            break;
        }
        served |= UINT32_C(1) << chosen;
#if !defined(SBB_EXPERIMENT_R2_DEADLINE_CONTINUATION) || !SBB_EXPERIMENT_R2_DEADLINE_CONTINUATION
        urgent_mask &= ~(UINT32_C(1) << chosen);
#endif
        urgent_cursor = (uint8_t)((chosen + 1u) % count);
        TurnResult result;
#if defined(SBB_EXPERIMENT_R2_DEADLINE_FIRST_STEP) && SBB_EXPERIMENT_R2_DEADLINE_FIRST_STEP
        ErrorCode err = r2_run(chosen, &result, 1, 0);
        ran = 1;
#else
        ErrorCode err = r2_run(chosen, &result, SBB_RUNTIME_FRAGMENT_INSTRUCTIONS, 0);
        ran = 1;
#endif
        if (err != ERR_OK)
        {
            return err;
        }
#if defined(SBB_EXPERIMENT_R2_DEADLINE_FIRST_STEP) && SBB_EXPERIMENT_R2_DEADLINE_FIRST_STEP
        if (result == TURN_READY && logical_open[chosen])
        {
            remainder |= UINT32_C(1) << chosen;
        }
#endif
        if (epoch != program_epoch)
        {
            break;
        }
        /* Reentry admits a NEW expired wait, not an unfinished ready turn.
         * The count-bounded loop and total instruction budget stay unchanged. */
        wake_waits();
    }
#if defined(SBB_EXPERIMENT_R2_DEADLINE_FIRST_STEP) && SBB_EXPERIMENT_R2_DEADLINE_FIRST_STEP
    /* Finish the SAME bounded fragment only after every due peer's first step.
     * No additional logical credit, no retained VM state outside Runtime. */
    for (unsigned n = 0; n < count && remainder; ++n)
    {
        drain_commands();
        if (!deadline_allowed() || epoch != program_epoch)
        {
            break;
        }
        uint8_t chosen = UINT8_MAX;

        for (uint8_t i = 0; i < count; ++i)
        {
            uint8_t pt = (uint8_t)((urgent_cursor + i) % count);
            ProtothreadContext *ctx;
            interpreter_context(pt, &ctx);
            if (!(remainder & (UINT32_C(1) << pt)) || !logical_open[pt] || ctx->state != PT_READY ||
                (ctx->debug_flags & 1u))
            {
                continue;
            }
            if (chosen == UINT8_MAX || (int64_t)(urgent_time[pt] - urgent_time[chosen]) < 0)
            {
                chosen = pt;
            }
        }
        if (chosen == UINT8_MAX)
        {
            break;
        }
        remainder &= ~(UINT32_C(1) << chosen);
        urgent_cursor = (uint8_t)((chosen + 1u) % count);
        TurnResult result;
        ErrorCode err = r2_run(chosen, &result, SBB_RUNTIME_FRAGMENT_INSTRUCTIONS - 1u, 0);
        ran = 1;
        if (err != ERR_OK)
        {
            return err;
        }
        if (epoch != program_epoch)
        {
            break;
        }
        wake_waits();
    }
#endif
#endif
    drain_commands();
    /* One ordinary fragment between groups. Prefer work not in this group;
     * fallback keeps progress when all live contexts are deadline-driven. */
    if (served && epoch == program_epoch && deadline_allowed())
    {
#if (defined(SBB_EXPERIMENT_R2_DEADLINE_SAFEPOINTS) && SBB_EXPERIMENT_R2_DEADLINE_SAFEPOINTS) ||   \
    (defined(SBB_EXPERIMENT_R2_ORDINARY_IRQ_PREEMPT) && SBB_EXPERIMENT_R2_ORDINARY_IRQ_PREEMPT)
        /* The consumed alarm cannot interrupt ordinary work. Arm its successor
         * before that work, which still gets at least one instruction. */
        ErrorCode refresh = scheduler_deadline_refresh();
        if (refresh != ERR_OK)
        {
            return refresh;
        }
#endif
        uint8_t chosen = UINT8_MAX;

        for (unsigned pass = 0; pass < 2 && chosen == UINT8_MAX; ++pass)
        {
            for (uint8_t i = 0; i < count; ++i)
            {
                uint8_t pt = (uint8_t)((cursor + i) % count);
                ProtothreadContext *ctx;
                interpreter_context(pt, &ctx);
                if (ctx->state != PT_READY || (ctx->debug_flags & 1u) ||
                    (!pass && (served & (UINT32_C(1) << pt))))
                {
                    continue;
                }
                chosen = pt;
                break;
            }
        }
        if (chosen != UINT8_MAX)
        {
            TurnResult result;
#if !defined(SBB_EXPERIMENT_R2_DEADLINE_CONTINUATION) || !SBB_EXPERIMENT_R2_DEADLINE_CONTINUATION
            urgent_mask &= ~(UINT32_C(1) << chosen);
#endif
            cursor = (uint8_t)((chosen + 1u) % count);
#if (defined(SBB_EXPERIMENT_R2_DEADLINE_SAFEPOINTS) && SBB_EXPERIMENT_R2_DEADLINE_SAFEPOINTS) ||   \
    (defined(SBB_EXPERIMENT_R2_ORDINARY_IRQ_PREEMPT) && SBB_EXPERIMENT_R2_ORDINARY_IRQ_PREEMPT)
            ErrorCode err =
                r2_run(chosen, &result, SBB_RUNTIME_FRAGMENT_INSTRUCTIONS, hal_deadline_active());
            ran = 1;
#else
            ErrorCode err = r2_run(chosen, &result, SBB_RUNTIME_FRAGMENT_INSTRUCTIONS, 0);
            ran = 1;
#endif
            if (err != ERR_OK)
            {
                return err;
            }
        }
    }
    drain_commands();
    return scheduler_deadline_refresh();
}
#endif
/* Keep the bounded burst in one stack frame. The approved margin applies to
 * the whole added call chain, not just each function frame independently. */
static inline __attribute__((always_inline)) ErrorCode deadlineCheckpointOne(uint32_t served,
                                                                             uint8_t *selected,
                                                                             uint16_t quantum)
{
    *selected = UINT8_MAX;
    if (!deadline_ready)
    {
        return ERR_OK;
    }
    if (!deadline_failed && !hal_deadline_pending() && !urgent_mask &&
        !atomic_load_explicit(&deadline_commands_pending, memory_order_acquire))
    {
        return ERR_OK;
    }
    drain_commands();
    if (!deadline_allowed())
    {
        hal_deadline_cancel();
        urgent_mask = 0;
        if (deadline_failed)
        {
            return HAL_IO;
        }
        else
        {
            return ERR_OK;
        }
    }
    /* Wake checks retain existing event-vs-timeout/cancellation semantics. */
#if defined(SBB_EXPERIMENT_EARLY_WAKE_HANDOFF) && SBB_EXPERIMENT_EARLY_WAKE_HANDOFF
    deadlineAcknowledge();
#else
    hal_deadline_ack();
#endif
    wake_waits();
    uint8_t count;
    interpreter_count(&count);
    uint8_t chosen = UINT8_MAX;

    for (uint8_t i = 0; i < count; ++i)
    {
        uint8_t pt = (uint8_t)((urgent_cursor + i) % count);
        ProtothreadContext *ctx;
        interpreter_context(pt, &ctx);
        if ((served & (UINT32_C(1) << pt)) || !(urgent_mask & (UINT32_C(1) << pt)) ||
            ctx->state != PT_READY || ctx->debug_flags & 1u)
        {
            continue;
        }
        if (chosen == UINT8_MAX || (int64_t)(urgent_time[pt] - urgent_time[chosen]) < 0)
        {
            chosen = pt;
        }
    }
    if (chosen != UINT8_MAX)
    {
        *selected = chosen;
        urgent_mask &= ~(UINT32_C(1) << chosen);
        urgent_cursor = (uint8_t)((chosen + 1u) % count);
        TurnResult result;
        uint64_t start = hal_time_us();
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
        logical_open[chosen] = 0;
        logical_us[chosen] = 0;
#endif
        (void)interpreter_run_deadline_turn(chosen, &result, quantum, 0);
        ran = 1;
        ProtothreadContext *ctx;
        interpreter_context(chosen, &ctx);
        uint64_t elapsed = hal_time_us() - start;
        if (elapsed > ctx->turn_us_max)
        {
            if (elapsed > UINT32_MAX)
            {
                ctx->turn_us_max = UINT32_MAX;
            }
            else
            {
                ctx->turn_us_max = (uint32_t)elapsed;
            }
            STATUS_DIRTY();
        }
        if (elapsed > D12_SLOW_ROUND_US)
        {
            diagnostics_log(LOG_WARNING, LOG_SOURCE_SCHEDULER, 0xF004, chosen, (int32_t)elapsed);
        }
        drain_commands();
    }
    return scheduler_deadline_refresh();
}

ErrorCode scheduler_deadline_checkpoint(void)
{
    uint8_t selected;
    return deadlineCheckpointOne(0, &selected, 64);
}

ErrorCode scheduler_deadline_checkpoint_budget(uint8_t *credits)
{
    if (!credits || *credits > SCHEDULER_DEADLINE_PASS_CREDITS)
    {
        return SYS_INVALID_VALUE;
    }
    if (!*credits)
    {
        if (!deadline_ready)
        {
            return ERR_OK;
        }
        if (atomic_load_explicit(&deadline_commands_pending, memory_order_acquire))
        {
            drain_commands();
        }
        return scheduler_deadline_refresh(); /* Lifecycle still progresses without VM credit. */
    }
    uint32_t served = 0;
    uint32_t epoch = program_epoch;

    while (*credits)
    {
        uint8_t selected;
#if defined(SBB_DEADLINE_URGENT_INSTRUCTIONS)
        const uint16_t quantum = SBB_DEADLINE_URGENT_INSTRUCTIONS;
#else
        const uint16_t quantum = 64;
#endif
        ErrorCode err = deadlineCheckpointOne(served, &selected, quantum);
        if (selected != UINT8_MAX)
        {
            --*credits;
            served |= UINT32_C(1) << selected;
        }
        if (err != ERR_OK)
        {
            return err;
        }
        if (selected == UINT8_MAX || epoch != program_epoch)
        {
            break;
        }
    }
    return ERR_OK;
}
#endif

#if !defined(SBB_EXPERIMENT_DEADLINE_TIMER) || !SBB_EXPERIMENT_DEADLINE_TIMER
ErrorCode scheduler_deadline_checkpoint_budget(uint8_t *credits)
{
    (void)credits;
    return HAL_NOT_SUPPORTED;
}
#endif

#if defined(SBB_DIAG_NATIVE_TIMER_PHASE) && SBB_DIAG_NATIVE_TIMER_PHASE
void scheduler_native_timer_poll(void)
{
    if (!sbb_native_timer_state.enabled)
    {
        return;
    }
    uint8_t count;
    ProtothreadContext *timed;
    ProtothreadContext *peer;
    if (interpreter_count(&count) != ERR_OK || count != 2 ||
        interpreter_context(0, &timed) != ERR_OK || interpreter_context(1, &peer) != ERR_OK)
    {
        return;
    }
    uint32_t counter = timed->locals[0];
    if (counter != sbb_native_timer_state.lastCounter)
    {
        hal_native_timer_sample(counter, timed->locals[10], (int32_t)timed->locals[3], peer->pc);
    }
}
#endif
