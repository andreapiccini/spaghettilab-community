/* Temporary same-sample pipeline observer; no extra microsecond clock call. */
#include "hal_platform_services.h"
#if defined(SBB_DIAG_NATIVE_TIMER_PHASE) && SBB_DIAG_NATIVE_TIMER_PHASE
#include <string.h>
#include <limits.h>
#include "esp_cpu.h"
#include "xtensa/xt_perf_consts.h"
#include "xtensa-debug-module.h"

typedef struct
{
    uint32_t extra;
    uint32_t due;
    uint32_t value;
    uint32_t irqCycles;
    uint32_t irqDue;
    uint32_t readyCycles;
    uint32_t readyDue;
    uint32_t clockBefore;
    uint32_t clockAfter;
    uint32_t clockValue;
    uint32_t peerPc;
    uint32_t flags;
    uint32_t irqPhase;
    uint32_t irqStalls;
    uint32_t clockStalls;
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
    uint32_t irqMatches;
    uint32_t readyMatches;
    uint32_t clockSpanOver2;
    uint32_t maxClockSpanCycles;
    uint32_t allIrqLate;
    uint32_t lateIrqLate;
    uint32_t allReadyLate;
    uint32_t lateReadyLate;
    uint32_t afterReadyOver10;
    uint32_t lateNoClock;
    uint32_t maxIrqToReadyCycles;
    uint32_t maxReadyToClockCycles;
    uint32_t lastCounter;
    uint32_t firstValue;
    uint32_t reserved;
    NativePeak peaks[32];
} NativeReport;

volatile HalNativeTimerState sbb_native_timer_state;
static NativeReport nativeReport;
static uint32_t savedControl;
static uint32_t savedCounter;
static uint32_t savedGlobal;
static uint32_t monitorOwned;
static uint32_t savedControl1;
static uint32_t savedCounter1;

/* First and repeated Flash fetch, before Start; cache state is not forced. */
static __attribute__((noinline, noipa)) void calibrateFlashFetch(void)
{
    __asm__ volatile(".rept 256\n nop\n .endr" : : : "memory");
}


static uint32_t nativeRegisterRead(uint32_t address)
{
    uint32_t value;
    __asm__ volatile("rer %0,%1" : "=r"(value) : "r"(address) : "memory");
    return value;
}

static void nativeRegisterWrite(uint32_t address, uint32_t value)
{
    __asm__ volatile("wer %0,%1" : : "r"(value), "r"(address) : "memory");
}

_Static_assert(sizeof nativeReport == HAL_NATIVE_TIMER_REPORT_WORDS * 4u, "Report layout");
_Static_assert(sizeof nativeReport + sizeof sbb_native_timer_state + 24u <= 4096u, "Probe data cap");

void hal_native_timer_reset(void)
{
    sbb_native_timer_state.enabled = 0;
    memset(&nativeReport, 0, sizeof nativeReport);
    memset((void *)&sbb_native_timer_state, 0, sizeof sbb_native_timer_state);
    nativeReport.version = 16;
    savedControl = nativeRegisterRead(ERI_PERFMON_PMCTRL0);
    savedCounter = nativeRegisterRead(ERI_PERFMON_PM0);
    savedGlobal = nativeRegisterRead(ERI_PERFMON_PGM);
    savedControl1 = nativeRegisterRead(ERI_PERFMON_PMCTRL0 + 4u);
    savedCounter1 = nativeRegisterRead(ERI_PERFMON_PM1);
    nativeRegisterWrite(ERI_PERFMON_PGM, 0);
    nativeRegisterWrite(ERI_PERFMON_PM0, 0);
    nativeRegisterWrite(ERI_PERFMON_PMCTRL0,
                        (6u << PMCTRL_TRACELEVEL_SHIFT) |
                        (XTPERF_CNT_I_STALL << PMCTRL_SELECT_SHIFT) |
                        (XTPERF_MASK_I_STALL_ALL << PMCTRL_MASK_SHIFT));
    nativeRegisterWrite(ERI_PERFMON_PM1, 0);
    nativeRegisterWrite(ERI_PERFMON_PMCTRL0 + 4u,
                        (6u << PMCTRL_TRACELEVEL_SHIFT) |
                        (XTPERF_CNT_CYCLES << PMCTRL_SELECT_SHIFT) |
                        (XTPERF_MASK_CYCLES << PMCTRL_MASK_SHIFT));
    nativeRegisterWrite(ERI_PERFMON_PGM, 1);
    monitorOwned = 1;
    nativeReport.allIrqLate = nativeRegisterRead(ERI_PERFMON_PMCTRL0);
    nativeReport.lateIrqLate = (uint32_t)esp_cpu_get_core_id();
    nativeReport.reserved = savedGlobal;
    uint32_t calibration[6];

    for (uint32_t i = 0; i < 2u; i++)
    {
        uint32_t beforeStalls = nativeRegisterRead(ERI_PERFMON_PM0);
        uint32_t beforeNormal = nativeRegisterRead(ERI_PERFMON_PM1);
        uint32_t beforeCycles = hal_native_timer_cycles();
        calibrateFlashFetch();
        uint32_t afterCycles = hal_native_timer_cycles();
        uint32_t afterNormal = nativeRegisterRead(ERI_PERFMON_PM1);
        uint32_t afterStalls = nativeRegisterRead(ERI_PERFMON_PM0);
        calibration[i * 3u] = afterCycles - beforeCycles;
        calibration[i * 3u + 1u] = afterStalls - beforeStalls;
        calibration[i * 3u + 2u] = afterNormal - beforeNormal;
    }
    nativeReport.allReadyLate = calibration[0];
    nativeReport.lateReadyLate = calibration[1];
    nativeReport.afterReadyOver10 = calibration[2];
    nativeReport.lateNoClock = calibration[3];
    nativeReport.maxIrqToReadyCycles = calibration[4];
    nativeReport.maxReadyToClockCycles = calibration[5];
    sbb_native_timer_state.enabled = 1;
}

void hal_native_timer_stop(void)
{
    sbb_native_timer_state.enabled = 0;
    if (monitorOwned)
    {
        nativeRegisterWrite(ERI_PERFMON_PGM, 0);
        nativeRegisterWrite(ERI_PERFMON_PMCTRL0, savedControl);
        nativeRegisterWrite(ERI_PERFMON_PM0, savedCounter);
        nativeRegisterWrite(ERI_PERFMON_PMCTRL0 + 4u, savedControl1);
        nativeRegisterWrite(ERI_PERFMON_PM1, savedCounter1);
        nativeRegisterWrite(ERI_PERFMON_PGM, savedGlobal);
        monitorOwned = 0;
    }
    nativeReport.frozen = 1;
}

void hal_native_timer_sample(uint32_t counter, uint32_t value, int32_t extra, uint32_t peerPc)
{
    if (!sbb_native_timer_state.enabled || counter == sbb_native_timer_state.lastCounter)
    {
        return;
    }
    NativePeak snapshot;
    uint32_t irqBefore = sbb_native_timer_state.irqCycles;
    snapshot.extra = (uint32_t)extra;
    snapshot.due = value - (uint32_t)extra;
    snapshot.value = value;
    snapshot.irqCycles = irqBefore;
    snapshot.irqDue = sbb_native_timer_state.irqDue;
    snapshot.readyCycles = sbb_native_timer_state.readyCycles;
    snapshot.readyDue = sbb_native_timer_state.readyDue;
    snapshot.clockBefore = sbb_native_timer_state.clockBefore;
    snapshot.clockAfter = sbb_native_timer_state.clockAfter;
    snapshot.clockValue = sbb_native_timer_state.clockValue;
    snapshot.peerPc = peerPc;
    snapshot.flags = 0;
    snapshot.irqPhase = sbb_native_timer_state.irqPhase;
    snapshot.irqStalls = sbb_native_timer_state.irqStalls;
    snapshot.clockStalls = sbb_native_timer_state.clockStalls;
    if (irqBefore != sbb_native_timer_state.irqCycles)
    {
        snapshot.flags |= 1u;
    }
    if (snapshot.irqDue != snapshot.due)
    {
        snapshot.flags |= 2u;
    }
    else
    {
        nativeReport.irqMatches++;
    }
    if (snapshot.readyDue != snapshot.due)
    {
        snapshot.flags |= 4u;
    }
    else
    {
        nativeReport.readyMatches++;
    }
    if (snapshot.clockValue != value)
    {
        snapshot.flags |= 8u;
    }
    else
    {
        nativeReport.clockMatches++;
    }
    uint32_t span = snapshot.clockAfter - snapshot.clockBefore;
    if (span > nativeReport.maxClockSpanCycles)
    {
        nativeReport.maxClockSpanCycles = span;
    }
    if (span > 480u)
    {
        nativeReport.clockSpanOver2++;
        snapshot.flags |= 16u;
    }
    if ((int32_t)(snapshot.readyCycles - snapshot.clockBefore) > 0)
    {
        snapshot.flags |= 32u;
    }
    if (snapshot.flags)
    {
        nativeReport.invalid++;
    }
    if (counter != nativeReport.lastCounter + 1u)
    {
        nativeReport.missed += counter - nativeReport.lastCounter - 1u;
    }
    nativeReport.lastCounter = counter;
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
    /* Keep all maxima, even when the associated metadata is invalid. */
    uint32_t slot = 32u;
    uint32_t minimum = UINT32_MAX;

    for (uint32_t i = 0; i < 32u; i++)
    {
        if (nativeReport.peaks[i].extra < minimum)
        {
            minimum = nativeReport.peaks[i].extra;
            slot = i;
        }
    }
    if (slot < 32u && (uint32_t)extra > minimum)
    {
        nativeReport.peaks[slot] = snapshot;
    }
}

uint8_t hal_native_timer_report_word(uint32_t index, uint32_t *value)
{
    if (!nativeReport.frozen || value == NULL ||
        index >= HAL_NATIVE_TIMER_REPORT_WORDS)
    {
        return 0;
    }
    memcpy(value, (const uint8_t *)&nativeReport + index * 4u, sizeof *value);
    return 1;
}
#endif
