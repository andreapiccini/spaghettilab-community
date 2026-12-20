/** DEC-VM-WAKE-LATENCY-DIAG: Runtime-owned observation, no work consumption. */
#if defined(SBB_DIAG_VM_TIMING) && SBB_DIAG_VM_TIMING
#include <string.h>
#include "vm_timing_probe.h"
#include "scheduler.h"
#include "interpreter.h"
#include "diagnostics.h"
#include "system_tables.h"
#include "hal_platform_services.h"
#include "error_codes.h"
typedef struct {
    uint32_t current[8], best[8]; /* six instants, deadline, queue metadata */
    uint64_t reported;
    uint32_t sequence,epoch;
    uint8_t enabled,stage,best_valid,missed;
} VmTimingProbe;
static VmTimingProbe probe;
_Static_assert(sizeof probe+sizeof(SchedulerTimingObserver)<=96,"diagnostic total static budget");
static void observe(uint8_t stage,uint8_t valid,uint32_t epoch,uint64_t due,uint64_t at)
{
    if(!probe.enabled)return;
    if(!valid || epoch!=probe.epoch) {
        if(epoch!=probe.epoch || stage!=0)probe.missed=1;
        probe.stage=0;return;
    }
    if(probe.stage!=(uint8_t)(stage+3)) {probe.missed=1;probe.stage=0;return;}
    probe.current[stage+3]=(uint32_t)at;
    if(stage==0)probe.current[6]=(uint32_t)due;
    ++probe.stage;
    if(stage!=2)return;
    const int32_t late=(int32_t)(probe.current[4]-probe.current[6]);
    uint8_t coherent=late>=0;
    for(unsigned i=1;i<6;i++)if((int32_t)(probe.current[i]-probe.current[i-1])<0)coherent=0;
    if(!coherent)probe.missed=1;
    else if(!probe.best_valid || late>(int32_t)(probe.best[4]-probe.best[6])) {
        memcpy(probe.best,probe.current,sizeof probe.best);probe.best_valid=1;
    }
    probe.stage=0;
}
void vm_timing_probe_init(void)
{
    memset(&probe,0,sizeof probe);scheduler_set_timing_observer(observe);
}
void vm_timing_probe_wait(uint32_t requested)
{
    LogLevel level;uint8_t enabled=diagnostics_profile_level(LOG_SOURCE_SCHEDULER,&level)==ERR_OK && level>=LOG_INFO;
    const uint64_t now=hal_time_us();
    if(enabled!=probe.enabled) {
        /* A level transition defines a new observation segment. */
        memset(&probe,0,sizeof probe);probe.enabled=enabled;probe.reported=now;
    }
    if(!enabled)return;
    probe.epoch=interpreter_program_epoch();probe.current[0]=(uint32_t)now;
    probe.current[7]=(requested<=4095?requested:4095)<<2;
    probe.stage=1;
    if(requested>4095)probe.missed=1;
}
void vm_timing_probe_return(ErrorCode result)
{
    if(!probe.enabled)return;
    if(probe.stage!=1){probe.missed=1;probe.stage=0;return;}
    probe.current[1]=(uint32_t)hal_time_us();
    probe.current[7]|=result==HAL_TIMEOUT?0:result==ERR_OK?1:2;
    if(result!=HAL_TIMEOUT && result!=ERR_OK)probe.missed=1;
    probe.stage=2;
}
void vm_timing_probe_scheduler(void)
{
    if(!probe.enabled)return;
    if(probe.stage!=2){probe.missed=1;probe.stage=0;return;}
    probe.current[2]=(uint32_t)hal_time_us();probe.stage=3;
}
void vm_timing_probe_end(void)
{
    if(!probe.enabled)return;
    const uint64_t now=hal_time_us();
    if(now-probe.reported<1000000u)return;
    probe.sequence=(probe.sequence+1u)&0x1ffffu;
    const uint32_t metadata=(probe.sequence<<15)|(probe.best_valid?probe.best[7]:3u)|
        ((probe.missed || !probe.best_valid)?UINT32_C(1)<<14:0);
    diagnostics_log(LOG_INFO,LOG_SOURCE_SCHEDULER,LOG_MSG_VM_WAKE_HEADER,(int32_t)metadata,(int32_t)probe.best[6]);
    diagnostics_log(LOG_INFO,LOG_SOURCE_SCHEDULER,LOG_MSG_VM_WAKE_QUEUE,(int32_t)probe.best[0],(int32_t)probe.best[1]);
    diagnostics_log(LOG_INFO,LOG_SOURCE_SCHEDULER,LOG_MSG_VM_WAKE_SCHEDULER,(int32_t)probe.best[2],(int32_t)probe.best[3]);
    diagnostics_log(LOG_INFO,LOG_SOURCE_SCHEDULER,LOG_MSG_VM_WAKE_TURN,(int32_t)probe.best[4],(int32_t)probe.best[5]);
    probe.reported=now;probe.best_valid=probe.missed=0;
}
#endif
