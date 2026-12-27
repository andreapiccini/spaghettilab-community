/* SDK-only diagnostic. Runtime and its IRQ are both pinned to core1. */
#include <string.h>

typedef struct
{
    uint32_t version;
    uint32_t seen;
    uint32_t unmatched;
    uint32_t early;
    uint32_t maximum;
    uint32_t peakDue;
    uint32_t peakIrq;
    uint32_t peakReady;
    uint32_t peakValue;
    uint32_t peakPhase;
    uint32_t phase;
    uint32_t irqDue;
    uint32_t irqTime;
    uint32_t irq_phase;
    uint32_t readyDue;
    uint32_t readyTime;
    uint32_t readyIrq;
    uint32_t readyPhase;
    uint32_t haveReady;
#if defined(SBB_DIAG_MINI_PREFIX) && SBB_DIAG_MINI_PREFIX
    uint32_t peakStages[5];
#endif
} TimerMiniTrace;

volatile TimerMiniTrace sbb_timer_mini;
volatile uint32_t hal_timer_mini_current_phase;
#if defined(SBB_DIAG_MINI_PREFIX) && SBB_DIAG_MINI_PREFIX
volatile uint32_t sbb_timer_mini_stages[5];
_Static_assert(sizeof(TimerMiniTrace) + sizeof(sbb_timer_mini_stages) +
                       sizeof(hal_timer_mini_current_phase) <=
                   128,
               "bounded prefix trace");
#endif
_Static_assert(sizeof(TimerMiniTrace) <= 128, "bounded diagnostic storage");

void hal_timer_mini_reset(void)
{
    /* Load owns VM state; the retired program timer has already been canceled. */
    memset((void *)&sbb_timer_mini, 0, sizeof sbb_timer_mini);
#if defined(SBB_DIAG_MINI_TASK) && SBB_DIAG_MINI_TASK
    sbb_timer_mini.version = 3; /* phase slots contain interrupted task + woken. */
#elif defined(SBB_DIAG_MINI_IRQ_EXIT) && SBB_DIAG_MINI_IRQ_EXIT
    sbb_timer_mini.version = 2; /* phase slots contain IRQ exit time in v2. */
#else
    sbb_timer_mini.version = 1;
#endif
    hal_timer_mini_current_phase = 0;
#if defined(SBB_DIAG_MINI_PREFIX) && SBB_DIAG_MINI_PREFIX
    for (unsigned i = 0; i < 5; ++i)
    {
        sbb_timer_mini_stages[i] = 0;
    }
    sbb_timer_mini.version = 4;
#endif
}

void hal_timer_mini_ready(uint32_t due)
{
    sbb_timer_mini.readyDue = due;
    sbb_timer_mini.readyTime = (uint32_t)esp_timer_get_time();
    if (sbb_timer_mini.irqDue == due)
    {
        sbb_timer_mini.readyIrq = sbb_timer_mini.irqTime;
    }
    else
    {
        sbb_timer_mini.readyIrq = 0;
    }
    sbb_timer_mini.readyPhase = sbb_timer_mini.irq_phase;
    sbb_timer_mini.haveReady = 1;
}

void hal_timer_mini_value(uint32_t value)
{
    if (!sbb_timer_mini.haveReady)
    {
        return;
    }
    sbb_timer_mini.haveReady = 0;
    ++sbb_timer_mini.seen;
    if (!sbb_timer_mini.readyIrq)
    {
        ++sbb_timer_mini.unmatched;
    }
    int32_t extra = (int32_t)(value - sbb_timer_mini.readyDue);
    if (extra < 0)
    {
        ++sbb_timer_mini.early;
        return;
    }
    if ((uint32_t)extra <= sbb_timer_mini.maximum)
    {
        return;
    }
    sbb_timer_mini.maximum = (uint32_t)extra;
    sbb_timer_mini.peakDue = sbb_timer_mini.readyDue;
    sbb_timer_mini.peakIrq = sbb_timer_mini.readyIrq;
    sbb_timer_mini.peakReady = sbb_timer_mini.readyTime;
    sbb_timer_mini.peakValue = value;
    sbb_timer_mini.peakPhase = sbb_timer_mini.readyPhase;
#if defined(SBB_DIAG_MINI_PREFIX) && SBB_DIAG_MINI_PREFIX
    for (unsigned i = 0; i < 5; ++i)
    {
        sbb_timer_mini.peakStages[i] = sbb_timer_mini_stages[i];
    }
#endif
}
