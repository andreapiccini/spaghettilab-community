/* SDK-only diagnostic. All state belongs to core1. No logs in the measured path. */
#include "diagnostics.h"
#include <string.h>
#include "xtensa/xt_perf_consts.h"
#include "xtensa-debug-module.h"

typedef struct
{
    uint32_t extra;
    uint32_t due;
    uint32_t irq;
    uint32_t value;
    uint32_t cycles;
    uint32_t cache;
    uint32_t normal;
    uint32_t switches;
} PerfPeak;

typedef struct
{
    uint32_t version;
    uint32_t mode;
    uint32_t seen;
    uint32_t unmatched;
    uint32_t invalid;
    uint32_t early;
    uint32_t over50;
    uint32_t over80;
    uint32_t over100;
    uint32_t maximum;
    uint32_t max_count;
    uint32_t switched;
    uint32_t coherent;
    uint32_t cacheTotal;
    uint32_t maskedTotal;
    uint32_t cycleTotal;
    PerfPeak peak[4];
} PerfBank;

volatile PerfBank sbb_timer_perf[2];

static volatile struct
{
    uint32_t cache;
    uint32_t normal;
    uint32_t cycles;
    uint32_t when;
    uint32_t due;
    uint32_t switches;
} perf_irq;

volatile uint32_t sbb_perf_ready_due;
volatile uint32_t sbb_perf_ready;
volatile uint32_t sbb_perf_switches;
static uint32_t perf_mode;
volatile uint32_t sbb_perf_irq_normal_max;
volatile uint32_t sbb_perf_irq_last_cycles;
volatile uint32_t sbb_perf_calibration[2][8];
volatile uint32_t sbb_perf_calibration_sum;
volatile uint32_t sbb_perf_config[2][4];
volatile uint32_t sbb_perf_stopped;
_Static_assert(sizeof sbb_timer_perf + sizeof perf_irq + sizeof(sbb_perf_ready_due) +
                       sizeof(sbb_perf_ready) + sizeof(sbb_perf_switches) + sizeof(perf_mode) +
                       sizeof(sbb_perf_config) + sizeof(sbb_perf_stopped) +
                       sizeof(sbb_perf_calibration) + sizeof(sbb_perf_calibration_sum) +
                       sizeof(sbb_perf_irq_normal_max) + sizeof(sbb_perf_irq_last_cycles) <=
                   768,
               "bounded temporary performance observer");
void __real_vTaskSwitchContext(void);

void __wrap_vTaskSwitchContext(void)
{
    if (xPortGetCoreID() == 1)
    {
        ++sbb_perf_switches;
    }
    __real_vTaskSwitchContext();
}

static void perfWrite(uint32_t address, uint32_t value)
{
    __asm__ volatile("wer %0,%1" ::"r"(value), "r"(address) : "memory");
}

/* Read-only first/repeated access; no cache invalidation or interrupt masking. */
static const uint32_t perf_calibration_data[1024] = {[0 ... 1023] = 0x12345678u};

__attribute__((noipa)) static uint32_t perfCalibrationCode(void)
{
    __asm__ volatile(".rept 256\n nop\n .endr" ::: "memory");
    return 1;
}

__attribute__((noipa)) static uint32_t perfCalibrationLoad(void)
{
    volatile const uint32_t *p = perf_calibration_data;
    uint32_t sum = 0;

    for (unsigned i = 0; i < 1024; ++i)
    {
        sum += p[i];
    }
    return sum;
}

static void perfCalibrate(void)
{
    for (unsigned i = 0; i < 2; ++i)
    {
        uint32_t c = hal_timer_perf_reg(ERI_PERFMON_PM0);
        uint32_t n = hal_timer_perf_reg(ERI_PERFMON_PM1);
        uint32_t t = hal_timer_perf_cycles();
        uint32_t q = sbb_perf_switches;
        if (perf_mode)
        {
            sbb_perf_calibration_sum = perfCalibrationLoad();
        }
        else
        {
            sbb_perf_calibration_sum = perfCalibrationCode();
        }
        uint32_t endC = hal_timer_perf_reg(ERI_PERFMON_PM0);
        uint32_t endN = hal_timer_perf_reg(ERI_PERFMON_PM1);
        uint32_t endT = hal_timer_perf_cycles();
        uint32_t endQ = sbb_perf_switches;
        sbb_perf_calibration[perf_mode][4 * i] = endT - t;
        sbb_perf_calibration[perf_mode][4 * i + 1] = endC - c;
        sbb_perf_calibration[perf_mode][4 * i + 2] = endN - n;
        sbb_perf_calibration[perf_mode][4 * i + 3] = endQ - q;
    }
}

void hal_timer_perf_reset(void)
{
    /* Successful Load runs in the sole Runtime on core1, with old waits canceled. */
    LogLevel level;
    perf_mode = diagnostics_profile_level(31, &level) == ERR_OK && level == LOG_DEBUG;
    memset((void *)&sbb_timer_perf[perf_mode], 0, sizeof(PerfBank));
    sbb_timer_perf[perf_mode].version = 3;
    sbb_timer_perf[perf_mode].mode = perf_mode;
    sbb_perf_ready = 0;
    memset((void *)&perf_irq, 0, sizeof perf_irq);
    perfWrite(ERI_PERFMON_PGM, 0);
    perfWrite(ERI_PERFMON_PM0, 0);
    perfWrite(ERI_PERFMON_PM1, 0);
    /* KRNLCNT=0: count only CINTLEVEL<=TRACELEVEL=0; no overflow interrupt. */
    uint32_t select;
    if (perf_mode)
    {
        select = XTPERF_CNT_D_STALL;
    }
    else
    {
        select = XTPERF_CNT_I_STALL;
    }
    uint32_t mask;
    if (perf_mode)
    {
        mask = XTPERF_MASK_D_STALL_ALL;
    }
    else
    {
        mask = XTPERF_MASK_I_STALL_ALL;
    }
    perfWrite(ERI_PERFMON_PMCTRL0, (select << PMCTRL_SELECT_SHIFT) | (mask << PMCTRL_MASK_SHIFT));
    perfWrite(ERI_PERFMON_PMCTRL0 + 4,
              (XTPERF_CNT_CYCLES << PMCTRL_SELECT_SHIFT) |
                  (XTPERF_MASK_CYCLES << PMCTRL_MASK_SHIFT));
    perfWrite(ERI_PERFMON_PGM, 1);
    sbb_perf_stopped = 0;
    sbb_perf_config[perf_mode][0] = hal_timer_perf_reg(ERI_PERFMON_PMCTRL0);
    sbb_perf_config[perf_mode][1] = hal_timer_perf_reg(ERI_PERFMON_PMCTRL0 + 4);
    sbb_perf_config[perf_mode][2] = hal_timer_perf_reg(ERI_PERFMON_PGM);
    sbb_perf_config[perf_mode][3] = xPortGetCoreID();
    perfCalibrate();
}

void hal_timer_perf_stop(void)
{
    perfWrite(ERI_PERFMON_PGM, 0);
    sbb_perf_stopped = 1;
}

void hal_timer_perf_value(uint32_t value, uint32_t cache, uint32_t normal, uint32_t cycles,
                          uint32_t switches)
{
    sbb_perf_ready = 0;
    volatile PerfBank *b = &sbb_timer_perf[perf_mode];
    ++b->seen;
    uint32_t due = sbb_perf_ready_due;
    if (due != perf_irq.due || !perf_irq.when)
    {
        ++b->unmatched;
        return;
    }
    int32_t extra = (int32_t)(value - due);
    if (extra < 0)
    {
        ++b->early;
        return;
    }
    if (extra > 50)
    {
        ++b->over50;
    }
    if (extra > 80)
    {
        ++b->over80;
    }
    if (extra > 100)
    {
        ++b->over100;
    }
    if ((uint32_t)extra > b->maximum)
    {
        b->maximum = (uint32_t)extra;
        b->max_count = 1;
    }
    else if ((uint32_t)extra == b->maximum)
    {
        ++b->max_count;
    }
    PerfPeak p = {(uint32_t)extra,
                  due,
                  perf_irq.when,
                  value,
                  cycles - perf_irq.cycles,
                  cache - perf_irq.cache,
                  normal - perf_irq.normal,
                  switches - perf_irq.switches};
    uint32_t wall = value - perf_irq.when;
    uint32_t expected = wall * 240u;
    if (wall > 100000u || p.cycles + 960u < expected || p.cycles > expected + 960u ||
        p.normal > p.cycles + 128u || p.cache > p.normal + 128u)
    {
        ++b->invalid;
        return;
    }
    if (p.switches)
    {
        ++b->switched;
    }
    else
    {
        ++b->coherent;
        uint64_t c = (uint64_t)b->cacheTotal + p.cache;
        uint32_t maskedDeltaCycles = 0;
        if (p.cycles > p.normal)
        {
            maskedDeltaCycles = p.cycles - p.normal;
        }
        uint64_t m = (uint64_t)b->maskedTotal + maskedDeltaCycles;
        uint64_t t = (uint64_t)b->cycleTotal + p.cycles;
        if (c > UINT32_MAX || m > UINT32_MAX || t > UINT32_MAX)
        {
            ++b->invalid;
        }
        else
        {
            b->cacheTotal = (uint32_t)c;
            b->maskedTotal = (uint32_t)m;
            b->cycleTotal = (uint32_t)t;
        }
    }

    for (unsigned i = 0; i < 4; ++i)
    {
        if (p.extra > b->peak[i].extra)
        {
            for (unsigned j = 3; j > i; --j)
            {
                b->peak[j] = b->peak[j - 1];
            }
            b->peak[i] = p;
            break;
        }
    }
}
