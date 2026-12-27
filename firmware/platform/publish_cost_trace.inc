/* Runtime-owned supplement to critical_window_trace.inc. No ISR hooks. */
#if defined(SBB_DIAG_R2_PUBLISH_COST_TRACE) && SBB_DIAG_R2_PUBLISH_COST_TRACE
static HalPublishCostSample publishCurrent;
static HalPublishCostSample publishMax;

static struct
{
    uint32_t at;
    uint32_t phase;
    uint32_t depth;
    uint32_t active;
} publishLive;

volatile HalPublishCostTrace sbb_publish_cost_trace;
_Static_assert(sizeof(HalPublishCostSample) == 44, "publish sample layout");
_Static_assert(sizeof(publishCurrent) + sizeof(publishMax) + sizeof(publishLive) +
                       sizeof(sbb_publish_cost_trace) <=
                   192,
               "publish192B budget");

static void publishBad(void)
{
    publishCurrent.flags |= 8u;
    criticalIncrement(&sbb_publish_cost_trace.invalid);
}

static uint32_t publishClip(uint32_t begin, uint32_t end, uint32_t *clipped)
{
    if (end - begin >= UINT32_C(0x80000000))
    {
        publishBad();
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

static void publishFlush(uint32_t now)
{
    uint32_t begin = 0;
    uint32_t span = publishClip(publishLive.at, now, &begin);
    if (span)
    {
        if (publishLive.phase >= 7)
        {
            publishBad();
        }
        else
        {
            uint32_t total = (uint32_t)publishCurrent.phase_us[publishLive.phase] + span;
            if (total > 65535u)
            {
                total = 65535u;
                publishCurrent.flags |= 4u;
            }
            publishCurrent.phase_us[publishLive.phase] = (uint16_t)total;
        }
    }
    publishLive.at = now;
}

void hal_publish_trace_phase(uint8_t phase)
{
    /* Task identity is tested BEFORE accessing Runtime-owned state. A worker
     * may publish concurrently even while this VM syscall is being observed. */
    if (!hal_runtime_trace_owner())
    {
        return;
    }
    if (!publishLive.active || publishLive.depth != 1)
    {
        return;
    }
    publishFlush((uint32_t)hal_time_us());
    publishLive.phase = phase;
}

void hal_publish_trace_bus_begin(void)
{
    if (!hal_runtime_trace_owner())
    {
        return;
    }
    if (!publishLive.active)
    {
        return;
    }
    if (publishLive.depth == UINT32_MAX)
    {
        publishBad();
        return;
    }
    if (++publishLive.depth == 1)
    {
        hal_publish_trace_phase(1);
    }
    else
    {
        publishCurrent.flags |= 2u; /* Included in the outer callback, not restarted. */
    }
}

void hal_publish_trace_bus_end(void)
{
    if (!hal_runtime_trace_owner())
    {
        return;
    }
    if (!publishLive.active)
    {
        return;
    }
    if (!publishLive.depth)
    {
        publishBad();
        return;
    }
    if (publishLive.depth == 1)
    {
        hal_publish_trace_phase(6);
    }
    --publishLive.depth;
}

static void publishCostCancel(void)
{
    if (publishLive.active || publishMax.wait_id)
    {
        criticalIncrement(&sbb_publish_cost_trace.canceled);
    }
    memset(&publishCurrent, 0, sizeof publishCurrent);
    memset(&publishMax, 0, sizeof publishMax);
    memset(&publishLive, 0, sizeof publishLive);
}

static void publishCostReset(uint32_t epoch)
{
    memset(&publishCurrent, 0, sizeof publishCurrent);
    memset(&publishMax, 0, sizeof publishMax);
    memset(&publishLive, 0, sizeof publishLive);
    volatile unsigned char *p = (volatile unsigned char *)&sbb_publish_cost_trace;

    for (unsigned i = 0; i < sizeof sbb_publish_cost_trace; ++i)
    {
        p[i] = 0;
    }
    sbb_publish_cost_trace.version = 1;
    sbb_publish_cost_trace.current_epoch = epoch;
}

static void publishCostWait(void)
{
    if (publishLive.active)
    {
        publishBad();
        publishCostCancel();
    }
    memset(&publishMax, 0, sizeof publishMax);
}

static void publishCostBegin(uint8_t pt, uint32_t pc, uint16_t service, uint32_t now)
{
    if (!hal_runtime_trace_owner())
    {
        return;
    }
    if (!criticalActive() || service != 0x0400u)
    {
        return;
    }
    if (publishLive.active)
    {
        publishBad();
        publishCostCancel();
        return;
    }
    memset(&publishCurrent, 0, sizeof publishCurrent);
    publishCurrent.wait_id = criticalCurrent.id;
    publishCurrent.program_epoch = criticalCurrent.program_epoch;
    publishCurrent.context_meta = ((uint32_t)pt + 1u) << 16 | service;
    publishCurrent.vm_pc = pc;
    publishCurrent.begin_us = now;
    publishLive.at = now;
    publishLive.phase = publishLive.depth = 0;
    publishLive.active = 1;
}

static void publishCostEnd(uint32_t now)
{
    if (!publishLive.active)
    {
        return;
    }
    publishFlush(now);
    if (publishLive.depth)
    {
        publishBad();
    }
    uint32_t begin = 0;
    uint32_t span = publishClip(publishCurrent.begin_us, now, &begin);
    publishLive.active = 0;
    publishLive.depth = 0;
    if (!span)
    {
        return;
    }
    publishCurrent.begin_us = begin;
    publishCurrent.end_us = now;
    publishCurrent.flags |= 1u;
    if (!publishMax.wait_id || span > publishMax.end_us - publishMax.begin_us)
    {
        publishMax = publishCurrent;
    }
}

static void publishCostRecord(void)
{
    if (publishLive.active)
    {
        publishBad();
        publishLive.active = 0;
    }
    if (!publishMax.wait_id)
    {
        /* An absent publish is still explicitly joined to the selected window. */
        publishMax.wait_id = criticalCurrent.id;
        publishMax.program_epoch = criticalCurrent.program_epoch;
    }
    const unsigned char *a = (const unsigned char *)&publishMax;
    volatile unsigned char *b = (volatile unsigned char *)&sbb_publish_cost_trace.worst;

    for (unsigned i = 0; i < sizeof publishMax; ++i)
    {
        b[i] = a[i];
    }
}
#endif
