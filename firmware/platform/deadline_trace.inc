/* Shared bounded observer implementation, included once by each backend.
 * Runtime owns all non-atomic state. No locks, allocation or logging here. */
#if defined(SBB_DIAG_DEADLINE_TRACE) && SBB_DIAG_DEADLINE_TRACE
#include <stdatomic.h>
#include <limits.h>
#ifndef SBB_LIGHT_TRACE_ATTR
#define SBB_LIGHT_TRACE_ATTR
#endif
static atomic_uint trace_request,trace_irq,trace_phase,trace_irq_phase,trace_irq_task;
#include "critical_window_trace.inc"
#include "syscall_trace.inc"
#include "latency_census.inc"
volatile HalDeadlineResumeTrace sbb_deadline_resume_trace;
#include "latency_light.inc"
static uint32_t trace_short_target;
static uint8_t trace_short;
volatile HalDeadlineLockTrace sbb_deadline_lock_trace;
_Static_assert(sizeof(HalDeadlineLockTrace)+sizeof(trace_request)+sizeof(trace_irq)+
    sizeof(trace_short_target)+sizeof(trace_short)+sizeof(sbb_deadline_resume_trace)+sizeof(trace_phase)+sizeof(trace_irq_phase)+sizeof(trace_irq_task)<=160,"phase2 total static budget");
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
    if(request&1u){
#if defined(SBB_DIAG_R2_LATENCY_LIGHT) && SBB_DIAG_R2_LATENCY_LIGHT
        light_reset();
#endif
#if defined(SBB_DIAG_R2_SYSCALL_CONTEXT_TRACE) && SBB_DIAG_R2_SYSCALL_CONTEXT_TRACE
        syscall_trace_reset();
#if defined(SBB_DIAG_R2_LATENCY_CENSUS) && SBB_DIAG_R2_LATENCY_CENSUS
        census_reset();
#endif
#if defined(SBB_DIAG_R2_CRITICAL_WINDOW_TRACE) && SBB_DIAG_R2_CRITICAL_WINDOW_TRACE
        critical_reset();
#endif
#endif
        sbb_deadline_lock_trace=(HalDeadlineLockTrace){.applied_request=request,.enabled=1};sbb_deadline_resume_trace=(HalDeadlineResumeTrace){0};}
    else if(sbb_deadline_lock_trace.enabled)hal_deadline_trace_cancel();
    if(!(request&1u)){sbb_deadline_lock_trace.applied_request=request;sbb_deadline_lock_trace.enabled=0;}
}
static void deadline_trace_arm(uint64_t at,uint64_t now)
{
    int64_t delta=(int64_t)(at-now);
    trace_short=delta>0&&delta<=2000;trace_short_target=(uint32_t)at;
#if defined(SBB_DIAG_R2_LATENCY_LIGHT) && SBB_DIAG_R2_LATENCY_LIGHT
    atomic_store_explicit(&light_alarm_due,(uint32_t)at,memory_order_release);
#endif
#if defined(SBB_DIAG_R2_LATENCY_CENSUS) && SBB_DIAG_R2_LATENCY_CENSUS
    atomic_store_explicit(&census_alarm_deadline,(uint32_t)at,memory_order_release);
#endif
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

static void trace_increment(volatile uint32_t *value)
{
    if(*value!=UINT32_MAX)++*value;else sbb_deadline_resume_trace.invalid=UINT32_MAX;
}
void SBB_LIGHT_TRACE_ATTR hal_deadline_trace_phase(uint32_t phase)
{
    if(sbb_deadline_lock_trace.enabled){
#if defined(SBB_DIAG_R2_CRITICAL_WINDOW_TRACE) && SBB_DIAG_R2_CRITICAL_WINDOW_TRACE
        critical_phase(phase);
#endif
#if defined(SBB_DIAG_R2_LATENCY_LIGHT) && SBB_DIAG_R2_LATENCY_LIGHT
        atomic_store_explicit(&light_span,0,memory_order_release);
#endif
        atomic_store_explicit(&trace_phase,phase,memory_order_release);
    }
}
void hal_deadline_trace_cancel(void)
{
#if defined(SBB_DIAG_R2_LATENCY_LIGHT) && SBB_DIAG_R2_LATENCY_LIGHT
    if(light_pending.valid)light_add(&sbb_light_latency.canceled,1);
    light_pending.valid=0;
#endif
    if(sbb_deadline_resume_trace.current.flags&1u)trace_increment(&sbb_deadline_resume_trace.canceled);
    sbb_deadline_resume_trace.current.flags=0;
#if defined(SBB_DIAG_R2_CRITICAL_WINDOW_TRACE) && SBB_DIAG_R2_CRITICAL_WINDOW_TRACE
    critical_cancel();
#endif
}
void hal_deadline_trace_wait(uint64_t at)
{
    if(!sbb_deadline_lock_trace.enabled)return;
    if(sbb_deadline_resume_trace.current.flags&1u){trace_increment(&sbb_deadline_resume_trace.invalid);hal_deadline_trace_cancel();}
    uint64_t now=hal_time_us();int64_t delta=(int64_t)(at-now);
    if(delta>2000||delta< -2000)return; /* Exclude startup/lifecycle long waits. */
    sbb_deadline_resume_trace.current=(HalDeadlineWaitSample){.deadline_us=(uint32_t)at,.entered_us=(uint32_t)now,
        .irq_entry=atomic_load_explicit(&trace_irq,memory_order_acquire),.flags=1};
#if defined(SBB_DIAG_R2_CRITICAL_WINDOW_TRACE) && SBB_DIAG_R2_CRITICAL_WINDOW_TRACE
    critical_wait((uint32_t)at,(uint32_t)now);
#endif
}
static void deadline_trace_armed(uint64_t at)
{
    if((sbb_deadline_resume_trace.current.flags&1u)&&sbb_deadline_resume_trace.current.deadline_us==(uint32_t)at&&
       !(sbb_deadline_resume_trace.current.flags&2u)){
        sbb_deadline_resume_trace.current.armed_us=(uint32_t)hal_time_us();sbb_deadline_resume_trace.current.flags|=2u;
#if defined(SBB_DIAG_R2_CRITICAL_WINDOW_TRACE) && SBB_DIAG_R2_CRITICAL_WINDOW_TRACE
        critical_armed(sbb_deadline_resume_trace.current.armed_us);
#endif
    }
}
void SBB_LIGHT_TRACE_ATTR hal_deadline_trace_ready(void)
{
    if(!(sbb_deadline_resume_trace.current.flags&1u))return;
    if(sbb_deadline_resume_trace.current.flags&4u){trace_increment(&sbb_deadline_resume_trace.invalid);return;}
    sbb_deadline_resume_trace.current.ready_us=(uint32_t)hal_time_us();sbb_deadline_resume_trace.current.flags|=4u;
#if defined(SBB_DIAG_R2_CRITICAL_WINDOW_TRACE) && SBB_DIAG_R2_CRITICAL_WINDOW_TRACE
    critical_ready(sbb_deadline_resume_trace.current.ready_us);
#endif
}
void SBB_LIGHT_TRACE_ATTR hal_deadline_trace_resume(void)
{
#if defined(SBB_DIAG_R2_LATENCY_LIGHT) && SBB_DIAG_R2_LATENCY_LIGHT
    light_resume();
#else
    HalDeadlineWaitSample c=sbb_deadline_resume_trace.current;
    if(!(c.flags&1u))return;
    uint32_t now=(uint32_t)hal_time_us(),elapsed=now-c.deadline_us;
    sbb_deadline_resume_trace.current.flags=0;
    if(!(c.flags&4u)||elapsed>=0x80000000u||now-c.entered_us>=0x80000000u||c.ready_us-c.entered_us>=0x80000000u||c.ready_us-c.deadline_us>=0x80000000u){
#if defined(SBB_DIAG_R2_CRITICAL_WINDOW_TRACE) && SBB_DIAG_R2_CRITICAL_WINDOW_TRACE
        critical_invalid();critical_cancel();
#endif
        trace_increment(&sbb_deadline_resume_trace.invalid);return;
    }
#if defined(SBB_DIAG_R2_CRITICAL_WINDOW_TRACE) && SBB_DIAG_R2_CRITICAL_WINDOW_TRACE
    critical_finish(now);
#endif
    uint32_t irq=atomic_load_explicit(&trace_irq,memory_order_acquire);
    uint32_t irq_phase=atomic_load_explicit(&trace_irq_phase,memory_order_acquire);
    uint32_t irq_task=atomic_load_explicit(&trace_irq_task,memory_order_acquire);
    uint32_t irq_check=atomic_load_explicit(&trace_irq,memory_order_acquire);
    if(irq==irq_check&&irq!=c.irq_entry&&irq-c.entered_us<0x80000000u&&now-irq<0x80000000u)c.flags|=8u;
#ifdef SBB_DEADLINE_TRACE_TASK
    if((c.flags&8u)&&irq_task&&irq_task==SBB_DEADLINE_TRACE_TASK())c.flags|=16u;
#else
    (void)irq_task;
#endif
#if defined(SBB_DIAG_R2_LATENCY_CENSUS) && SBB_DIAG_R2_LATENCY_CENSUS
    census_record(&c,now,irq,irq_phase);
#endif
    trace_increment(&sbb_deadline_resume_trace.count);
    if(sbb_deadline_resume_trace.count==1||elapsed>sbb_deadline_resume_trace.worst.resume_us-sbb_deadline_resume_trace.worst.deadline_us){
        sbb_deadline_resume_trace.worst=(HalDeadlineResumeRecord){.deadline_us=c.deadline_us,.entered_us=c.entered_us,.armed_us=c.armed_us,
            .irq_us=irq,.ready_us=c.ready_us,.resume_us=now,.phase=atomic_load_explicit(&trace_phase,memory_order_acquire),.irq_phase=irq_phase,.flags=c.flags};
#if defined(SBB_DIAG_R2_SYSCALL_CONTEXT_TRACE) && SBB_DIAG_R2_SYSCALL_CONTEXT_TRACE
        syscall_trace_record(irq,c.deadline_us,(c.flags&8u)!=0);
#endif
    }
#endif
}
#endif
