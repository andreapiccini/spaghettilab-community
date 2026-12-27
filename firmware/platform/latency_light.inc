/* Diagnostics only. The bytecode clock is read BEFORE recording the sample. */
#if defined(SBB_DIAG_R2_LATENCY_LIGHT) && SBB_DIAG_R2_LATENCY_LIGHT
typedef struct
{
    uint32_t count;
    uint32_t total;
    uint32_t max;
    uint32_t irqReady;
    uint32_t readyResume;
    uint32_t resumeValue;
} LightRow;

typedef struct
{
    uint32_t version;
    uint32_t seen;
    uint32_t late;
    uint32_t unmatched;
    uint32_t canceled;
    uint32_t early;
    uint32_t saturated;
    uint32_t reserved;
    LightRow row[28];
} LightCensus;

volatile LightCensus sbb_light_latency;

/* All aggregates are recorded after the original bytecode clock value. */
typedef struct
{
    uint32_t version;
    uint32_t count;
    uint32_t unmatched;
    uint32_t total;
    uint32_t irqReady;
    uint32_t readyResume;
    uint32_t resumeValue;
    int32_t irqLag;
} LightAverage;

volatile LightAverage sbb_light_average;
_Static_assert(sizeof(LightAverage) == 32, "bounded post-clock stage aggregates");

static struct
{
    uint32_t due;
    uint32_t entered;
    uint32_t ready;
    uint32_t resume;
    uint32_t irq;
    uint32_t phase;
    uint32_t flags;
    uint8_t valid;
} lightPending;

static atomic_uint lightAlarmDue;
static atomic_uint lightIrqDue;

typedef struct
{
    uint32_t extra;
    uint32_t due;
    uint32_t irq;
    uint32_t ready;
    uint32_t resume;
    uint32_t value;
    uint32_t phase;
    uint32_t span;
    uint32_t flags;
} LightPeak;

volatile LightPeak sbb_light_peaks[8];

typedef struct
{
    uint32_t span;
    uint32_t at;
} LightMark;

typedef struct
{
    uint32_t irq;
    uint32_t count;
    LightMark item[16];
} LightMarks;

volatile LightMarks sbb_light_peak_marks;
static LightMarks lightLiveMarks;
static atomic_uint lightSpan;
static atomic_uint lightIrqSpan;
static atomic_uint lightMarksActive;

void SBB_LIGHT_TRACE_ATTR hal_latency_light_span(uint32_t span)
{
    if (xPortGetCoreID() != 1)
    {
        return; /* Worker publications never write Runtime-owned markers. */
    }
    atomic_store_explicit(&lightSpan, span, memory_order_release);
    if (!atomic_load_explicit(&lightMarksActive, memory_order_acquire))
    {
        return;
    }
    uint32_t irq = atomic_load_explicit(&traceIrq, memory_order_acquire);
    uint32_t at = (uint32_t)hal_time_us();
    if (irq != atomic_load_explicit(&traceIrq, memory_order_acquire))
    {
        return;
    }
    if (lightLiveMarks.irq != irq)
    {
        lightLiveMarks.irq = irq;
        lightLiveMarks.count = 0;
    }
    if (lightLiveMarks.count < 16)
    {
        lightLiveMarks.item[lightLiveMarks.count++] = (LightMark){span, at};
    }
}

_Static_assert(sizeof(LightCensus) + sizeof lightPending + sizeof(lightAlarmDue) +
                       sizeof(lightIrqDue) <=
                   768,
               "bounded light observer");
#if defined(SBB_DIAG_R2_SWITCH_CENSUS) && SBB_DIAG_R2_SWITCH_CENSUS
/* IRQ writer belongs only to core1. Snapshot is after the sampled clock. */
typedef struct
{
    atomic_uint begin;
    atomic_uint end;
    atomic_uint from;
    atomic_uint to;
} SwitchRecord;

static SwitchRecord lightSwitchLive[32];
static atomic_uint lightSwitchSequence;

typedef struct
{
    uint32_t version;
    uint32_t irq;
    uint32_t value;
    uint32_t owner;
    uint32_t first;
    uint32_t last;
    uint32_t coherent;
    uint32_t count;
    uint32_t row[32][4];
} SwitchPeak;

volatile SwitchPeak sbb_light_switch_peak;
void __real_vTaskSwitchContext(void);

void SBB_LIGHT_TRACE_ATTR __wrap_vTaskSwitchContext(void)
{
    if (xPortGetCoreID() != 1 || !sbb_deadline_lock_trace.enabled)
    {
        __real_vTaskSwitchContext();
        return;
    }
    uint32_t begin = (uint32_t)hal_time_us();
    uint32_t from = (uint32_t)(uintptr_t)xTaskGetCurrentTaskHandle();
    __real_vTaskSwitchContext();
    uint32_t end = (uint32_t)hal_time_us();
    uint32_t to = (uint32_t)(uintptr_t)xTaskGetCurrentTaskHandle();
    unsigned seq = atomic_load_explicit(&lightSwitchSequence, memory_order_relaxed);
    SwitchRecord *r = &lightSwitchLive[seq & 31u];
    atomic_store_explicit(&r->begin, begin, memory_order_relaxed);
    atomic_store_explicit(&r->end, end, memory_order_relaxed);
    atomic_store_explicit(&r->from, from, memory_order_relaxed);
    atomic_store_explicit(&r->to, to, memory_order_relaxed);
    atomic_store_explicit(&lightSwitchSequence, seq + 1u, memory_order_release);
}

static void lightSwitchSnapshot(uint32_t irq, uint32_t value)
{
    unsigned seq = atomic_load_explicit(&lightSwitchSequence, memory_order_acquire);
    unsigned n;
    if (seq < 32)
    {
        n = seq;
    }
    else
    {
        n = 32;
    }
    sbb_light_switch_peak.version = 1;
    sbb_light_switch_peak.irq = irq;
    sbb_light_switch_peak.value = value;
    sbb_light_switch_peak.owner = (uint32_t)(uintptr_t)xTaskGetCurrentTaskHandle();
    sbb_light_switch_peak.first = seq - n;
    sbb_light_switch_peak.last = seq;
    sbb_light_switch_peak.coherent = 0;
    sbb_light_switch_peak.count = n;

    for (unsigned i = 0; i < n; ++i)
    {
        SwitchRecord *r = &lightSwitchLive[(seq - n + i) & 31u];
        sbb_light_switch_peak.row[i][0] = atomic_load_explicit(&r->begin, memory_order_relaxed);
        sbb_light_switch_peak.row[i][1] = atomic_load_explicit(&r->end, memory_order_relaxed);
        sbb_light_switch_peak.row[i][2] = atomic_load_explicit(&r->from, memory_order_relaxed);
        sbb_light_switch_peak.row[i][3] = atomic_load_explicit(&r->to, memory_order_relaxed);
    }
    sbb_light_switch_peak.coherent =
        seq == atomic_load_explicit(&lightSwitchSequence, memory_order_acquire);
}
#endif
static void lightReset(void)
{
    volatile unsigned char *p = (volatile unsigned char *)&sbb_light_latency;

    for (unsigned i = 0; i < sizeof sbb_light_latency; i++)
    {
        p[i] = 0;
    }
    lightPending.valid = 0;
    sbb_light_latency.version = 3;
    p = (volatile unsigned char *)&sbb_light_average;

    for (unsigned i = 0; i < sizeof sbb_light_average; i++)
    {
        p[i] = 0;
    }
    sbb_light_average.version = 1;
    p = (volatile unsigned char *)sbb_light_peaks;

    for (unsigned i = 0; i < sizeof sbb_light_peaks; i++)
    {
        p[i] = 0;
    }
    sbb_light_peak_marks = (LightMarks){0};
    lightLiveMarks = (LightMarks){0};
    atomic_store(&lightMarksActive, 0);
#if defined(SBB_DIAG_R2_SWITCH_CENSUS) && SBB_DIAG_R2_SWITCH_CENSUS
    atomic_store(&lightSwitchSequence, 0);
    p = (volatile unsigned char *)&sbb_light_switch_peak;

    for (unsigned i = 0; i < sizeof sbb_light_switch_peak; i++)
    {
        p[i] = 0;
    }
#endif
    atomic_store(&lightSpan, 0);
    atomic_store(&lightIrqSpan, 0);
}

static void lightAdd(volatile uint32_t *p, uint32_t n)
{
    if (n > UINT32_MAX - *p)
    {
        *p = UINT32_MAX;
        sbb_light_latency.saturated = 1;
    }
    else
    {
        *p += n;
    }
}

static inline __attribute__((always_inline)) void lightResume(void)
{
    HalDeadlineWaitSample c = sbb_deadline_resume_trace.current;
    if (!(c.flags & 1u))
    {
        return;
    }
    uint32_t at = (uint32_t)hal_time_us();
    sbb_deadline_resume_trace.current.flags = 0;
    if (lightPending.valid)
    {
        lightAdd(&sbb_light_latency.canceled, 1);
    }
    lightPending.due = c.deadline_us;
    lightPending.entered = c.entered_us;
    lightPending.ready = c.ready_us;
    lightPending.resume = at;
    lightPending.flags = c.flags;
    lightPending.valid = 1;
}

void hal_latency_light_value(uint32_t value)
{
    if (!lightPending.valid)
    {
        return;
    }
    atomic_store(&lightMarksActive, 0);
    lightPending.valid = 0;
    lightAdd(&sbb_light_latency.seen, 1);
    uint32_t extra = value - lightPending.due;
    if (extra >= 0x80000000u)
    {
        lightAdd(&sbb_light_latency.early, 1);
        return;
    }
    uint8_t late = extra > 100;
    if (late)
    {
        lightAdd(&sbb_light_latency.late, 1);
    }
    uint32_t irq = atomic_load_explicit(&traceIrq, memory_order_acquire);
    lightPending.phase = atomic_load_explicit(&traceIrqPhase, memory_order_acquire);
    uint32_t task = atomic_load_explicit(&traceIrqTask, memory_order_acquire);
    uint32_t due = atomic_load_explicit(&lightIrqDue, memory_order_acquire);
    uint32_t flags = 0;
    uint32_t span = atomic_load_explicit(&lightIrqSpan, memory_order_acquire);
    if ((lightPending.flags & 4u) && irq - lightPending.entered < 0x80000000u &&
        lightPending.resume - irq < 0x80000000u && due == lightPending.due &&
        irq == atomic_load_explicit(&traceIrq, memory_order_acquire))
    {
        flags |= 8u;
    }
#ifdef SBB_DEADLINE_TRACE_TASK
    if ((flags & 8u) && task && task == SBB_DEADLINE_TRACE_TASK())
    {
        flags |= 16u;
    }
#else
    (void)task;
#endif
    lightPending.irq = irq;
    lightPending.flags = flags;
    if (!(lightPending.flags & 8u) || lightPending.phase >= 14 ||
        lightPending.ready - lightPending.irq >= 0x80000000u ||
        lightPending.resume - lightPending.ready >= 0x80000000u ||
        value - lightPending.resume >= 0x80000000u)
    {
        if (late)
        {
            lightAdd(&sbb_light_latency.unmatched, 1);
        }
        lightAdd(&sbb_light_average.unmatched, 1);
        return;
    }
    lightAdd(&sbb_light_average.count, 1);
    lightAdd(&sbb_light_average.total, extra);
    lightAdd(&sbb_light_average.irqReady, lightPending.ready - lightPending.irq);
    lightAdd(&sbb_light_average.readyResume, lightPending.resume - lightPending.ready);
    lightAdd(&sbb_light_average.resumeValue, value - lightPending.resume);
    int64_t lag = (int64_t)sbb_light_average.irqLag + (int32_t)(irq - lightPending.due);
    if (lag < INT32_MIN || lag > INT32_MAX)
    {
        sbb_light_latency.saturated = 1;
    }
    else
    {
        sbb_light_average.irqLag = (int32_t)lag;
    }
    if (!late)
    {
        return;
    }
    unsigned slot = 2u * lightPending.phase + ((unsigned int)((lightPending.flags & 16u) == 0));
    volatile LightRow *r = &sbb_light_latency.row[slot];
    lightAdd(&r->count, 1);
    lightAdd(&r->total, extra);
    if (extra > r->max)
    {
        r->max = extra;
    }
    lightAdd(&r->irqReady, lightPending.ready - lightPending.irq);
    lightAdd(&r->readyResume, lightPending.resume - lightPending.ready);
    lightAdd(&r->resumeValue, value - lightPending.resume);
    if (extra > sbb_light_peaks[0].extra && lightLiveMarks.irq == irq)
    {
        sbb_light_peak_marks = lightLiveMarks;
    }
#if defined(SBB_DIAG_R2_SWITCH_CENSUS) && SBB_DIAG_R2_SWITCH_CENSUS
    if (extra > sbb_light_peaks[0].extra)
    {
        lightSwitchSnapshot(irq, value);
    }
#endif
    LightPeak peak = {extra,
                      lightPending.due,
                      irq,
                      lightPending.ready,
                      lightPending.resume,
                      value,
                      lightPending.phase,
                      span,
                      flags};

    for (unsigned i = 0; i < 8; i++)
    {
        if (extra > sbb_light_peaks[i].extra)
        {
            for (unsigned j = 7; j > i; j--)
            {
                sbb_light_peaks[j] = sbb_light_peaks[j - 1];
            }
            sbb_light_peaks[i] = peak;
            break;
        }
    }
}
#endif
