/* Temporary observer. Counter algorithm follows ESP-IDF 5.5 systimer_hal.c
 * (Espressif, Apache-2.0); no SDK file or returned clock value is changed. */
#include "hal_platform_services.h"
#if defined(SBB_DIAG_NATIVE_TIMER_PHASE) && SBB_DIAG_NATIVE_TIMER_PHASE
#include <limits.h>
#include <string.h>
#include "esp_cpu.h"
#include "xt_utils.h"
#if !XCHAL_HAVE_S32C1I
#error "Diagnostic reservation requires internal-DRAM hardware CAS; no IRQ-mask fallback"
#endif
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
    NativeClockRead preceding[12];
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

static inline __attribute__((always_inline)) uint32_t nativeFetchIncrement(volatile uint32_t *word)
{
    uint32_t previous;

    do
    {
        previous = *word;
        __asm__ volatile("" : : : "memory");
    } while (!xt_utils_compare_and_set(word, previous, previous + 1u));
    __asm__ volatile("memw" : : : "memory");
    return previous;
}

uint64_t __real_systimer_hal_get_counter_value(systimer_hal_context_t *hal, uint32_t counter);

/* Single writer: only the measured Runtime task, never an ISR or another core. */
uint64_t __attribute__((optimize("Os")))
__wrap_systimer_hal_get_counter_value(systimer_hal_context_t *hal, uint32_t counter)
{
    if (counter != SYSTIMER_COUNTER_ESPTIMER || !nativeClockProbeOwner())
    {
        return __real_systimer_hal_get_counter_value(hal, counter);
    }
    uint32_t reserved = nativeFetchIncrement(&sbb_native_clock_cursor);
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
    NativeClockRead *read = &sbb_native_clock_ring[reserved & 31u];
    read->begin = before;
    read->end = after;
    read->low = low;
    read->high = high;
    read->polls = polls;
    read->retries = retries;
    read->scope = sbb_native_timer_state.scope;
    read->callerBegin = 0;
    read->callerEnd = 0;
    read->callerPc = 0;
    __asm__ volatile("memw" : : : "memory");
    read->sequence = reserved + 1u;
    return ((uint64_t)high << 32) | low;
}

int64_t __real_esp_timer_get_time(void);

static void __attribute__((noinline, optimize("Os"))) nativeClockSiteRecord(uint32_t pc)
{
    for (uint32_t i = 0; i < 4u; i++)
    {
        volatile uint32_t *slot = &nativeReport.header[13u + i];
        uint32_t found = *slot;
        if (!found)
        {
            __asm__ volatile("" : : : "memory");
            (void)xt_utils_compare_and_set(slot, 0, pc);
            __asm__ volatile("memw" : : : "memory");
            found = *slot;
        }
        if (found != pc)
        {
            continue;
        }
        uint32_t countIndex = 18u + i;
        if (i >= 2u)
        {
            countIndex++;
        }
        (void)nativeFetchIncrement(&nativeReport.header[countIndex]);
        return;
    }
    (void)nativeFetchIncrement(&nativeReport.header[24]);
}

static void __attribute__((noinline, optimize("Os")))
nativeCompleteClockRead(uint32_t value, uint32_t before, uint32_t after, uint32_t pc,
                        uint32_t direct)
{
    uint32_t cursor = sbb_native_clock_cursor;
    uint32_t available = cursor;
    if (available > 32u)
    {
        available = 32u;
    }
    (void)nativeFetchIncrement(&nativeReport.header[26]);

    /* A nested completed kernel read already has caller metadata. */
    for (uint32_t i = 0; i < available; i++)
    {
        NativeClockRead *read = &sbb_native_clock_ring[(cursor - i - 1u) & 31u];
        uint32_t returned = (read->low >> 4) | (read->high << 28);
        if (read->callerPc || returned != value)
        {
            continue;
        }
        uint32_t sequence = read->sequence;
        read->callerBegin = before;
        read->callerEnd = after;
        read->callerPc = pc;
        if (direct)
        {
            read->scope |= 0x80000000u;
        }
        if (read->sequence != sequence)
        {
            read->scope |= 0x40000000u;
            (void)nativeFetchIncrement(&nativeReport.header[27]);
        }
        return;
    }
    (void)nativeFetchIncrement(&nativeReport.header[17]);
}

int64_t __attribute__((optimize("Os"))) __wrap_esp_timer_get_time(void)
{
    if (!nativeClockProbeOwner())
    {
        return __real_esp_timer_get_time();
    }
    uint32_t before = hal_native_timer_cycles();
    int64_t value = __real_esp_timer_get_time();
    uint32_t after = hal_native_timer_cycles();
    uint32_t pc = (uint32_t)(uintptr_t)__builtin_return_address(0);
    nativeCompleteClockRead((uint32_t)value, before, after, pc, 1);
    nativeClockSiteRecord(pc);
    return value;
}

int64_t __attribute__((optimize("Os"))) hal_native_timer_clock_read(void)
{
    uint32_t before = hal_native_timer_cycles();
    int64_t value = __real_esp_timer_get_time();
    uint32_t after = hal_native_timer_cycles();
    uint32_t pc = (uint32_t)(uintptr_t)__builtin_return_address(0);
    nativeCompleteClockRead((uint32_t)value, before, after, pc, 0);
    (void)nativeFetchIncrement(&nativeReport.header[25]);
    return value;
}

_Static_assert(sizeof nativeReport == HAL_NATIVE_TIMER_REPORT_WORDS * 4u, "Report layout");
_Static_assert(sizeof nativeReport + sizeof sbb_native_clock_ring + sizeof sbb_native_clock_cursor +
                       sizeof sbb_native_clock_task + sizeof sbb_native_timer_state <=
                   4096u,
               "Temporary observer budget");

void hal_native_timer_reset(void)
{
    sbb_native_timer_state.enabled = 0;
    memset(&nativeReport, 0, sizeof nativeReport);
    memset(sbb_native_clock_ring, 0, sizeof sbb_native_clock_ring);
    memset((void *)&sbb_native_timer_state, 0, sizeof sbb_native_timer_state);
    sbb_native_clock_cursor = 0;
    sbb_native_clock_task = xTaskGetCurrentTaskHandle();
    nativeReport.header[0] = 31;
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
    uint8_t directSeen = 0;
    uint32_t directIndex = 0;
    uint32_t directSequence = 0;
    peak.extra = (uint32_t)extra;
    peak.value = value;
    peak.due = value - (uint32_t)extra;
    uint32_t scanCursor = sbb_native_clock_cursor;
    uint32_t available = scanCursor;
    if (available > 32u)
    {
        available = 32u;
    }

    for (uint32_t i = scanCursor - available; i != scanCursor; i++)
    {
        const NativeClockRead *read = &sbb_native_clock_ring[i & 31u];
        uint32_t when = clockValue(read);
        if (!(read->scope & 0xc0000000u) && read->scope == 1 && when == value)
        {
            peak.vm = *read;
        }
        int32_t relative = (int32_t)(when - peak.due);
        if ((read->scope & 0x80000000u) && !(read->scope & 0x40000000u) && relative >= 0 &&
            relative <= extra)
        {
            directSeen = 1;
            directIndex = i & 31u;
            directSequence = read->sequence;
            peak.flags |= 4u;
        }
        if (!(read->scope & 0xc0000000u) && read->scope == 2 && relative >= -200 &&
            relative <= extra &&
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
    for (uint32_t group = 0; group < 2u; group++)
    {
        if (group && !directSeen)
        {
            break;
        }
        uint32_t minimum = UINT32_MAX;
        uint32_t slot = group * 2u;

        for (uint32_t i = group * 2u; i < group * 2u + 2u; i++)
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
            if (group)
            {
                capture->peak.ack = sbb_native_clock_ring[directIndex];
                if (capture->peak.ack.sequence != directSequence)
                {
                    capture->peak.flags |= 2u;
                    (void)nativeFetchIncrement(&nativeReport.header[27]);
                }
            }
            memset(capture->preceding, 0, sizeof capture->preceding);

            for (uint32_t i = 0; i < 12u; i++)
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
