/* Opt-in64B supplement; included by deadline_trace.inc once per backend. */
#if defined(SBB_DIAG_R2_SYSCALL_CONTEXT_TRACE) && SBB_DIAG_R2_SYSCALL_CONTEXT_TRACE
#include "syscall_trace_private.h"
#ifndef SBB_SYSCALL_TRACE_IRAM
#define SBB_SYSCALL_TRACE_IRAM
#endif
static SyscallPublication syscall_publication;
static atomic_uint syscall_irq_seq,syscall_irq_time,syscall_irq_meta,syscall_irq_pc,syscall_irq_flags;
static atomic_uint syscall_irq_invalid;
volatile HalDeadlineSyscallTrace sbb_deadline_syscall_trace;
_Static_assert(sizeof(syscall_publication)+sizeof(syscall_irq_seq)+sizeof(syscall_irq_time)+
 sizeof(syscall_irq_meta)+sizeof(syscall_irq_pc)+sizeof(syscall_irq_flags)+
 sizeof(syscall_irq_invalid)+sizeof(sbb_deadline_syscall_trace)<=64,"syscall trace64B budget");
void hal_deadline_syscall_enter(uint8_t pt,uint32_t pc,uint16_t service)
{
    if(atomic_load_explicit(&trace_request,memory_order_acquire)&1u){
#if defined(SBB_DIAG_R2_CRITICAL_WINDOW_TRACE) && SBB_DIAG_R2_CRITICAL_WINDOW_TRACE
        critical_syscall_begin(pt,pc,service);
#endif
        syscall_publish(&syscall_publication,((uint32_t)pt+1u)<<16|service,pc);
    }
}
void hal_deadline_syscall_exit(void)
{
    /* Clear even if Comm disabled the gate while the syscall was running. */
    if(atomic_load(&syscall_publication.meta))syscall_publish(&syscall_publication,0,0);
#if defined(SBB_DIAG_R2_CRITICAL_WINDOW_TRACE) && SBB_DIAG_R2_CRITICAL_WINDOW_TRACE
    critical_syscall_end();
#endif
}
static void syscall_trace_reset(void)
{
    syscall_publish(&syscall_publication,0,0);
    sbb_deadline_syscall_trace=(HalDeadlineSyscallTrace){.version=1};
}
static void SBB_SYSCALL_TRACE_IRAM syscall_trace_irq(uint32_t when,uint32_t before)
{
    /* Advisory gate only; payload synchronization is entirely seq_cst below. */
    if(!(atomic_load_explicit(&trace_request,memory_order_relaxed)&1u))return;
    uint32_t meta=0,pc=0,flags=0;
    if(syscall_snapshot(&syscall_publication,before,&meta,&pc))flags=1u|(meta?2u:0u);
    else {
        uint32_t bad=atomic_load(&syscall_irq_invalid);
#if defined(SBB_SIM_THREADS) && SBB_SIM_THREADS
        if(bad!=UINT32_MAX&&!atomic_compare_exchange_weak(&syscall_irq_invalid,&bad,bad+1u))
            atomic_store(&syscall_irq_invalid,UINT32_MAX);
#else
        if(bad!=UINT32_MAX)atomic_store(&syscall_irq_invalid,bad+1u);
#endif
    }
    uint32_t seq=atomic_load(&syscall_irq_seq);
#if defined(SBB_SIM_THREADS) && SBB_SIM_THREADS
    /* Native polls may overlap a rearmed engine callback. One attempt only;
     * contention invalidates attribution for this boot rather than mixing IRQs. */
    if((seq&1u)||!atomic_compare_exchange_weak(&syscall_irq_seq,&seq,seq+1u)) {
        atomic_store(&syscall_irq_invalid,UINT32_MAX);return;
    }
#else
    /* ESP: a single core1 timer ISR is the only latch writer. Loads/stores only. */
    atomic_store(&syscall_irq_seq,seq+1u);
#endif
    atomic_store(&syscall_irq_time,when);atomic_store(&syscall_irq_meta,meta);
    atomic_store(&syscall_irq_pc,pc);atomic_store(&syscall_irq_flags,flags);
    atomic_store(&syscall_irq_seq,seq+2u);
}
static void syscall_trace_record(uint32_t irq,uint32_t deadline,uint8_t coherent)
{
    sbb_deadline_syscall_trace=(HalDeadlineSyscallTrace){.version=1,.irq_us=irq,
        .deadline_us=deadline,.invalid_irq_samples=atomic_load(&syscall_irq_invalid)};
    if(!coherent||sbb_deadline_syscall_trace.invalid_irq_samples==UINT32_MAX)return;
    uint32_t first=atomic_load(&syscall_irq_seq);
    if(first&1u)return;
    uint32_t time=atomic_load(&syscall_irq_time),meta=atomic_load(&syscall_irq_meta);
    uint32_t pc=atomic_load(&syscall_irq_pc),flags=atomic_load(&syscall_irq_flags);
    if(first!=atomic_load(&syscall_irq_seq)||time!=irq)return;
    sbb_deadline_syscall_trace.context_meta=meta;sbb_deadline_syscall_trace.vm_pc=pc;
    sbb_deadline_syscall_trace.flags=flags;
}
#endif
