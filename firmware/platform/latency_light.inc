/* Diagnostics only. The bytecode clock is read BEFORE recording the sample. */
#if defined(SBB_DIAG_R2_LATENCY_LIGHT) && SBB_DIAG_R2_LATENCY_LIGHT
typedef struct {uint32_t count,total,max,irq_ready,ready_resume,resume_value;} LightRow;
typedef struct {uint32_t version,seen,late,unmatched,canceled,early,saturated,reserved;LightRow row[28];} LightCensus;
volatile LightCensus sbb_light_latency;
/* All aggregates are recorded after the original bytecode clock value. */
typedef struct {uint32_t version,count,unmatched,total,irq_ready,ready_resume,resume_value;int32_t irq_lag;} LightAverage;
volatile LightAverage sbb_light_average;
_Static_assert(sizeof(LightAverage)==32,"bounded post-clock stage aggregates");
static struct {uint32_t due,entered,ready,resume,irq,phase,flags;uint8_t valid;} light_pending;
static atomic_uint light_alarm_due,light_irq_due;
typedef struct {uint32_t extra,due,irq,ready,resume,value,phase,span,flags;} LightPeak;
volatile LightPeak sbb_light_peaks[8];
typedef struct {uint32_t span,at;} LightMark;
typedef struct {uint32_t irq,count;LightMark item[16];} LightMarks;
volatile LightMarks sbb_light_peak_marks;
static LightMarks light_live_marks;
static atomic_uint light_span,light_irq_span,light_marks_active;
void SBB_LIGHT_TRACE_ATTR hal_latency_light_span(uint32_t span)
{
    if(xPortGetCoreID()!=1)return; /* Worker publications never write Runtime-owned markers. */
    atomic_store_explicit(&light_span,span,memory_order_release);
    if(!atomic_load_explicit(&light_marks_active,memory_order_acquire))return;
    uint32_t irq=atomic_load_explicit(&trace_irq,memory_order_acquire),at=(uint32_t)hal_time_us();
    if(irq!=atomic_load_explicit(&trace_irq,memory_order_acquire))return;
    if(light_live_marks.irq!=irq){light_live_marks.irq=irq;light_live_marks.count=0;}
    if(light_live_marks.count<16)light_live_marks.item[light_live_marks.count++]=(LightMark){span,at};
}
_Static_assert(sizeof(LightCensus)+sizeof light_pending+sizeof(light_alarm_due)+sizeof(light_irq_due)<=768,"bounded light observer");
#if defined(SBB_DIAG_R2_SWITCH_CENSUS) && SBB_DIAG_R2_SWITCH_CENSUS
/* IRQ writer belongs only to core1. Snapshot is after the sampled clock. */
typedef struct {atomic_uint begin,end,from,to;} SwitchRecord;
static SwitchRecord light_switch_live[32];static atomic_uint light_switch_sequence;
typedef struct {uint32_t version,irq,value,owner,first,last,coherent,count;uint32_t row[32][4];} SwitchPeak;
volatile SwitchPeak sbb_light_switch_peak;
void __real_vTaskSwitchContext(void);
void SBB_LIGHT_TRACE_ATTR __wrap_vTaskSwitchContext(void)
{
    if(xPortGetCoreID()!=1||!sbb_deadline_lock_trace.enabled){__real_vTaskSwitchContext();return;}
    uint32_t begin=(uint32_t)hal_time_us(),from=(uint32_t)(uintptr_t)xTaskGetCurrentTaskHandle();
    __real_vTaskSwitchContext();
    uint32_t end=(uint32_t)hal_time_us(),to=(uint32_t)(uintptr_t)xTaskGetCurrentTaskHandle();
    unsigned seq=atomic_load_explicit(&light_switch_sequence,memory_order_relaxed);
    SwitchRecord *r=&light_switch_live[seq&31u];
    atomic_store_explicit(&r->begin,begin,memory_order_relaxed);atomic_store_explicit(&r->end,end,memory_order_relaxed);
    atomic_store_explicit(&r->from,from,memory_order_relaxed);atomic_store_explicit(&r->to,to,memory_order_relaxed);
    atomic_store_explicit(&light_switch_sequence,seq+1u,memory_order_release);
}
static void light_switch_snapshot(uint32_t irq,uint32_t value)
{
    unsigned seq=atomic_load_explicit(&light_switch_sequence,memory_order_acquire),n=seq<32?seq:32;
    sbb_light_switch_peak.version=1;sbb_light_switch_peak.irq=irq;sbb_light_switch_peak.value=value;
    sbb_light_switch_peak.owner=(uint32_t)(uintptr_t)xTaskGetCurrentTaskHandle();
    sbb_light_switch_peak.first=seq-n;sbb_light_switch_peak.last=seq;sbb_light_switch_peak.coherent=0;sbb_light_switch_peak.count=n;
    for(unsigned i=0;i<n;++i){SwitchRecord *r=&light_switch_live[(seq-n+i)&31u];
        sbb_light_switch_peak.row[i][0]=atomic_load_explicit(&r->begin,memory_order_relaxed);
        sbb_light_switch_peak.row[i][1]=atomic_load_explicit(&r->end,memory_order_relaxed);
        sbb_light_switch_peak.row[i][2]=atomic_load_explicit(&r->from,memory_order_relaxed);
        sbb_light_switch_peak.row[i][3]=atomic_load_explicit(&r->to,memory_order_relaxed);
    }
    sbb_light_switch_peak.coherent=seq==atomic_load_explicit(&light_switch_sequence,memory_order_acquire);
}
#endif
static void light_reset(void)
{
    volatile unsigned char *p=(volatile unsigned char *)&sbb_light_latency;
    for(unsigned i=0;i<sizeof sbb_light_latency;i++)p[i]=0;
    light_pending.valid=0;sbb_light_latency.version=3;
    p=(volatile unsigned char *)&sbb_light_average;
    for(unsigned i=0;i<sizeof sbb_light_average;i++)p[i]=0;
    sbb_light_average.version=1;
    p=(volatile unsigned char *)sbb_light_peaks;
    for(unsigned i=0;i<sizeof sbb_light_peaks;i++)p[i]=0;
    sbb_light_peak_marks=(LightMarks){0};light_live_marks=(LightMarks){0};atomic_store(&light_marks_active,0);
#if defined(SBB_DIAG_R2_SWITCH_CENSUS) && SBB_DIAG_R2_SWITCH_CENSUS
    atomic_store(&light_switch_sequence,0);p=(volatile unsigned char *)&sbb_light_switch_peak;
    for(unsigned i=0;i<sizeof sbb_light_switch_peak;i++)p[i]=0;
#endif
    atomic_store(&light_span,0);atomic_store(&light_irq_span,0);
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
    atomic_store(&light_marks_active,0);
    light_pending.valid=0;light_add(&sbb_light_latency.seen,1);
    uint32_t extra=value-light_pending.due;
    if(extra>=0x80000000u){light_add(&sbb_light_latency.early,1);return;}
    uint8_t late=extra>100;
    if(late)light_add(&sbb_light_latency.late,1);
    uint32_t irq=atomic_load_explicit(&trace_irq,memory_order_acquire);
    light_pending.phase=atomic_load_explicit(&trace_irq_phase,memory_order_acquire);
    uint32_t task=atomic_load_explicit(&trace_irq_task,memory_order_acquire);
    uint32_t due=atomic_load_explicit(&light_irq_due,memory_order_acquire),flags=0;
    uint32_t span=atomic_load_explicit(&light_irq_span,memory_order_acquire);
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
        if(late)light_add(&sbb_light_latency.unmatched,1);
        light_add(&sbb_light_average.unmatched,1);return;
    }
    light_add(&sbb_light_average.count,1);light_add(&sbb_light_average.total,extra);
    light_add(&sbb_light_average.irq_ready,light_pending.ready-light_pending.irq);
    light_add(&sbb_light_average.ready_resume,light_pending.resume-light_pending.ready);
    light_add(&sbb_light_average.resume_value,value-light_pending.resume);
    int64_t lag=(int64_t)sbb_light_average.irq_lag+(int32_t)(irq-light_pending.due);
    if(lag<INT32_MIN||lag>INT32_MAX)sbb_light_latency.saturated=1;
    else sbb_light_average.irq_lag=(int32_t)lag;
    if(!late)return;
    unsigned slot=2u*light_pending.phase+((light_pending.flags&16u)?0u:1u);
    volatile LightRow *r=&sbb_light_latency.row[slot];light_add(&r->count,1);light_add(&r->total,extra);
    if(extra>r->max)r->max=extra;
    light_add(&r->irq_ready,light_pending.ready-light_pending.irq);
    light_add(&r->ready_resume,light_pending.resume-light_pending.ready);
    light_add(&r->resume_value,value-light_pending.resume);
    if(extra>sbb_light_peaks[0].extra&&light_live_marks.irq==irq)sbb_light_peak_marks=light_live_marks;
#if defined(SBB_DIAG_R2_SWITCH_CENSUS) && SBB_DIAG_R2_SWITCH_CENSUS
    if(extra>sbb_light_peaks[0].extra)light_switch_snapshot(irq,value);
#endif
    LightPeak peak={extra,light_pending.due,irq,light_pending.ready,light_pending.resume,value,light_pending.phase,span,flags};
    for(unsigned i=0;i<8;i++)if(extra>sbb_light_peaks[i].extra){
        for(unsigned j=7;j>i;j--)sbb_light_peaks[j]=sbb_light_peaks[j-1];
        sbb_light_peaks[i]=peak;break;
    }
}
#endif
