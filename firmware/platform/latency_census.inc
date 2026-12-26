/* Diagnostic only: Runtime-owned aggregates; two DRAM atomic latches in ISR. */
#if defined(SBB_DIAG_R2_LATENCY_CENSUS) && SBB_DIAG_R2_LATENCY_CENSUS
typedef struct {
    uint32_t meta,pc,phase_flags,count,sum_extra,max_extra,sum_irq_ready,sum_ready_resume;
    uint32_t sum_notify_us,max_notify_us;
} CensusRow;
typedef struct {uint32_t version,seen,late,unmatched,saturated,rows,overflow,reserved;CensusRow row[16];} LatencyCensus;
volatile LatencyCensus sbb_latency_census;
static atomic_uint census_alarm_deadline,census_irq_deadline,census_notify_us;
_Static_assert(sizeof(LatencyCensus)+sizeof(census_alarm_deadline)+sizeof(census_irq_deadline)+sizeof(census_notify_us)<=768,"bounded census");
static void census_reset(void)
{
    volatile unsigned char *p=(volatile unsigned char *)&sbb_latency_census;
    for(unsigned i=0;i<sizeof sbb_latency_census;i++)p[i]=0;
    sbb_latency_census.version=2;
}
static void census_add(volatile uint32_t *v,uint32_t n)
{
    if(n>UINT32_MAX-*v){*v=UINT32_MAX;sbb_latency_census.saturated=1;}else *v+=n;
}
static void census_record(const HalDeadlineWaitSample *c,uint32_t now,uint32_t irq,uint32_t phase)
{
    census_add(&sbb_latency_census.seen,1);
    uint32_t extra=now-c->deadline_us;if(extra<=100)return;
    census_add(&sbb_latency_census.late,1);
    uint32_t seq=atomic_load(&syscall_irq_seq),meta=atomic_load(&syscall_irq_meta),pc=atomic_load(&syscall_irq_pc);
    uint32_t when=atomic_load(&syscall_irq_time),flags=atomic_load(&syscall_irq_flags);
    if(!(c->flags&8u)||(seq&1u)||!(flags&1u)||seq!=atomic_load(&syscall_irq_seq)||when!=irq||
       atomic_load_explicit(&census_irq_deadline,memory_order_acquire)!=c->deadline_us||
       irq!=atomic_load_explicit(&trace_irq,memory_order_acquire)||
       (int32_t)(c->ready_us-irq)<0){census_add(&sbb_latency_census.unmatched,1);return;}
    uint32_t key=(phase<<8)|(c->flags&24u);unsigned slot;
    for(slot=0;slot<sbb_latency_census.rows;slot++)if(sbb_latency_census.row[slot].meta==meta&&
        sbb_latency_census.row[slot].pc==pc&&sbb_latency_census.row[slot].phase_flags==key)break;
    if(slot==16){census_add(&sbb_latency_census.overflow,1);return;}
    uint32_t notify=atomic_load_explicit(&census_notify_us,memory_order_acquire);
    volatile CensusRow *r=&sbb_latency_census.row[slot];
    if(slot==sbb_latency_census.rows){r->meta=meta;r->pc=pc;r->phase_flags=key;sbb_latency_census.rows++;}
    census_add(&r->count,1);census_add(&r->sum_extra,extra);
    census_add(&r->sum_irq_ready,c->ready_us-irq);census_add(&r->sum_ready_resume,now-c->ready_us);
    if(extra>r->max_extra)r->max_extra=extra;
    census_add(&r->sum_notify_us,notify);if(notify>r->max_notify_us)r->max_notify_us=notify;
}
#endif
