/* Temporary Core 1 fixture observer. No IRQ, original VM clock unchanged. */
#include "hal_platform_services.h"

#if defined(SBB_DIAG_NATIVE_TIMER_PHASE) && SBB_DIAG_NATIVE_TIMER_PHASE
#include <string.h>
#include <limits.h>

typedef struct
{
    uint32_t cycles;
    uint32_t phase;
} NativeMark;

typedef struct
{
    uint32_t extra;
    uint32_t due;
    uint32_t value;
    uint32_t valueCycles;
    uint32_t dueCycles;
    uint32_t phaseAtDue;
    uint32_t calBefore;
    uint32_t calAfter;
    uint32_t calTime;
    uint32_t peerPc;
    uint32_t count;
    uint32_t flags;
    NativeMark marks[32];
} NativePeak;

typedef struct
{
    uint32_t version;
    uint32_t frozen;
    uint32_t seen;
    uint32_t missed;
    uint32_t invalid;
    uint32_t early;
    uint32_t over10;
    uint32_t over40;
    uint32_t over80;
    uint32_t over100;
    uint32_t firstOffset;
    int32_t minOffsetDelta;
    int32_t maxOffsetDelta;
    uint32_t maxCalSpanCycles;
    uint32_t maxSampleAgeUs;
    uint32_t offsetJumps;
    uint32_t lastCounter;
    uint32_t calSpanOver2;
    uint32_t historyShort;
    uint32_t lastValidOffset;
    NativePeak peaks[8];
} NativeReport;

volatile HalNativeTimerState sbb_native_timer_state;
static NativeReport nativeReport;
static NativeMark nativeRing[128];
static uint32_t offsetReady;
_Static_assert(sizeof(NativeReport) == HAL_NATIVE_TIMER_REPORT_WORDS * 4u, "Report layout");
_Static_assert(sizeof nativeReport + sizeof nativeRing + sizeof sbb_native_timer_state +
                       sizeof offsetReady <=
                   4096u,
               "Temporary data budget");

void hal_native_timer_reset(void)
{
    sbb_native_timer_state.enabled = 0;
    memset(&nativeReport, 0, sizeof nativeReport);
    memset(nativeRing, 0, sizeof nativeRing);
    sbb_native_timer_state.cursor = 0;
    sbb_native_timer_state.phase = 0;
    sbb_native_timer_state.lastCounter = 0;
    offsetReady = 0;
    nativeReport.version = 6;
    sbb_native_timer_state.enabled = 1;
}

void hal_native_timer_mark(uint32_t phase)
{
    if (!sbb_native_timer_state.enabled)
    {
        return;
    }
    uint32_t cursor = sbb_native_timer_state.cursor;
    nativeRing[cursor & 127u].cycles = hal_native_timer_cycles();
    nativeRing[cursor & 127u].phase = phase;
    sbb_native_timer_state.phase = phase;
    sbb_native_timer_state.cursor = cursor + 1u;
}

void hal_native_timer_stop(void)
{
    sbb_native_timer_state.enabled = 0;
    nativeReport.frozen = 1;
}

void hal_native_timer_sample(uint32_t counter, uint32_t value, int32_t extra, uint32_t peerPc)
{
    if (!sbb_native_timer_state.enabled || counter == sbb_native_timer_state.lastCounter)
    {
        return;
    }
    uint32_t before = hal_native_timer_cycles();
    uint32_t calTime = (uint32_t)hal_time_us();
    uint32_t after = hal_native_timer_cycles();
    uint32_t span = after - before;
    uint32_t anchor = before + span / 2u;
    uint32_t offset = anchor - calTime * 240u;
    uint32_t age = calTime - value;
    uint32_t flags = 0;
    uint32_t previous = sbb_native_timer_state.lastCounter;
    if (counter != previous + 1u)
    {
        if (counter > previous)
        {
            nativeReport.missed += counter - previous - 1u;
        }
        else
        {
            nativeReport.missed++;
        }
        flags |= 1u;
    }
    sbb_native_timer_state.lastCounter = counter;
    nativeReport.lastCounter = counter;
    nativeReport.seen++;
    if (!offsetReady)
    {
        offsetReady = 1;
        nativeReport.firstOffset = offset;
        nativeReport.lastValidOffset = offset;
    }
    int32_t delta = (int32_t)(offset - nativeReport.firstOffset);
    if (delta < nativeReport.minOffsetDelta)
    {
        nativeReport.minOffsetDelta = delta;
    }
    if (delta > nativeReport.maxOffsetDelta)
    {
        nativeReport.maxOffsetDelta = delta;
    }
    int32_t step = (int32_t)(offset - nativeReport.lastValidOffset);
    if (step < -480 || step > 480)
    {
        nativeReport.offsetJumps++;
        flags |= 2u;
    }
    if (span > 480u)
    {
        nativeReport.calSpanOver2++;
        flags |= 4u;
    }
    else
    {
        nativeReport.lastValidOffset = offset;
    }
    if (span > nativeReport.maxCalSpanCycles)
    {
        nativeReport.maxCalSpanCycles = span;
    }
    if (age > nativeReport.maxSampleAgeUs)
    {
        nativeReport.maxSampleAgeUs = age;
    }
    if (age > 100000u)
    {
        flags |= 8u;
    }
    if (extra < 0)
    {
        nativeReport.early++;
        nativeReport.invalid++;
        return;
    }
    if (extra > 10)
    {
        nativeReport.over10++;
    }
    if (extra > 40)
    {
        nativeReport.over40++;
    }
    if (extra > 80)
    {
        nativeReport.over80++;
    }
    if (extra > 100)
    {
        nativeReport.over100++;
    }
    unsigned slot = 0;
    while (slot < 8u && nativeReport.peaks[slot].extra >= (uint32_t)extra)
    {
        slot++;
    }
    if (slot == 8u)
    {
        if (flags)
        {
            nativeReport.invalid++;
        }
        return;
    }
    for (unsigned i = 7u; i > slot; i--)
    {
        nativeReport.peaks[i] = nativeReport.peaks[i - 1u];
    }
    NativePeak *peak = &nativeReport.peaks[slot];
    memset(peak, 0, sizeof *peak);
    peak->extra = (uint32_t)extra;
    peak->due = value - (uint32_t)extra;
    peak->value = value;
    peak->valueCycles = anchor - age * 240u;
    peak->dueCycles = peak->valueCycles - (uint32_t)extra * 240u;
    peak->calBefore = before;
    peak->calAfter = after;
    peak->calTime = calTime;
    peak->peerPc = peerPc;
    uint32_t cursor = sbb_native_timer_state.cursor;
    uint32_t available = cursor;
    if (available > 128u)
    {
        available = 128u;
    }
    uint32_t start = cursor - available;
    uint32_t dueIndex = cursor;
    for (uint32_t i = start; i != cursor; i++)
    {
        if ((int32_t)(nativeRing[i & 127u].cycles - peak->dueCycles) <= 0)
        {
            dueIndex = i;
        }
    }
    if (dueIndex == cursor)
    {
        flags |= 16u;
        nativeReport.historyShort++;
    }
    else
    {
        peak->phaseAtDue = nativeRing[dueIndex & 127u].phase;
        for (uint32_t i = dueIndex; i != cursor; i++)
        {
            NativeMark mark = nativeRing[i & 127u];
            if ((int32_t)(mark.cycles - peak->valueCycles) > 0)
            {
                break;
            }
            if (peak->count == 32u)
            {
                flags |= 32u;
                break;
            }
            peak->marks[peak->count++] = mark;
        }
    }
    peak->flags = flags;
    if (flags)
    {
        nativeReport.invalid++;
    }
}

uint8_t hal_native_timer_report_word(uint32_t index, uint32_t *value)
{
    if (!nativeReport.frozen || nativeReport.seen == 0 || value == NULL ||
        index >= HAL_NATIVE_TIMER_REPORT_WORDS)
    {
        return 0;
    }
    memcpy(value, (const uint8_t *)&nativeReport + index * 4u, sizeof *value);
    return 1;
}
#endif
