/* Opt-in64B supplement; included by deadline_trace.inc once per backend. */
#if defined(SBB_DIAG_R2_SYSCALL_CONTEXT_TRACE) && SBB_DIAG_R2_SYSCALL_CONTEXT_TRACE
#include "syscall_trace_private.h"
#ifndef SBB_SYSCALL_TRACE_IRAM
#define SBB_SYSCALL_TRACE_IRAM
#endif
static SyscallPublication syscallPublication;
static atomic_uint syscallIrqSeq;
static atomic_uint syscallIrqTime;
static atomic_uint syscallIrqMeta;
static atomic_uint syscallIrqPc;
static atomic_uint syscallIrqFlags;
static atomic_uint syscallIrqInvalid;
volatile HalDeadlineSyscallTrace sbb_deadline_syscall_trace;
_Static_assert(sizeof(syscallPublication) + sizeof(syscallIrqSeq) + sizeof(syscallIrqTime) +
                       sizeof(syscallIrqMeta) + sizeof(syscallIrqPc) + sizeof(syscallIrqFlags) +
                       sizeof(syscallIrqInvalid) + sizeof(sbb_deadline_syscall_trace) <=
                   64,
               "syscall trace64B budget");

void hal_deadline_syscall_enter(uint8_t pt, uint32_t pc, uint16_t service)
{
    if (atomic_load_explicit(&traceRequest, memory_order_acquire) & 1u)
    {
#if defined(SBB_DIAG_R2_CRITICAL_WINDOW_TRACE) && SBB_DIAG_R2_CRITICAL_WINDOW_TRACE
        criticalSyscallBegin(pt, pc, service);
#endif
        syscallPublish(&syscallPublication, ((uint32_t)pt + 1u) << 16 | service, pc);
    }
}

void hal_deadline_syscall_exit(void)
{
    /* Clear even if Comm disabled the gate while the syscall was running. */
    if (atomic_load(&syscallPublication.meta))
    {
        syscallPublish(&syscallPublication, 0, 0);
    }
#if defined(SBB_DIAG_R2_CRITICAL_WINDOW_TRACE) && SBB_DIAG_R2_CRITICAL_WINDOW_TRACE
    criticalSyscallEnd();
#endif
}

static void syscallTraceReset(void)
{
    syscallPublish(&syscallPublication, 0, 0);
    sbb_deadline_syscall_trace = (HalDeadlineSyscallTrace){.version = 1};
}

static void SBB_SYSCALL_TRACE_IRAM syscallTraceIrq(uint32_t when, uint32_t before)
{
    /* Advisory gate only; payload synchronization is entirely seq_cst below. */
    if (!(atomic_load_explicit(&traceRequest, memory_order_relaxed) & 1u))
    {
        return;
    }
    uint32_t meta = 0;
    uint32_t pc = 0;
    uint32_t flags = 0;
    if (syscallSnapshot(&syscallPublication, before, &meta, &pc))
    {
        uint32_t selectedFlags = (1u);
        if (meta)
        {
            selectedFlags |= 2u;
        }
        flags = selectedFlags;
    }
    else
    {
        uint32_t bad = atomic_load(&syscallIrqInvalid);
#if defined(SBB_SIM_THREADS) && SBB_SIM_THREADS
        if (bad != UINT32_MAX && !atomic_compare_exchange_weak(&syscallIrqInvalid, &bad, bad + 1u))
        {
            atomic_store(&syscallIrqInvalid, UINT32_MAX);
        }
#else
        if (bad != UINT32_MAX)
        {
            atomic_store(&syscallIrqInvalid, bad + 1u);
        }
#endif
    }
    uint32_t seq = atomic_load(&syscallIrqSeq);
#if defined(SBB_SIM_THREADS) && SBB_SIM_THREADS
    /* Native polls may overlap a rearmed engine callback. One attempt only;
     * contention invalidates attribution for this boot rather than mixing IRQs. */
    if ((seq & 1u) || !atomic_compare_exchange_weak(&syscallIrqSeq, &seq, seq + 1u))
    {
        atomic_store(&syscallIrqInvalid, UINT32_MAX);
        return;
    }
#else
    /* ESP: a single core1 timer ISR is the only latch writer. Loads/stores only. */
    atomic_store(&syscallIrqSeq, seq + 1u);
#endif
    atomic_store(&syscallIrqTime, when);
    atomic_store(&syscallIrqMeta, meta);
    atomic_store(&syscallIrqPc, pc);
    atomic_store(&syscallIrqFlags, flags);
    atomic_store(&syscallIrqSeq, seq + 2u);
}

static void syscallTraceRecord(uint32_t irq, uint32_t deadline, uint8_t coherent)
{
    sbb_deadline_syscall_trace =
        (HalDeadlineSyscallTrace){.version = 1,
                                  .irq_us = irq,
                                  .deadline_us = deadline,
                                  .invalid_irq_samples = atomic_load(&syscallIrqInvalid)};
    if (!coherent || sbb_deadline_syscall_trace.invalid_irq_samples == UINT32_MAX)
    {
        return;
    }
    uint32_t first = atomic_load(&syscallIrqSeq);
    if (first & 1u)
    {
        return;
    }
    uint32_t time = atomic_load(&syscallIrqTime);
    uint32_t meta = atomic_load(&syscallIrqMeta);
    uint32_t pc = atomic_load(&syscallIrqPc);
    uint32_t flags = atomic_load(&syscallIrqFlags);
    if (first != atomic_load(&syscallIrqSeq) || time != irq)
    {
        return;
    }
    sbb_deadline_syscall_trace.context_meta = meta;
    sbb_deadline_syscall_trace.vm_pc = pc;
    sbb_deadline_syscall_trace.flags = flags;
}
#endif
