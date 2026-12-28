/* Temporary Core1 PM partition. No cache invalidation or IRQ suppression. */
#include "hal_platform_services.h"
#if defined(SBB_DIAG_NATIVE_TIMER_PHASE) && SBB_DIAG_NATIVE_TIMER_PHASE
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "xtensa/xt_perf_consts.h"
#include "xtensa-debug-module.h"
#include "sdkconfig.h"
#if CONFIG_ESP_DEFAULT_CPU_FREQ_MHZ != 240 || CONFIG_PM_ENABLE
#error "R63 calibrated only for the existing fixed 240MHz bench"
#endif

typedef struct
{
    uint32_t extra;
    uint32_t due;
    uint32_t value;
    uint32_t irqStamp;
    uint32_t wallCycles;
    uint32_t normalCycles;
    uint32_t instructionStalls;
    uint32_t readerTailCycles;
    uint32_t flags;
    uint32_t endpointCycles;
    uint32_t irqCycles;
    uint32_t snapshotCycles;
} NativePeak;

typedef struct
{
    uint32_t header[32];
    NativePeak peaks[32];
} NativeReport;

volatile HalNativeTimerState sbb_native_timer_state;
HalNativeIrq sbb_native_irq;
static NativeReport nativeReport;
static const void *ownerContext;
static uint32_t lastSequence;
_Static_assert(sizeof nativeReport == HAL_NATIVE_TIMER_REPORT_WORDS * 4u, "Report layout");
_Static_assert(sizeof nativeReport + sizeof sbb_native_timer_state + sizeof sbb_native_irq +
                       sizeof ownerContext + sizeof lastSequence <=
                   4096u,
               "Temporary gross data cap");

static void writeRegister(uint32_t address, uint32_t value)
{
    __asm__ volatile("wer %0,%1" ::"r"(value), "r"(address) : "memory");
}

__attribute__((noipa)) static uint32_t calibrationCode(void)
{
    __asm__ volatile(".rept 256\n nop\n .endr" ::: "memory");
    return 1;
}

void hal_native_timer_reset(void)
{
    sbb_native_timer_state.enabled = 0;
    memset(&nativeReport, 0, sizeof nativeReport);
    ownerContext = NULL;
    lastSequence = atomic_load_explicit(&sbb_native_irq.stamp, memory_order_acquire);
    nativeReport.header[0] = 44;
    nativeReport.header[10] = 240;
    nativeReport.header[16] = lastSequence;
    nativeReport.header[23] = xPortGetCoreID();
    if (nativeReport.header[23] != 1)
    {
        nativeReport.header[3] = 1;
        return;
    }
    writeRegister(ERI_PERFMON_PGM, 0);
    writeRegister(ERI_PERFMON_PM0, 0);
    writeRegister(ERI_PERFMON_PM1, 0);
    /* Filter registers only: CPU interrupt state is never changed. */
    writeRegister(ERI_PERFMON_PMCTRL0,
                  (XTPERF_CNT_I_STALL << PMCTRL_SELECT_SHIFT) |
                      (XTPERF_MASK_I_STALL_ALL << PMCTRL_MASK_SHIFT));
    writeRegister(ERI_PERFMON_PMCTRL0 + 4,
                  (XTPERF_CNT_CYCLES << PMCTRL_SELECT_SHIFT) |
                      (XTPERF_MASK_CYCLES << PMCTRL_MASK_SHIFT));
    writeRegister(ERI_PERFMON_PGM, 1);
    nativeReport.header[11] = hal_native_register(ERI_PERFMON_PMCTRL0);
    nativeReport.header[12] = hal_native_register(ERI_PERFMON_PMCTRL0 + 4);
    nativeReport.header[13] = hal_native_register(ERI_PERFMON_PGM);

    for (unsigned repeat = 0; repeat < 2; repeat++)
    {
        uint32_t c = hal_native_register(ERI_PERFMON_PM0);
        uint32_t n = hal_native_register(ERI_PERFMON_PM1);
        uint32_t t = hal_native_cycles();
        nativeReport.header[30] += calibrationCode();
        uint32_t endC = hal_native_register(ERI_PERFMON_PM0);
        uint32_t endN = hal_native_register(ERI_PERFMON_PM1);
        uint32_t endT = hal_native_cycles();
        nativeReport.header[17 + repeat * 3] = endT - t;
        nativeReport.header[18 + repeat * 3] = endN - n;
        nativeReport.header[19 + repeat * 3] = endC - c;
    }
    sbb_native_timer_state.enabled = 1;
}

void hal_native_timer_stop(void)
{
    sbb_native_timer_state.enabled = 0;
    if (nativeReport.header[1])
    {
        return;
    }
    writeRegister(ERI_PERFMON_PGM, 0);
    nativeReport.header[1] = 1;
}

void hal_native_timer_value(uint32_t value, const void *context, uint32_t endpointCycles)
{
    /* The Flash-entry/read tail is retained, never silently attributed to VM. */
    uint32_t sequence = atomic_load_explicit(&sbb_native_irq.stamp, memory_order_acquire);
    uint32_t cache = hal_native_register(ERI_PERFMON_PM0);
    uint32_t normal = hal_native_register(ERI_PERFMON_PM1);
    uint32_t snapshotCycles = hal_native_cycles();
    uint32_t snapshotTime = (uint32_t)hal_time_us();
    uint32_t irqCache = atomic_load_explicit(&sbb_native_irq.cache, memory_order_relaxed);
    uint32_t irqNormal = atomic_load_explicit(&sbb_native_irq.normal, memory_order_relaxed);
    uint32_t irqCycles = sequence;
    uint32_t irqDue = atomic_load_explicit(&sbb_native_irq.due, memory_order_relaxed);
    uint32_t sequenceAfter = atomic_load_explicit(&sbb_native_irq.stamp, memory_order_acquire);
    if (!sbb_native_timer_state.enabled)
    {
        return;
    }
    if (!ownerContext)
    {
        ownerContext = context;
        nativeReport.header[14] = (uint32_t)(uintptr_t)context;
    }
    if (context != ownerContext)
    {
        nativeReport.header[15]++;
        return;
    }
    if (sequence == lastSequence)
    {
        nativeReport.header[8]++;
        return;
    }
    lastSequence = sequence;
    NativePeak sample = {0};
    sample.extra = value - irqDue;
    sample.due = irqDue;
    sample.value = value;
    sample.irqStamp = sequence;
    sample.wallCycles = endpointCycles - irqCycles;
    sample.normalCycles = normal - irqNormal;
    sample.instructionStalls = cache - irqCache;
    sample.readerTailCycles = snapshotCycles - endpointCycles;
    uint32_t tailUs = snapshotTime - value;
    if (tailUs <= 100000u && (tailUs + 1u) * 240u > sample.readerTailCycles)
    {
        /* Bound all post-timestamp work, including any interrupted SDK return. */
        sample.readerTailCycles = (tailUs + 1u) * 240u;
    }
    sample.endpointCycles = endpointCycles;
    sample.irqCycles = irqCycles;
    sample.snapshotCycles = snapshotCycles;
    if (sequence != sequenceAfter)
    {
        sample.flags |= 1u;
    }
    if ((int32_t)sample.extra < 0)
    {
        sample.flags |= 2u;
        nativeReport.header[4]++;
    }
    if (sample.wallCycles > 240u * 100000u || sample.readerTailCycles > 240u * 100000u ||
        sample.extra > 100000u || tailUs > 100000u)
    {
        sample.flags |= 4u;
    }
    if (sample.normalCycles > sample.wallCycles + sample.readerTailCycles + 128u ||
        sample.instructionStalls > sample.normalCycles + 128u)
    {
        sample.flags |= 8u;
    }
    nativeReport.header[2]++;
    nativeReport.header[9] += sample.extra;
    if (sample.readerTailCycles > nativeReport.header[25])
    {
        nativeReport.header[25] = sample.readerTailCycles;
    }
    if (sample.flags)
    {
        nativeReport.header[3]++;
    }
    if (sample.extra > 10)
    {
        nativeReport.header[5]++;
    }
    if (sample.extra > 20)
    {
        nativeReport.header[6]++;
    }
    if (sample.extra > nativeReport.header[7])
    {
        nativeReport.header[7] = sample.extra;
    }

    for (unsigned index = 0; index < sizeof nativeReport.peaks / sizeof nativeReport.peaks[0];
         index++)
    {
        if (sample.extra > nativeReport.peaks[index].extra)
        {
            NativePeak previous = nativeReport.peaks[index];
            nativeReport.peaks[index] = sample;
            sample = previous;
        }
    }
}

uint8_t hal_native_timer_report_word(uint32_t index, uint32_t *value)
{
    if (!nativeReport.header[1] || !value || index >= HAL_NATIVE_TIMER_REPORT_WORDS)
    {
        return 0;
    }
    memcpy(value, (const uint8_t *)&nativeReport + index * sizeof *value, sizeof *value);
    return 1;
}
#endif
