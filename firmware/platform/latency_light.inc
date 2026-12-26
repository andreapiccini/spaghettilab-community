/* Diagnostics only. The bytecode clock is read BEFORE recording the sample. */
#if defined(SBB_DIAG_R2_LATENCY_LIGHT) && SBB_DIAG_R2_LATENCY_LIGHT
typedef struct {uint32_t count,total,max,irq_ready,ready_resume,resume_value;} LightRow;
typedef struct {uint32_t version,seen,late,unmatched,canceled,early,saturated,reserved;LightRow row[28];} LightCensus;
volatile LightCensus sbb_light_latency;
static struct {uint32_t due,entered,ready,resume,irq,phase,flags;uint8_t valid;} light_pending;
static atomic_uint light_alarm_due,light_irq_due;
_Static_assert(sizeof(LightCensus)+sizeof light_pending+sizeof(light_alarm_due)+sizeof(light_irq_due)<=768,"bounded light observer");
static void light_reset(void)
{
    volatile unsigned char *p=(volatile unsigned char *)&sbb_light_latency;
    for(unsigned i=0;i<sizeof sbb_light_latency;i++)p[i]=0;
    light_pending.valid=0;sbb_light_latency.version=2;
}
static void light_add(volatile uint32_t *p,uint32_t n)
{if(n>UINT32_MAX-*p){*p=UINT32_MAX;sbb_light_latency.saturated=1;}else *p+=n;}
static inline __attribute__((always_inline)) void light_resume(void)
{
    HalDeadlineWaitSample c=sbb_deadline_resume_trace.current;
    if(!(c.flags&1u))return;
    uint32_t at=(uint32_t)hal_time_us();sbb_deadline_resume_trace.current.flags=0;
    if(light_pending.valid)light_add(&sbb_light_latency.canceled,1);
    light_pending.due=c.deadline_us;light_pending.entered=c.entered_us;
    light_pending.ready=c.ready_us;light_pending.resume=at;light_pending.flags=c.flags;light_pending.valid=1;
}
void hal_latency_light_value(uint32_t value)
{
    if(!light_pending.valid)return;
    light_pending.valid=0;light_add(&sbb_light_latency.seen,1);
    uint32_t extra=value-light_pending.due;
    if(extra>=0x80000000u){light_add(&sbb_light_latency.early,1);return;}
    if(extra<=100)return;
    light_add(&sbb_light_latency.late,1);
    uint32_t irq=atomic_load_explicit(&trace_irq,memory_order_acquire);
    light_pending.phase=atomic_load_explicit(&trace_irq_phase,memory_order_acquire);
    uint32_t task=atomic_load_explicit(&trace_irq_task,memory_order_acquire);
    uint32_t due=atomic_load_explicit(&light_irq_due,memory_order_acquire),flags=0;
    if((light_pending.flags&4u)&&irq-light_pending.entered<0x80000000u&&light_pending.resume-irq<0x80000000u&&
       due==light_pending.due&&irq==atomic_load_explicit(&trace_irq,memory_order_acquire))flags|=8u;
#ifdef SBB_DEADLINE_TRACE_TASK
    if((flags&8u)&&task&&task==SBB_DEADLINE_TRACE_TASK())flags|=16u;
#else
    (void)task;
#endif
    light_pending.irq=irq;light_pending.flags=flags;
    if(!(light_pending.flags&8u)||light_pending.phase>=14||
       light_pending.ready-light_pending.irq>=0x80000000u||
       light_pending.resume-light_pending.ready>=0x80000000u||value-light_pending.resume>=0x80000000u){
        light_add(&sbb_light_latency.unmatched,1);return;
    }
    unsigned slot=2u*light_pending.phase+((light_pending.flags&16u)?0u:1u);
    volatile LightRow *r=&sbb_light_latency.row[slot];light_add(&r->count,1);light_add(&r->total,extra);
    if(extra>r->max)r->max=extra;
    light_add(&r->irq_ready,light_pending.ready-light_pending.irq);
    light_add(&r->ready_resume,light_pending.resume-light_pending.ready);
    light_add(&r->resume_value,value-light_pending.resume);
}
#endif
