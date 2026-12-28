/* Temporary hardware alarm attribution; unchanged VM time_now endpoint. */
#include "hal_platform_services.h"
#if defined(SBB_DIAG_NATIVE_TIMER_PHASE) && SBB_DIAG_NATIVE_TIMER_PHASE
#include <limits.h>
#include <string.h>

typedef struct
{
    uint32_t extra;
    uint32_t due;
    uint32_t value;
    uint32_t irqDue;
    uint32_t irqLag;
    uint32_t flags;
    uint32_t phase;
    uint32_t peerPc;
    uint32_t registryBegin;
    uint32_t registryEnd;
    uint32_t pollBegin;
    uint32_t pollEnd;
} NativePeak;

typedef struct
{
    uint32_t header[16];
    NativePeak peaks[32];
} NativeReport;

volatile HalNativeTimerState sbb_native_timer_state;
/* Core1 ISR writer, Core1 post-endpoint reader. Never task-reset live fields. */
volatile uint32_t sbb_native_irq_lag;
volatile uint32_t sbb_native_irq_due;
static NativeReport nativeReport;

_Static_assert(sizeof nativeReport == HAL_NATIVE_TIMER_REPORT_WORDS * 4u, "Report layout");
_Static_assert(sizeof nativeReport + sizeof sbb_native_timer_state + 8u <= 4096u,
               "Temporary observer budget");

void hal_native_timer_reset(void)
{
    sbb_native_timer_state.enabled = 0;
    memset(&nativeReport, 0, sizeof nativeReport);
    memset((void *)&sbb_native_timer_state, 0, sizeof sbb_native_timer_state);
    nativeReport.header[0] = 38;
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
    sample.irqDue = sbb_native_irq_due;
    sample.irqLag = sbb_native_irq_lag;
    sample.phase = sbb_native_timer_state.currentPhase;
    sample.peerPc = peerPc;
    sample.registryBegin = sbb_native_timer_state.registryBegin;
    sample.registryEnd = sbb_native_timer_state.registryEnd;
    sample.pollBegin = sbb_native_timer_state.pollBegin;
    sample.pollEnd = sbb_native_timer_state.pollEnd;
    if (sample.irqDue != sample.due || sample.irqDue != sbb_native_irq_due)
    {
        sample.flags |= 1u;
    }
    else
    {
        nativeReport.header[10]++;
        if (sample.irqLag > 68u)
        {
            nativeReport.header[11]++;
        }
        if (sample.irqLag > 80u)
        {
            nativeReport.header[12]++;
        }
        if (sample.irqLag > nativeReport.header[13])
        {
            nativeReport.header[13] = sample.irqLag;
        }
    }
    if (counter != sbb_native_timer_state.lastCounter + 1u)
    {
        sample.flags |= 2u;
        nativeReport.header[3] += counter - sbb_native_timer_state.lastCounter - 1u;
    }
    if (sample.flags)
    {
        nativeReport.header[4]++;
    }
    sbb_native_timer_state.lastCounter = counter;
    nativeReport.header[2]++;
    if (nativeReport.header[2] == 1u)
    {
        nativeReport.header[14] = value;
    }
    if (extra < 0)
    {
        nativeReport.header[5]++;
    }
    if (extra > 10)
    {
        nativeReport.header[6]++;
        if (nativeReport.header[15] < 16u)
        {
            nativeReport.peaks[nativeReport.header[15]++] = sample;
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
    if (extra > 100)
    {
        nativeReport.header[9]++;
    }
    uint32_t minimum = UINT32_MAX;
    uint32_t slot = 16;

    for (uint32_t i = 16; i < sizeof nativeReport.peaks / sizeof nativeReport.peaks[0]; i++)
    {
        if (nativeReport.peaks[i].extra < minimum)
        {
            minimum = nativeReport.peaks[i].extra;
            slot = i;
        }
    }
    if (extra >= 0 && (uint32_t)extra > minimum)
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
