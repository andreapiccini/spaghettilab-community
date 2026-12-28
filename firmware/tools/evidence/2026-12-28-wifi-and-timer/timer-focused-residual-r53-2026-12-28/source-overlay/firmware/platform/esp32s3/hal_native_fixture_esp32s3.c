/* Temporary full-tick observer. Original VM clock and SDK handler are preserved. */
#include "hal_platform_services.h"
#if defined(SBB_DIAG_NATIVE_TIMER_PHASE) && SBB_DIAG_NATIVE_TIMER_PHASE
#include <limits.h>
#include <stdatomic.h>
#include <string.h>
#include "esp_cpu.h"
#include "esp_intr_alloc.h"
#include "soc/periph_defs.h"

#define TICK_SLOTS 8u
#define PEAK_SLOTS 32u

typedef struct
{
    uint32_t begin;
    uint32_t end;
    uint32_t sequence;
} TickInterval;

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
    uint32_t tickBegin;
    uint32_t tickEnd;
    uint32_t tickSequence;
    uint32_t tickSpan;
    uint32_t dueCycles;
    uint32_t overlaps;
    uint32_t nearTick;
    uint32_t reserved;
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
    uint32_t clockMatches;
    uint32_t allOverlap;
    uint32_t lateOverlap;
    uint32_t clockSpanOver2;
    uint32_t maxClockSpan;
    uint32_t allNear;
    uint32_t lateNear;
    uint32_t late20Overlap;
    uint32_t late20Near;
    uint32_t maxTickSpan;
    uint32_t late20;
    uint32_t tornCopies;
    uint32_t source;
    uint32_t registrations;
    uint32_t firstValue;
    uint32_t firstLateCount;
    NativePeak peaks[PEAK_SLOTS];
} NativeReport;

volatile HalNativeTimerState sbb_native_timer_state;
static NativeReport nativeReport;
static volatile TickInterval tickRing[TICK_SLOTS];
static volatile uint32_t tickCursor;
static uint32_t registrations;
static uint32_t registeredSource;

void SysTickIsrHandler(void *arg);
esp_err_t __real_esp_intr_alloc(int source, int flags, intr_handler_t handler, void *arg,
                                intr_handle_t *retHandle);

/* The original handler runs once; publishing the interval happens afterwards. */
static void __attribute__((optimize("Os"))) fullTickProbe(void *arg)
{
    uint32_t before = hal_native_timer_cycles();
    SysTickIsrHandler(arg);
    uint32_t after = hal_native_timer_cycles();
    uint32_t cursor = tickCursor;
    volatile TickInterval *interval = &tickRing[cursor & (TICK_SLOTS - 1u)];
    interval->begin = before;
    interval->end = after;
    interval->sequence = cursor + 1u;
    __asm__ volatile("memw" : : : "memory");
    tickCursor = cursor + 1u;
}

/* Only substitute the known Core 1 tick callback; all allocation flags survive. */
esp_err_t __wrap_esp_intr_alloc(int source, int flags, intr_handler_t handler, void *arg,
                                intr_handle_t *retHandle)
{
    if (source == ETS_SYSTIMER_TARGET0_INTR_SOURCE + 1 && handler == SysTickIsrHandler &&
        esp_cpu_get_core_id() == 1)
    {
        esp_err_t result = __real_esp_intr_alloc(source, flags, fullTickProbe, arg, retHandle);
        if (result == ESP_OK)
        {
            registrations++;
            registeredSource = (uint32_t)source;
        }
        return result;
    }
    return __real_esp_intr_alloc(source, flags, handler, arg, retHandle);
}

_Static_assert(sizeof nativeReport == HAL_NATIVE_TIMER_REPORT_WORDS * 4u, "Report layout");
_Static_assert(sizeof nativeReport + sizeof sbb_native_timer_state + sizeof tickRing +
                       sizeof tickCursor + sizeof registrations + sizeof registeredSource <=
                   4096u,
               "Temporary observer budget");

void hal_native_timer_reset(void)
{
    sbb_native_timer_state.enabled = 0;
    memset(&nativeReport, 0, sizeof nativeReport);
    memset((void *)&sbb_native_timer_state, 0, sizeof sbb_native_timer_state);
    nativeReport.version = 34;
    nativeReport.source = registeredSource;
    nativeReport.registrations = registrations;
    sbb_native_timer_state.enabled = 1;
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
    NativePeak snapshot = {0};
    snapshot.extra = (uint32_t)extra;
    snapshot.value = value;
    snapshot.due = value - (uint32_t)extra;
    snapshot.clockBefore = sbb_native_timer_state.clockBefore;
    snapshot.clockAfter = sbb_native_timer_state.clockAfter;
    snapshot.clockValue = sbb_native_timer_state.clockValue;
    snapshot.peerPc = peerPc;
    uint32_t span = snapshot.clockAfter - snapshot.clockBefore;
    uint32_t clockCycles = snapshot.clockBefore + span / 2u;
    snapshot.dueCycles = clockCycles - (uint32_t)extra * 240u;
    if (snapshot.clockValue != value)
    {
        snapshot.flags |= 1u;
    }
    else
    {
        nativeReport.clockMatches++;
    }
    if (span > 480u)
    {
        snapshot.flags |= 2u;
        nativeReport.clockSpanOver2++;
    }
    if (span > nativeReport.maxClockSpan)
    {
        nativeReport.maxClockSpan = span;
    }
    if (counter != nativeReport.seen + 1u)
    {
        nativeReport.missed++;
        snapshot.flags |= 4u;
    }
    sbb_native_timer_state.lastCounter = counter;
    nativeReport.seen++;
    if (nativeReport.seen == 1u)
    {
        nativeReport.firstValue = value;
    }
    if (extra < 0)
    {
        nativeReport.early++;
        return;
    }
    uint32_t cursor = tickCursor;
    uint32_t available = cursor;
    if (available > TICK_SLOTS)
    {
        available = TICK_SLOTS;
    }

    /* Ignore later ticks: they cannot explain the already returned VM clock. */
    for (uint32_t i = cursor - available; i != cursor; i++)
    {
        TickInterval tick;
        tick.begin = tickRing[i & (TICK_SLOTS - 1u)].begin;
        tick.end = tickRing[i & (TICK_SLOTS - 1u)].end;
        tick.sequence = tickRing[i & (TICK_SLOTS - 1u)].sequence;
        if (tick.sequence != i + 1u)
        {
            snapshot.flags |= 8u;
            continue;
        }
        if ((int32_t)(snapshot.clockAfter - tick.end) >= 0)
        {
            snapshot.tickBegin = tick.begin;
            snapshot.tickEnd = tick.end;
            snapshot.tickSequence = tick.sequence;
            snapshot.tickSpan = tick.end - tick.begin;
        }
    }
    atomic_signal_fence(memory_order_seq_cst);
    if (cursor != tickCursor)
    {
        snapshot.flags |= 8u;
        nativeReport.tornCopies++;
    }
    if (!snapshot.tickSequence)
    {
        snapshot.flags |= 16u;
    }
    else
    {
        snapshot.nearTick = snapshot.clockAfter - snapshot.tickEnd <= 40u * 240u;
        uint32_t dueLower = snapshot.clockBefore - ((uint32_t)extra + 1u) * 240u;
        uint32_t dueUpper = snapshot.clockAfter - (uint32_t)extra * 240u;
        if ((int32_t)(snapshot.tickEnd - dueUpper) > 0 &&
            (int32_t)(snapshot.clockBefore - snapshot.tickBegin) >= 0)
        {
            snapshot.overlaps = 2;
        }
        else if ((int32_t)(snapshot.tickEnd - dueLower) > 0 &&
                 (int32_t)(snapshot.clockAfter - snapshot.tickBegin) >= 0)
        {
            snapshot.overlaps = 1;
        }
        if (snapshot.tickSpan > nativeReport.maxTickSpan)
        {
            nativeReport.maxTickSpan = snapshot.tickSpan;
        }
    }
    if (snapshot.flags)
    {
        nativeReport.invalid++;
    }
    else
    {
        nativeReport.allOverlap += snapshot.overlaps == 2u;
        nativeReport.allNear += snapshot.nearTick;
        if (extra > 10)
        {
            nativeReport.lateOverlap += snapshot.overlaps == 2u;
            nativeReport.lateNear += snapshot.nearTick;
        }
        if (extra > 20)
        {
            nativeReport.late20Overlap += snapshot.overlaps == 2u;
            nativeReport.late20Near += snapshot.nearTick;
        }
    }
    if (extra > 10)
    {
        nativeReport.over10++;
        if (nativeReport.firstLateCount < 16u)
        {
            nativeReport.peaks[nativeReport.firstLateCount++] = snapshot;
        }
    }
    if (extra > 20)
    {
        nativeReport.late20++;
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
    uint32_t minimum = UINT32_MAX;
    uint32_t slot = 16u;

    for (uint32_t i = 16u; i < PEAK_SLOTS; i++)
    {
        if (nativeReport.peaks[i].extra < minimum)
        {
            minimum = nativeReport.peaks[i].extra;
            slot = i;
        }
    }
    if ((uint32_t)extra > minimum)
    {
        nativeReport.peaks[slot] = snapshot;
    }
}

uint8_t hal_native_timer_report_word(uint32_t index, uint32_t *value)
{
    if (!nativeReport.frozen || !nativeReport.seen || !value ||
        index >= HAL_NATIVE_TIMER_REPORT_WORDS)
    {
        return 0;
    }
    memcpy(value, (const uint8_t *)&nativeReport + index * 4u, sizeof *value);
    return 1;
}
#endif
