/* Shared bounded observer implementation, included once by each backend.
 * Runtime owns all non-atomic state. No locks, allocation or logging here. */
#if defined(SBB_DIAG_DEADLINE_TRACE) && SBB_DIAG_DEADLINE_TRACE
#include <stdatomic.h>
#include <limits.h>
static atomic_uint trace_request,trace_irq;
static uint32_t trace_short_target;
static uint8_t trace_short;
volatile HalDeadlineLockTrace sbb_deadline_lock_trace;
_Static_assert(sizeof(HalDeadlineLockTrace)+sizeof(trace_request)+sizeof(trace_irq)+
    sizeof(trace_short_target)+sizeof(trace_short)<=96,"phase1 static budget");
void hal_deadline_trace_request(uint8_t on)
{
    unsigned old=atomic_load_explicit(&trace_request,memory_order_relaxed),next;
    do {
        /* Zero cannot enable: explicit OFF must precede ON. Each OFF changes
         * generation even if Runtime has not observed the previous request. */
        next=on?(old?old|1u:0u):((old&~1u)+2u);
        if(!on&&!next)next=2u;
    } while(!atomic_compare_exchange_weak_explicit(&trace_request,&old,next,
                memory_order_release,memory_order_relaxed));
}
void hal_deadline_trace_poll(void)
{
    unsigned request=atomic_load_explicit(&trace_request,memory_order_acquire);
    if(request==sbb_deadline_lock_trace.applied_request)return;
    if(request&1u)sbb_deadline_lock_trace=(HalDeadlineLockTrace){.applied_request=request,.enabled=1};
    else {sbb_deadline_lock_trace.applied_request=request;sbb_deadline_lock_trace.enabled=0;}
}
static void deadline_trace_arm(uint64_t at,uint64_t now)
{
    int64_t delta=(int64_t)(at-now);
    trace_short=delta>0&&delta<=2000;trace_short_target=(uint32_t)at;
}
void hal_deadline_trace_lock_begin(HalDeadlineLockSample *sample)
{
    sample->active=sbb_deadline_lock_trace.enabled&&trace_short;
    if(!sample->active)return;
    sample->irq_before=atomic_load_explicit(&trace_irq,memory_order_acquire);
    sample->deadline_us=trace_short_target;sample->begin_us=(uint32_t)hal_time_us();
}
void hal_deadline_trace_lock_end(const HalDeadlineLockSample *sample,uint32_t lock,uint32_t pc)
{
    if(!sample->active)return;
    uint32_t end=(uint32_t)hal_time_us(),elapsed=end-sample->begin_us;
    uint32_t irq=atomic_load_explicit(&trace_irq,memory_order_acquire);
    if(elapsed>=0x80000000u||sbb_deadline_lock_trace.count==UINT32_MAX){sbb_deadline_lock_trace.invalid=1;return;}
    if(!sbb_deadline_lock_trace.count)sbb_deadline_lock_trace.first_us=sample->begin_us;
    ++sbb_deadline_lock_trace.count;sbb_deadline_lock_trace.last_us=end;
    if(sbb_deadline_lock_trace.count==1||elapsed>sbb_deadline_lock_trace.max_us){
        sbb_deadline_lock_trace.max_us=elapsed;sbb_deadline_lock_trace.begin_us=sample->begin_us;
        sbb_deadline_lock_trace.end_us=end;sbb_deadline_lock_trace.lock=lock;sbb_deadline_lock_trace.caller_pc=pc;
        sbb_deadline_lock_trace.irq_before=sample->irq_before;sbb_deadline_lock_trace.irq_after=irq;
        sbb_deadline_lock_trace.deadline_us=sample->deadline_us;
    }
}
#endif
