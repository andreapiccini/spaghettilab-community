/* Functional backend, never evidence of hardware timing. */
#include "hal_platform_services.h"
#include "error_codes.h"
#include <stdatomic.h>
#include <stddef.h>
#include "../deadline_trace.inc"
#include "../causal_timing_trace.inc"
#if defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE
void simRowLockTraceReset(void)
{
    rowTracePlatformReset();
}
#endif
#if defined(SBB_EXPERIMENT_DEADLINE_TIMER) && SBB_EXPERIMENT_DEADLINE_TIMER
static _Atomic(HalQueue *) queue;
static atomic_uint_fast64_t target;
static atomic_uchar armed;
static atomic_uchar pending;

void simDeadlineReset(void)
{
#if defined(SBB_DIAG_DEADLINE_TRACE) && SBB_DIAG_DEADLINE_TRACE
#if defined(SBB_DIAG_R2_SYSCALL_CONTEXT_TRACE) && SBB_DIAG_R2_SYSCALL_CONTEXT_TRACE
#if defined(SBB_DIAG_R2_CRITICAL_WINDOW_TRACE) && SBB_DIAG_R2_CRITICAL_WINDOW_TRACE
    criticalReset();
    criticalLive.serial = 0;
    sbb_critical_window_trace.current_epoch = 0;
#if defined(SBB_DIAG_R2_PUBLISH_COST_TRACE) && SBB_DIAG_R2_PUBLISH_COST_TRACE
    sbb_publish_cost_trace.current_epoch = 0;
#endif
#endif
    syscallPublication.sequence = syscallPublication.meta = syscallPublication.pc = 0;
    syscallIrqSeq = syscallIrqTime = syscallIrqMeta = syscallIrqPc = syscallIrqFlags =
        syscallIrqInvalid = 0;
    sbb_deadline_syscall_trace = (HalDeadlineSyscallTrace){0};
#endif
    traceRequest = traceIrq = tracePhase = traceIrqPhase = 0;
    sbb_deadline_resume_trace = (HalDeadlineResumeTrace){0};
    traceShort = 0;
    traceShortTarget = 0;
    sbb_deadline_lock_trace = (HalDeadlineLockTrace){0};
#endif
    queue = NULL;
    target = 0;
    armed = pending = 0;
}

uint64_t simDeadlineNext(void)
{
    if (armed)
    {
        return target;
    }
    else
    {
        return UINT64_MAX;
    }
}

void simDeadlineTick(void)
{
    if (armed && (int64_t)(hal_time_us() - target) >= 0)
    {
#if defined(SBB_DIAG_R2_SYSCALL_CONTEXT_TRACE) && SBB_DIAG_R2_SYSCALL_CONTEXT_TRACE
        /* Engine and Runtime may both poll. Only one publisher consumes this alarm. */
        if (!atomic_exchange(&armed, 0))
        {
            return;
        }
#else
        armed = 0;
#endif
        pending = 1;
#if defined(SBB_DIAG_R2_CAUSAL_TIMING) && SBB_DIAG_R2_CAUSAL_TIMING
        causalIrq(atomic_load(&target), (uint32_t)hal_time_us());
#endif
#if defined(SBB_DIAG_DEADLINE_TRACE) && SBB_DIAG_DEADLINE_TRACE
        atomic_store(&traceIrqPhase, atomic_load(&tracePhase));
#if defined(SBB_DIAG_R2_SYSCALL_CONTEXT_TRACE) && SBB_DIAG_R2_SYSCALL_CONTEXT_TRACE
        uint32_t before = atomic_load(&syscallPublication.sequence);
        uint32_t when = (uint32_t)hal_time_us();
        atomic_store(&traceIrq, when);
        syscallTraceIrq(when, before);
#else
        atomic_store(&traceIrq, (uint32_t)hal_time_us());
#endif
#endif
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
        (void)hal_runtime_deadline_signal();
#else
        HalCompletion wake = {HAL_OPERATION_WAKE, ERR_OK, 0};
        (void)hal_queue_send(queue, &wake);
#endif
    }
}

ErrorCode hal_deadline_init(HalQueue *q)
{
    if (!q)
    {
        return HAL_INVALID_PARAM;
    }
#if defined(SBB_SIM_THREADS) && defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
    /* A direct deadline wait must not depend on an unrelated periodic timer. */
    extern ErrorCode simSystemStartClock(void);
    ErrorCode err = simSystemStartClock();
    if (err != ERR_OK)
    {
        return err;
    }
#endif
    queue = q;
    target = 0;
    armed = pending = 0;
    return ERR_OK;
}

ErrorCode hal_deadline_arm(uint64_t at)
{
    if (!queue)
    {
        return HAL_INVALID_PARAM;
    }
    if (armed && target == at)
    {
        return ERR_OK;
    }
    target = at;
    armed = 1;
    pending = 0;
#if defined(SBB_DIAG_DEADLINE_TRACE) && SBB_DIAG_DEADLINE_TRACE
    deadlineTraceArm(at, hal_time_us());
    deadlineTraceArmed(at);
#endif
#if defined(SBB_DIAG_R2_CAUSAL_TIMING) && SBB_DIAG_R2_CAUSAL_TIMING
    causalArm(at, at);
#endif
    simDeadlineTick();
    return ERR_OK;
}

void hal_deadline_cancel(void)
{
    armed = pending = 0;
#if defined(SBB_DIAG_DEADLINE_TRACE) && SBB_DIAG_DEADLINE_TRACE
    traceShort = 0;
#endif
}

void hal_deadline_ack(void)
{
    pending = 0;
}

uint8_t hal_deadline_pending(void)
{
    simDeadlineTick();
    return pending;
}

uint8_t hal_deadline_active(void)
{
    return armed || hal_deadline_pending();
}
#else
ErrorCode hal_deadline_init(HalQueue *queue)
{
    (void)queue;
    return HAL_NOT_SUPPORTED;
}

ErrorCode hal_deadline_arm(uint64_t at)
{
    (void)at;
    return HAL_NOT_SUPPORTED;
}

void hal_deadline_cancel(void)
{
}

void hal_deadline_ack(void)
{
}

uint8_t hal_deadline_pending(void)
{
    return 0;
}

uint8_t hal_deadline_active(void)
{
    return 0;
}
#endif
