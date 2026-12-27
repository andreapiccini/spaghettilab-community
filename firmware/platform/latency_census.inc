/* Diagnostic only: Runtime-owned aggregates; two DRAM atomic latches in ISR. */
#if defined(SBB_DIAG_R2_LATENCY_CENSUS) && SBB_DIAG_R2_LATENCY_CENSUS
typedef struct
{
    uint32_t meta;
    uint32_t pc;
    uint32_t phaseFlags;
    uint32_t count;
    uint32_t sumExtra;
    uint32_t maxExtra;
    uint32_t sumIrqReady;
    uint32_t sumReadyResume;
    uint32_t sumNotifyUs;
    uint32_t maxNotifyUs;
} CensusRow;

typedef struct
{
    uint32_t version;
    uint32_t seen;
    uint32_t late;
    uint32_t unmatched;
    uint32_t saturated;
    uint32_t rows;
    uint32_t overflow;
    uint32_t reserved;
    CensusRow row[16];
} LatencyCensus;

volatile LatencyCensus sbb_latency_census;
static atomic_uint censusAlarmDeadline;
static atomic_uint censusIrqDeadline;
static atomic_uint censusNotifyUs;
_Static_assert(sizeof(LatencyCensus) + sizeof(censusAlarmDeadline) + sizeof(censusIrqDeadline) +
                       sizeof(censusNotifyUs) <=
                   768,
               "bounded census");

static void censusReset(void)
{
    volatile unsigned char *p = (volatile unsigned char *)&sbb_latency_census;

    for (unsigned i = 0; i < sizeof sbb_latency_census; i++)
    {
        p[i] = 0;
    }
    sbb_latency_census.version = 2;
}

static void censusAdd(volatile uint32_t *v, uint32_t n)
{
    if (n > UINT32_MAX - *v)
    {
        *v = UINT32_MAX;
        sbb_latency_census.saturated = 1;
    }
    else
    {
        *v += n;
    }
}

static void censusRecord(const HalDeadlineWaitSample *c, uint32_t now, uint32_t irq, uint32_t phase)
{
    censusAdd(&sbb_latency_census.seen, 1);
    uint32_t extra = now - c->deadline_us;
    if (extra <= 100)
    {
        return;
    }
    censusAdd(&sbb_latency_census.late, 1);
    uint32_t seq = atomic_load(&syscallIrqSeq);
    uint32_t meta = atomic_load(&syscallIrqMeta);
    uint32_t pc = atomic_load(&syscallIrqPc);
    uint32_t when = atomic_load(&syscallIrqTime);
    uint32_t flags = atomic_load(&syscallIrqFlags);
    if (!(c->flags & 8u) || (seq & 1u) || !(flags & 1u) || seq != atomic_load(&syscallIrqSeq) ||
        when != irq ||
        atomic_load_explicit(&censusIrqDeadline, memory_order_acquire) != c->deadline_us ||
        irq != atomic_load_explicit(&traceIrq, memory_order_acquire) ||
        (int32_t)(c->ready_us - irq) < 0)
    {
        censusAdd(&sbb_latency_census.unmatched, 1);
        return;
    }
    uint32_t key = (phase << 8) | (c->flags & 24u);
    unsigned slot;

    for (slot = 0; slot < sbb_latency_census.rows; slot++)
    {
        if (sbb_latency_census.row[slot].meta == meta && sbb_latency_census.row[slot].pc == pc &&
            sbb_latency_census.row[slot].phaseFlags == key)
        {
            break;
        }
    }
    if (slot == 16)
    {
        censusAdd(&sbb_latency_census.overflow, 1);
        return;
    }
    uint32_t notify = atomic_load_explicit(&censusNotifyUs, memory_order_acquire);
    volatile CensusRow *r = &sbb_latency_census.row[slot];
    if (slot == sbb_latency_census.rows)
    {
        r->meta = meta;
        r->pc = pc;
        r->phaseFlags = key;
        sbb_latency_census.rows++;
    }
    censusAdd(&r->count, 1);
    censusAdd(&r->sumExtra, extra);
    censusAdd(&r->sumIrqReady, c->ready_us - irq);
    censusAdd(&r->sumReadyResume, now - c->ready_us);
    if (extra > r->maxExtra)
    {
        r->maxExtra = extra;
    }
    censusAdd(&r->sumNotifyUs, notify);
    if (notify > r->maxNotifyUs)
    {
        r->maxNotifyUs = notify;
    }
}
#endif
