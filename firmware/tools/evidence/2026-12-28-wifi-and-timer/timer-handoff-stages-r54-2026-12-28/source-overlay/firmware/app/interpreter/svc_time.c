/**
 * @file svc_time.c
 * @brief Time services 0x0000-0x0003 (manual 7.8). Backlog: VM-05.
 *
 * Times on the stack are the low 32 bits of the µs clock; they are compared
 * by difference, so wrap-around (every ~71 minutes) does no harm (D86).
 */
#include "hal_platform_services.h"
#include "interpreter_private.h"

/* Put the protothread to sleep until `wake`. */
static void sleep_until(ProtothreadContext *ctx, uint64_t wake, TurnResult *result)
{
#if defined(SBB_DIAG_NATIVE_TIMER_PHASE) && SBB_DIAG_NATIVE_TIMER_PHASE
    if (ctx == contexts)
    {
        sbb_native_timer_state.waitSequence++;
    }
#endif
    ctx->wait_reason = WAIT_TIME;
    ctx->wake_us = wake;
#if defined(SBB_DIAG_DEADLINE_TRACE) && SBB_DIAG_DEADLINE_TRACE
    if (ptOf(ctx) == 0)
    {
        hal_deadline_trace_wait(wake);
    }
#endif
#if defined(SBB_DIAG_R2_CAUSAL_TIMING) && SBB_DIAG_R2_CAUSAL_TIMING
    if (ptOf(ctx) == 0)
    {
        hal_causal_wait(wake);
    }
#endif
    ctx->result_count = 0;
    *result = TURN_WAITING;
}

/* Backlog: VM-05. time_now -> i µs (low 32 bits). */
ErrorCode svc_time_now(ProtothreadContext *ctx, TurnResult *result)
{
    (void)result;
#if defined(SBB_DIAG_NATIVE_TIMER_PHASE) && SBB_DIAG_NATIVE_TIMER_PHASE
    uint32_t clockBefore = hal_native_timer_cycles();
#endif
    uint64_t now = hal_time_us();
#if defined(SBB_DIAG_NATIVE_TIMER_PHASE) && SBB_DIAG_NATIVE_TIMER_PHASE
    uint32_t clockAfter = hal_native_timer_cycles();
    sbb_native_timer_state.clockBefore = clockBefore;
    sbb_native_timer_state.clockAfter = clockAfter;
    sbb_native_timer_state.clockValue = (uint32_t)now;
    hal_native_timer_snapshot();
#endif
#if defined(SBB_DIAG_TIMER_PERF) && SBB_DIAG_TIMER_PERF
    if (ctx == contexts && sbb_perf_ready)
    {
        hal_timer_perf_sample((uint32_t)now);
    }
#endif
#if defined(SBB_DIAG_TIMER_RESIDUAL_MINI) && SBB_DIAG_TIMER_RESIDUAL_MINI
    if (ctx == contexts)
    {
        hal_timer_mini_value((uint32_t)now);
    }
#endif
#if defined(SBB_DIAG_R2_LATENCY_LIGHT) && SBB_DIAG_R2_LATENCY_LIGHT
    if (ptOf(ctx) == 0)
    {
        hal_latency_light_value((uint32_t)now);
    }
#endif
#if defined(SBB_DIAG_R2_CAUSAL_TIMING) && SBB_DIAG_R2_CAUSAL_TIMING
    if (ptOf(ctx) == 0)
    {
        hal_causal_value(now);
    }
#endif
    return push(ctx, (uint32_t)now);
}

/* Backlog: VM-05. wait_us(i µs); negative -> VM_INVALID_ARGUMENT. */
ErrorCode svc_wait_us(ProtothreadContext *ctx, TurnResult *result)
{
    const int32_t us = (int32_t)ARG(ctx, 1, 0);
    if (us < 0)
    {
        return VM_INVALID_ARGUMENT;
    }
    ctx->sp -= 1;
    sleep_until(ctx, hal_time_us() + (uint64_t)us, result);
    return ERR_OK;
}

/* Backlog: VM-05. wait_ms(i ms); negative -> VM_INVALID_ARGUMENT. */
ErrorCode svc_wait_ms(ProtothreadContext *ctx, TurnResult *result)
{
    const int32_t ms = (int32_t)ARG(ctx, 1, 0);
    if (ms < 0)
    {
        return VM_INVALID_ARGUMENT;
    }
    ctx->sp -= 1;
    sleep_until(ctx, hal_time_us() + (uint64_t)ms * 1000u, result);
    return ERR_OK;
}

/* Backlog: VM-05. wait_until(i µs, low 32 bits of the clock). A time in the
 * past (difference < 0) wakes at the next round. */
ErrorCode svc_wait_until(ProtothreadContext *ctx, TurnResult *result)
{
    const uint64_t now = hal_time_us();
    const int32_t delta = (int32_t)(ARG(ctx, 1, 0) - (uint32_t)now);
    ctx->sp -= 1;
    uint64_t selectedWake;
    if (delta > 0)
    {
        selectedWake = now + (uint64_t)delta;
    }
    else
    {
        selectedWake = now;
    }
    sleep_until(ctx, selectedWake, result);
    return ERR_OK;
}
