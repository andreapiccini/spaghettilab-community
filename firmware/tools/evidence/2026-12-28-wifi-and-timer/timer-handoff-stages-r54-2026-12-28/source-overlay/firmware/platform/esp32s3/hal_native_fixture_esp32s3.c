/* Temporary post-measurement attribution; original VM clock is unchanged. */
#include "hal_platform_services.h"
#if defined(SBB_DIAG_NATIVE_TIMER_PHASE) && SBB_DIAG_NATIVE_TIMER_PHASE
#include <limits.h>
#include <string.h>

typedef struct
{
    uint32_t extra;
    uint32_t due;
    uint32_t value;
    uint32_t clockBefore;
    uint32_t clockAfter;
    uint32_t clockValue;
    uint32_t peerPc;
    uint32_t flags;
    uint32_t handoffCycles;
    uint32_t ackCycles;
    uint32_t wakeCycles;
    uint32_t handoffSequence;
    uint32_t ackSequence;
    uint32_t wakeSequence;
    uint32_t waitSequence;
    uint32_t phase;
} NativePeak;

typedef struct
{
    uint32_t header[26];
    NativePeak peaks[32];
} NativeReport;

volatile HalNativeTimerState sbb_native_timer_state;
static NativeReport nativeReport;

_Static_assert(sizeof nativeReport == HAL_NATIVE_TIMER_REPORT_WORDS * 4u, "Report layout");
_Static_assert(sizeof nativeReport + sizeof sbb_native_timer_state <= 4096u,
               "Temporary observer budget");

/* Called after the original time_now endpoint, before Runtime can overwrite marks. */
void hal_native_timer_snapshot(void)
{
    sbb_native_timer_state.capturedWaitSequence = sbb_native_timer_state.waitSequence;
    sbb_native_timer_state.capturedPhase = sbb_native_timer_state.currentPhase;

    for (unsigned i = 0; i < 3; i++)
    {
        sbb_native_timer_state.capturedCycles[i] = sbb_native_timer_state.liveCycles[i];
        sbb_native_timer_state.capturedSequence[i] = sbb_native_timer_state.liveSequence[i];
    }
}

void hal_native_timer_reset(void)
{
    sbb_native_timer_state.enabled = 0;
    memset(&nativeReport, 0, sizeof nativeReport);
    memset((void *)&sbb_native_timer_state, 0, sizeof sbb_native_timer_state);
    nativeReport.header[0] = 35;
    sbb_native_timer_state.enabled = 1;
}

void hal_native_timer_stop(void)
{
    sbb_native_timer_state.enabled = 0;
    nativeReport.header[1] = 1;
}

void hal_native_timer_sample(uint32_t counter, uint32_t value, int32_t extra, uint32_t peerPc)
{
    if (!sbb_native_timer_state.enabled || counter == sbb_native_timer_state.lastCounter)
    {
        return;
    }
    NativePeak sample = {0};
    sample.extra = (uint32_t)extra;
    sample.due = value - (uint32_t)extra;
    sample.value = value;
    sample.clockBefore = sbb_native_timer_state.clockBefore;
    sample.clockAfter = sbb_native_timer_state.clockAfter;
    sample.clockValue = sbb_native_timer_state.clockValue;
    sample.peerPc = peerPc;
    sample.handoffCycles = sbb_native_timer_state.capturedCycles[0];
    sample.ackCycles = sbb_native_timer_state.capturedCycles[1];
    sample.wakeCycles = sbb_native_timer_state.capturedCycles[2];
    sample.handoffSequence = sbb_native_timer_state.capturedSequence[0];
    sample.ackSequence = sbb_native_timer_state.capturedSequence[1];
    sample.wakeSequence = sbb_native_timer_state.capturedSequence[2];
    sample.waitSequence = sbb_native_timer_state.capturedWaitSequence;
    sample.phase = sbb_native_timer_state.capturedPhase;
    uint32_t clockSpan = sample.clockAfter - sample.clockBefore;
    if (sample.clockValue != value)
    {
        sample.flags |= 1u;
    }
    else
    {
        nativeReport.header[10]++;
    }
    if (clockSpan > 480u)
    {
        sample.flags |= 2u;
        nativeReport.header[22]++;
    }
    if (clockSpan > nativeReport.header[16])
    {
        nativeReport.header[16] = clockSpan;
    }
    if (counter != nativeReport.header[2] + 1u)
    {
        sample.flags |= 4u;
        nativeReport.header[3]++;
    }
    if (sample.handoffSequence != sample.waitSequence ||
        sample.ackSequence != sample.waitSequence || sample.wakeSequence != sample.waitSequence)
    {
        sample.flags |= 8u;
        nativeReport.header[20]++;
    }
    if ((int32_t)(sample.ackCycles - sample.handoffCycles) < 0 ||
        (int32_t)(sample.wakeCycles - sample.ackCycles) < 0 ||
        (int32_t)(sample.clockBefore - sample.wakeCycles) < 0)
    {
        sample.flags |= 16u;
        nativeReport.header[21]++;
    }
    if (!sample.waitSequence)
    {
        sample.flags |= 32u;
    }
    sbb_native_timer_state.lastCounter = counter;
    nativeReport.header[2]++;
    if (nativeReport.header[2] == 1u)
    {
        nativeReport.header[24] = value;
    }
    if (extra < 0)
    {
        nativeReport.header[5]++;
    }
    if (sample.flags & ~2u)
    {
        nativeReport.header[4]++;
    }
    else
    {
        nativeReport.header[11]++;
        uint32_t dueUpper = sample.clockAfter - (uint32_t)extra * 240u;
        if ((int32_t)(sample.handoffCycles - dueUpper) > 0)
        {
            nativeReport.header[12]++;
        }
        if ((int32_t)(sample.ackCycles - dueUpper) > 480)
        {
            nativeReport.header[13]++;
        }
        uint32_t ackWake = sample.wakeCycles - sample.ackCycles;
        uint32_t wakeVm = sample.clockAfter - sample.wakeCycles;
        if (ackWake > 480u)
        {
            nativeReport.header[14]++;
        }
        if (wakeVm > 480u)
        {
            nativeReport.header[15]++;
        }
        if (ackWake > nativeReport.header[17])
        {
            nativeReport.header[17] = ackWake;
        }
        if (wakeVm > nativeReport.header[18])
        {
            nativeReport.header[18] = wakeVm;
        }
    }
    if (extra > 10)
    {
        nativeReport.header[6]++;
        if (nativeReport.header[25] < 16u)
        {
            nativeReport.peaks[nativeReport.header[25]++] = sample;
        }
    }
    if (extra > 20)
    {
        nativeReport.header[7]++;
    }
    if (extra > 40)
    {
        nativeReport.header[8]++;
    }
    if (extra > 80)
    {
        nativeReport.header[19]++;
    }
    if (extra > 100)
    {
        nativeReport.header[9]++;
    }
    uint32_t minimum = UINT32_MAX;
    uint32_t slot = 16;

    for (uint32_t i = 16; i < 32; i++)
    {
        if (nativeReport.peaks[i].extra < minimum)
        {
            minimum = nativeReport.peaks[i].extra;
            slot = i;
        }
    }
    if ((uint32_t)extra > minimum && extra >= 0)
    {
        nativeReport.peaks[slot] = sample;
    }
}

uint8_t hal_native_timer_report_word(uint32_t index, uint32_t *value)
{
    if (!nativeReport.header[1] || !nativeReport.header[2] || !value ||
        index >= HAL_NATIVE_TIMER_REPORT_WORDS)
    {
        return 0;
    }
    memcpy(value, (const uint8_t *)&nativeReport + index * 4u, sizeof *value);
    return 1;
}
#endif
