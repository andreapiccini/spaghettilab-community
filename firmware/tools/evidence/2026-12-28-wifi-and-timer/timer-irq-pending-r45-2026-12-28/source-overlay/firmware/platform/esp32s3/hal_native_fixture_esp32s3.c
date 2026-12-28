/* Temporary observer. Counter algorithm follows ESP-IDF 5.5 systimer_hal.c
 * (Espressif, Apache-2.0); no SDK file or returned clock value is changed. */
#include "hal_platform_services.h"
#if defined(SBB_DIAG_NATIVE_TIMER_PHASE) && SBB_DIAG_NATIVE_TIMER_PHASE
#include <limits.h>
#include <string.h>
#include "esp_cpu.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "hal/systimer_hal.h"
#include "hal/systimer_ll.h"
#include "esp_private/systimer.h"

#include "native_clock_probe.h"

typedef struct
{
    uint32_t extra;
    uint32_t due;
    uint32_t value;
    uint32_t flags;
    NativeClockRead vm;
    NativeClockRead ack;
} NativePeak;

typedef struct
{
    NativePeak peak;
    NativeClockRead preceding[10];
} NativeCapture;

typedef struct
{
    uint32_t header[28];
    NativeCapture captures[4];
} NativeReport;

volatile HalNativeTimerState sbb_native_timer_state;
static NativeReport nativeReport;
NativeClockRead sbb_native_clock_ring[32];
uint32_t sbb_native_clock_cursor;
TaskHandle_t sbb_native_clock_task;
extern TaskHandle_t volatile pxCurrentTCBs[configNUM_CORES];
extern unsigned port_interruptNesting[portNUM_PROCESSORS];
uint64_t __real_systimer_hal_get_counter_value(systimer_hal_context_t *hal, uint32_t counter);

/* Single writer: only the measured Runtime task, never an ISR or another core. */
uint64_t __attribute__((optimize("Os")))
__wrap_systimer_hal_get_counter_value(systimer_hal_context_t *hal, uint32_t counter)
{
    if (counter != SYSTIMER_COUNTER_ESPTIMER || !nativeClockProbeOwner())
    {
        return __real_systimer_hal_get_counter_value(hal, counter);
    }
    uint32_t before = hal_native_timer_cycles();
    uint32_t polls = 0;
    uint32_t retries = 0;
    systimer_ll_counter_snapshot(hal->dev, counter);

    while (!systimer_ll_is_counter_value_valid(hal->dev, counter))
    {
        polls++;
    }
    uint32_t first = systimer_ll_get_counter_value_low(hal->dev, counter);
    uint32_t low;
    uint32_t high;

    do
    {
        low = first;
        high = systimer_ll_get_counter_value_high(hal->dev, counter);
        first = systimer_ll_get_counter_value_low(hal->dev, counter);
        if (first != low)
        {
            retries++;
        }
    } while (first != low);
    uint32_t after = hal_native_timer_cycles();
    NativeClockRead *read = &sbb_native_clock_ring[sbb_native_clock_cursor & 31u];
    read->begin = before;
    read->end = after;
    read->low = low;
    read->high = high;
    read->polls = polls;
    read->retries = retries;
    read->sequence = sbb_native_clock_cursor + 1u;
    uint32_t irqBefore = sbb_native_timer_state.irqCycles;
    uint32_t isPending = hal_deadline_pending();
    uint32_t irqAfter = sbb_native_timer_state.irqCycles;
    read->scope = sbb_native_timer_state.scope | (isPending << 31);
    if (irqBefore != irqAfter)
    {
        read->scope |= 0x40000000u;
    }
    read->irqCycles = irqAfter;
    read->callerBegin = 0;
    read->callerEnd = 0;
    read->callerPc = 0;
    sbb_native_clock_cursor++;
    return ((uint64_t)high << 32) | low;
}

_Static_assert(sizeof nativeReport == HAL_NATIVE_TIMER_REPORT_WORDS * 4u, "Report layout");
_Static_assert(sizeof nativeReport + sizeof sbb_native_clock_ring + sizeof sbb_native_clock_cursor +
                       sizeof sbb_native_clock_task + sizeof sbb_native_timer_state <=
                   4096u,
               "Temporary observer budget");

void __attribute__((optimize("Os"))) hal_native_timer_mark(uint32_t phase)
{
    if (!nativeClockProbeOwner())
    {
        return;
    }
    uint32_t previous = sbb_native_timer_state.scope;
    sbb_native_timer_state.scope = 0x10000u | phase;
    (void)hal_time_us();
    sbb_native_timer_state.scope = previous;
}

void hal_native_timer_reset(void)
{
    sbb_native_timer_state.enabled = 0;
    memset(&nativeReport, 0, sizeof nativeReport);
    memset(sbb_native_clock_ring, 0, sizeof sbb_native_clock_ring);
    memset((void *)&sbb_native_timer_state, 0, sizeof sbb_native_timer_state);
    sbb_native_clock_cursor = 0;
    sbb_native_clock_task = xTaskGetCurrentTaskHandle();
    nativeReport.header[0] = 28;
    sbb_native_timer_state.enabled = 1;
}

void hal_native_timer_stop(void)
{
    sbb_native_timer_state.enabled = 0;
    nativeReport.header[1] = 1;
    nativeReport.header[23] = sbb_native_clock_cursor;
}

static uint32_t clockValue(const NativeClockRead *read)
{
    /* ESP32-S3 SDK conversion is ticks/16; preserve its integer truncation. */
    return (uint32_t)((((uint64_t)read->high << 32) | read->low) >> 4);
}

void hal_native_timer_sample(uint32_t counter, uint32_t value, int32_t extra, uint32_t peerPc)
{
    (void)peerPc;
    if (!sbb_native_timer_state.enabled || counter == sbb_native_timer_state.lastCounter)
    {
        return;
    }
    NativePeak peak = {0};
    peak.extra = (uint32_t)extra;
    peak.value = value;
    peak.due = value - (uint32_t)extra;
    uint32_t available = sbb_native_clock_cursor;
    if (available > 32u)
    {
        available = 32u;
    }

    for (uint32_t i = sbb_native_clock_cursor - available; i != sbb_native_clock_cursor; i++)
    {
        const NativeClockRead *read = &sbb_native_clock_ring[i & 31u];
        uint32_t when = clockValue(read);
        if ((read->scope & 0x3fffffffu) == 1 && when == value)
        {
            peak.vm = *read;
        }
        int32_t relative = (int32_t)(when - peak.due);
        if ((read->scope & 0x3fffffffu) == 2 && relative >= -200 && relative <= extra &&
            read->callerEnd - read->callerBegin > peak.ack.callerEnd - peak.ack.callerBegin)
        {
            peak.ack = *read;
        }
    }
    if (!peak.vm.sequence)
    {
        peak.flags |= 1u;
        nativeReport.header[4]++;
    }
    else
    {
        nativeReport.header[10]++;
    }
    if (counter != nativeReport.header[2] + 1u)
    {
        nativeReport.header[3]++;
    }
    sbb_native_timer_state.lastCounter = counter;
    nativeReport.header[2]++;
    if (extra < 0)
    {
        nativeReport.header[5]++;
        return;
    }
    if (extra > 10)
    {
        nativeReport.header[6]++;
        if (peak.vm.retries)
        {
            nativeReport.header[11]++;
        }
        if (peak.ack.retries)
        {
            nativeReport.header[12]++;
        }
    }
    if (extra > 20)
    {
        nativeReport.header[20]++;
    }
    if (extra > 40)
    {
        nativeReport.header[7]++;
    }
    if (extra > 80)
    {
        nativeReport.header[8]++;
    }
    if (extra > 100)
    {
        nativeReport.header[9]++;
    }
    uint32_t minimum = UINT32_MAX;
    uint32_t slot = 0;

    for (uint32_t i = 0; i < 4u; i++)
    {
        if (nativeReport.captures[i].peak.extra < minimum)
        {
            minimum = nativeReport.captures[i].peak.extra;
            slot = i;
        }
    }
    if ((uint32_t)extra > minimum)
    {
        NativeCapture *capture = &nativeReport.captures[slot];
        capture->peak = peak;
        memset(capture->preceding, 0, sizeof capture->preceding);

        /* Copy only matching live sequence slots; never infer overwritten history. */
        for (uint32_t i = 0; i < 10u; i++)
        {
            if (peak.vm.sequence <= i + 1u)
            {
                capture->peak.flags |= 2u;
                continue;
            }
            uint32_t sequence = peak.vm.sequence - i - 1u;
            const NativeClockRead *read = &sbb_native_clock_ring[(sequence - 1u) & 31u];
            if (read->sequence != sequence)
            {
                capture->peak.flags |= 2u;
                continue;
            }
            capture->preceding[i] = *read;
        }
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
