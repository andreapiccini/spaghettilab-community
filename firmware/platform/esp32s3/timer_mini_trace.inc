/* SDK-only diagnostic. Runtime and its IRQ are both pinned to core1. */
#include <string.h>
typedef struct {
    uint32_t version,seen,unmatched,early,maximum;
    uint32_t peak_due,peak_irq,peak_ready,peak_value,peak_phase;
    uint32_t phase,irq_due,irq_time,irq_phase;
    uint32_t ready_due,ready_time,ready_irq,ready_phase,have_ready;
#if defined(SBB_DIAG_MINI_PREFIX) && SBB_DIAG_MINI_PREFIX
    uint32_t peak_stages[5];
#endif
} TimerMiniTrace;
volatile TimerMiniTrace sbb_timer_mini;
volatile uint32_t hal_timer_mini_current_phase;
#if defined(SBB_DIAG_MINI_PREFIX) && SBB_DIAG_MINI_PREFIX
volatile uint32_t sbb_timer_mini_stages[5];
_Static_assert(sizeof(TimerMiniTrace)+sizeof(sbb_timer_mini_stages)+sizeof(hal_timer_mini_current_phase)<=128,"bounded prefix trace");
#endif
_Static_assert(sizeof(TimerMiniTrace)<=128,"bounded diagnostic storage");
void hal_timer_mini_reset(void)
{
    /* Load owns VM state; the retired program timer has already been canceled. */
    memset((void *)&sbb_timer_mini,0,sizeof sbb_timer_mini);
#if defined(SBB_DIAG_MINI_TASK) && SBB_DIAG_MINI_TASK
    sbb_timer_mini.version=3; /* phase slots contain interrupted task + woken. */
#elif defined(SBB_DIAG_MINI_IRQ_EXIT) && SBB_DIAG_MINI_IRQ_EXIT
    sbb_timer_mini.version=2; /* phase slots contain IRQ exit time in v2. */
#else
    sbb_timer_mini.version=1;
#endif
    hal_timer_mini_current_phase=0;
#if defined(SBB_DIAG_MINI_PREFIX) && SBB_DIAG_MINI_PREFIX
    for(unsigned i=0;i<5;++i)sbb_timer_mini_stages[i]=0;
    sbb_timer_mini.version=4;
#endif
}
void hal_timer_mini_ready(uint32_t due)
{
    sbb_timer_mini.ready_due=due;
    sbb_timer_mini.ready_time=(uint32_t)esp_timer_get_time();
    sbb_timer_mini.ready_irq=sbb_timer_mini.irq_due==due?sbb_timer_mini.irq_time:0;
    sbb_timer_mini.ready_phase=sbb_timer_mini.irq_phase;
    sbb_timer_mini.have_ready=1;
}
void hal_timer_mini_value(uint32_t value)
{
    if(!sbb_timer_mini.have_ready)return;
    sbb_timer_mini.have_ready=0;
    ++sbb_timer_mini.seen;
    if(!sbb_timer_mini.ready_irq)++sbb_timer_mini.unmatched;
    int32_t extra=(int32_t)(value-sbb_timer_mini.ready_due);
    if(extra<0){++sbb_timer_mini.early;return;}
    if((uint32_t)extra<=sbb_timer_mini.maximum)return;
    sbb_timer_mini.maximum=(uint32_t)extra;
    sbb_timer_mini.peak_due=sbb_timer_mini.ready_due;
    sbb_timer_mini.peak_irq=sbb_timer_mini.ready_irq;
    sbb_timer_mini.peak_ready=sbb_timer_mini.ready_time;
    sbb_timer_mini.peak_value=value;
    sbb_timer_mini.peak_phase=sbb_timer_mini.ready_phase;
#if defined(SBB_DIAG_MINI_PREFIX) && SBB_DIAG_MINI_PREFIX
    for(unsigned i=0;i<5;++i)sbb_timer_mini.peak_stages[i]=sbb_timer_mini_stages[i];
#endif
}
