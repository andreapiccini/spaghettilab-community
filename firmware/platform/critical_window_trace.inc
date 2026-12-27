/* Runtime-only, fixed256B. No new ISR work, locks, heap or VM pointers. */
#if defined(SBB_DIAG_R2_CRITICAL_WINDOW_TRACE) && SBB_DIAG_R2_CRITICAL_WINDOW_TRACE
#include <string.h>
static HalCriticalWindowSample criticalCurrent;

static struct
{
    uint32_t serial;
    uint32_t phase;
    uint32_t phaseAt;
    uint32_t fragmentAt;
    uint32_t fragment_pt;
    uint32_t syscallAt;
    uint32_t syscall_meta;
    uint32_t syscall_pc;
} criticalLive;

volatile HalCriticalWindowTrace sbb_critical_window_trace;
_Static_assert(sizeof(HalCriticalWindowSample) == 104, "window record layout");
_Static_assert(sizeof(criticalCurrent) + sizeof(criticalLive) + sizeof(sbb_critical_window_trace) <=
                   256,
               "window256B budget");

static uint8_t criticalActive(void)
{
    return (criticalCurrent.flags & 1u) != 0;
}

static void criticalIncrement(volatile uint32_t *value)
{
    if (*value != UINT32_MAX)
    {
        ++*value;
    }
}

static void criticalInvalid(void)
{
    criticalCurrent.flags |= 16u;
    criticalIncrement(&sbb_critical_window_trace.invalid);
}

static uint32_t criticalAdd(uint32_t a, uint32_t b)
{
    if (b > UINT32_MAX - a)
    {
        criticalCurrent.flags |= 8u;
        return UINT32_MAX;
    }
    return a + b;
}

static void criticalCount(uint8_t syscall)
{
    uint32_t shift;
    if (syscall)
    {
        shift = 16;
    }
    else
    {
        shift = 0;
    }
    uint32_t count = (criticalCurrent.counts >> shift) & 65535u;
    if (count == 65535u)
    {
        criticalCurrent.flags |= 8u;
    }
    else
    {
        criticalCurrent.counts += UINT32_C(1) << shift;
    }
}

static uint32_t criticalClip(uint32_t begin, uint32_t end, uint32_t *clipped)
{
    if (end - begin >= UINT32_C(0x80000000))
    {
        criticalInvalid();
        return 0;
    }
    if ((int32_t)(end - criticalCurrent.deadline_us) <= 0)
    {
        return 0;
    }
    if ((int32_t)(begin - criticalCurrent.deadline_us) < 0)
    {
        begin = criticalCurrent.deadline_us;
    }
    *clipped = begin;
    return end - begin;
}

#include "publish_cost_trace.inc"
#include "row_lock_trace.inc"

static void criticalPhaseFlush(uint32_t now)
{
    uint32_t begin = 0;
    uint32_t span = criticalClip(criticalLive.phaseAt, now, &begin);
    if (span)
    {
        if (criticalLive.phase >= 14)
        {
            criticalInvalid();
        }
        else
        {
            uint32_t total = (uint32_t)criticalCurrent.phase_us[criticalLive.phase] + span;
            if (total > 65535u)
            {
                total = 65535u;
                criticalCurrent.flags |= 8u;
            }
            criticalCurrent.phase_us[criticalLive.phase] = (uint16_t)total;
        }
    }
    criticalLive.phaseAt = now;
}

static void criticalPhase(uint32_t phase)
{
    if (criticalActive())
    {
        criticalPhaseFlush((uint32_t)hal_time_us());
    }
    criticalLive.phase = phase;
}

static void criticalCancel(void)
{
    if (criticalActive())
    {
        criticalIncrement(&sbb_critical_window_trace.canceled);
    }
#if defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE
    rowTraceCancel(criticalActive());
#endif
    criticalCurrent.flags &= ~1u;
#if defined(SBB_DIAG_R2_PUBLISH_COST_TRACE) && SBB_DIAG_R2_PUBLISH_COST_TRACE
    publishCostCancel();
#endif
}

void hal_critical_window_program(uint32_t epoch)
{
    if (sbb_critical_window_trace.current_epoch != epoch)
    {
        criticalCancel();
    }
    sbb_critical_window_trace.current_epoch = epoch;
#if defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE
    sbb_row_lock_trace.current_epoch = epoch;
#endif
#if defined(SBB_DIAG_R2_PUBLISH_COST_TRACE) && SBB_DIAG_R2_PUBLISH_COST_TRACE
    sbb_publish_cost_trace.current_epoch = epoch;
#endif
}

static void criticalReset(void)
{
    uint32_t serial = criticalLive.serial;
    uint32_t epoch = sbb_critical_window_trace.current_epoch;
    memset(&criticalCurrent, 0, sizeof criticalCurrent);
    memset(&criticalLive, 0, sizeof criticalLive);
    criticalLive.serial = serial;
    /* Character copy avoids a large volatile structure temporary on the stack. */
    volatile unsigned char *p = (volatile unsigned char *)&sbb_critical_window_trace;

    for (unsigned i = 0; i < sizeof sbb_critical_window_trace; ++i)
    {
        p[i] = 0;
    }
    sbb_critical_window_trace.version = 1;
    sbb_critical_window_trace.current_epoch = epoch;
#if defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE
    rowTraceReset(epoch);
#endif
#if defined(SBB_DIAG_R2_PUBLISH_COST_TRACE) && SBB_DIAG_R2_PUBLISH_COST_TRACE
    publishCostReset(epoch);
#endif
}

static void criticalWait(uint32_t due, uint32_t now)
{
    if (criticalActive())
    {
        criticalInvalid();
        criticalCancel();
    }
    memset(&criticalCurrent, 0, sizeof criticalCurrent);
    if (!++criticalLive.serial)
    {
        ++criticalLive.serial;
    }
    criticalCurrent.id = criticalLive.serial;
    criticalCurrent.program_epoch = sbb_critical_window_trace.current_epoch;
    criticalCurrent.deadline_us = due;
    criticalCurrent.flags = 1;
    criticalLive.phaseAt = now;
#if defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE
    rowTraceWait();
#endif
#if defined(SBB_DIAG_R2_PUBLISH_COST_TRACE) && SBB_DIAG_R2_PUBLISH_COST_TRACE
    publishCostWait();
#endif
}

static void criticalArmed(uint32_t now)
{
    if (criticalActive())
    {
        criticalCurrent.armed_us = now;
        criticalCurrent.flags |= 4u;
    }
}

static void criticalReady(uint32_t now)
{
    if (criticalActive())
    {
        criticalCurrent.ready_us = now;
        criticalCurrent.flags |= 2u;
    }
}

void hal_critical_window_fragment_begin(uint8_t pt, uint64_t start)
{
    if (criticalLive.fragment_pt && criticalActive())
    {
        criticalInvalid();
    }
    criticalLive.fragmentAt = (uint32_t)start;
    criticalLive.fragment_pt = (uint32_t)pt + 1u;
}

static void criticalFragmentAccount(uint32_t end)
{
    if (!criticalActive() || !criticalLive.fragment_pt || criticalLive.fragment_pt == 1u)
    {
        return;
    }
    uint32_t begin = 0;
    uint32_t span = criticalClip(criticalLive.fragmentAt, end, &begin);
    if (!span)
    {
        return;
    }
    criticalCurrent.other_vm_us = criticalAdd(criticalCurrent.other_vm_us, span);
    criticalCount(0);
    if (span > criticalCurrent.fragment_max_us)
    {
        criticalCurrent.fragment_max_us = span;
        criticalCurrent.fragment_pt = criticalLive.fragment_pt - 1u;
        criticalCurrent.fragment_begin_us = begin;
    }
}

void hal_critical_window_fragment_end(uint64_t end)
{
    criticalFragmentAccount((uint32_t)end);
    criticalLive.fragment_pt = 0;
}

static void criticalSyscallBegin(uint8_t pt, uint32_t pc, uint16_t service)
{
    if (criticalLive.syscall_meta && criticalActive())
    {
        criticalInvalid();
    }
    criticalLive.syscallAt = (uint32_t)hal_time_us();
    criticalLive.syscall_pc = pc;
    criticalLive.syscall_meta = ((uint32_t)pt + 1u) << 16 | service;
#if defined(SBB_DIAG_R2_PUBLISH_COST_TRACE) && SBB_DIAG_R2_PUBLISH_COST_TRACE
    publishCostBegin(pt, pc, service, criticalLive.syscallAt);
#endif
}

static void criticalSyscallAccount(uint32_t end)
{
    if (!criticalActive() || !criticalLive.syscall_meta)
    {
        return;
    }
    uint32_t begin = 0;
    uint32_t span = criticalClip(criticalLive.syscallAt, end, &begin);
    if (!span)
    {
        return;
    }
    uint32_t post = 0;
    if ((criticalCurrent.flags & 2u) && (int32_t)(end - criticalCurrent.ready_us) > 0)
    {
        uint32_t after;
        if ((int32_t)(begin - criticalCurrent.ready_us) < 0)
        {
            after = criticalCurrent.ready_us;
        }
        else
        {
            after = begin;
        }
        post = end - after;
    }
    criticalCurrent.syscall_pre_us = criticalAdd(criticalCurrent.syscall_pre_us, span - post);
    criticalCurrent.syscall_post_us = criticalAdd(criticalCurrent.syscall_post_us, post);
    criticalCount(1);
    if (span > criticalCurrent.syscall_max_us)
    {
        criticalCurrent.syscall_max_us = span;
        criticalCurrent.syscall_meta = criticalLive.syscall_meta;
        criticalCurrent.syscall_pc = criticalLive.syscall_pc;
        criticalCurrent.syscall_begin_us = begin;
        criticalCurrent.syscall_end_us = end;
    }
}

static void criticalSyscallEnd(void)
{
    if (criticalLive.syscall_meta)
    {
        uint32_t now = (uint32_t)hal_time_us();
        criticalSyscallAccount(now);
#if defined(SBB_DIAG_R2_PUBLISH_COST_TRACE) && SBB_DIAG_R2_PUBLISH_COST_TRACE
        publishCostEnd(now);
#endif
    }
    criticalLive.syscall_meta = 0;
}

static void criticalFinish(uint32_t now)
{
    if (!criticalActive())
    {
        return;
    }
    if (!(criticalCurrent.flags & 2u) || now - criticalCurrent.deadline_us >= UINT32_C(0x80000000))
    {
        criticalInvalid();
        criticalCancel();
        return;
    }
    criticalPhaseFlush(now);
    /* Covers a fragment crossing first PT0 execution without double counting
     * its later end. In practice the live fragment is PT0 and is excluded. */
    criticalFragmentAccount(now);
    criticalSyscallAccount(now);
    criticalCurrent.resume_us = now;
#if defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE
    rowTraceFinish(now);
#endif
    if (!sbb_critical_window_trace.worst.id ||
        sbb_critical_window_trace.worst.program_epoch != criticalCurrent.program_epoch ||
        now - criticalCurrent.deadline_us >
            sbb_critical_window_trace.worst.resume_us - sbb_critical_window_trace.worst.deadline_us)
    {
#if defined(SBB_DIAG_R2_PUBLISH_COST_TRACE) && SBB_DIAG_R2_PUBLISH_COST_TRACE
        publishCostRecord();
#endif
        const unsigned char *a = (const unsigned char *)&criticalCurrent;
        volatile unsigned char *b = (volatile unsigned char *)&sbb_critical_window_trace.worst;

        for (unsigned i = 0; i < sizeof criticalCurrent; ++i)
        {
            b[i] = a[i];
        }
    }
    criticalCurrent.flags &= ~1u;
}
#endif
