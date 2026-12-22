/* Runtime-only, fixed256B. No new ISR work, locks, heap or VM pointers. */
#if defined(SBB_DIAG_R2_CRITICAL_WINDOW_TRACE) && SBB_DIAG_R2_CRITICAL_WINDOW_TRACE
#include <string.h>
static HalCriticalWindowSample critical_current;
static struct {
    uint32_t serial,phase,phase_at,fragment_at,fragment_pt;
    uint32_t syscall_at,syscall_meta,syscall_pc;
} critical_live;
volatile HalCriticalWindowTrace sbb_critical_window_trace;
_Static_assert(sizeof(HalCriticalWindowSample)==104,"window record layout");
_Static_assert(sizeof(critical_current)+sizeof(critical_live)+sizeof(sbb_critical_window_trace)<=256,"window256B budget");
static uint8_t critical_active(void){return (critical_current.flags&1u)!=0;}
static void critical_increment(volatile uint32_t *value){if(*value!=UINT32_MAX)++*value;}
static void critical_invalid(void)
{critical_current.flags|=16u;critical_increment(&sbb_critical_window_trace.invalid);}
static uint32_t critical_add(uint32_t a,uint32_t b)
{if(b>UINT32_MAX-a){critical_current.flags|=8u;return UINT32_MAX;}return a+b;}
static void critical_count(uint8_t syscall)
{
    uint32_t shift=syscall?16:0,count=(critical_current.counts>>shift)&65535u;
    if(count==65535u)critical_current.flags|=8u;
    else critical_current.counts+=UINT32_C(1)<<shift;
}
static uint32_t critical_clip(uint32_t begin,uint32_t end,uint32_t *clipped)
{
    if(end-begin>=UINT32_C(0x80000000)){critical_invalid();return 0;}
    if((int32_t)(end-critical_current.deadline_us)<=0)return 0;
    if((int32_t)(begin-critical_current.deadline_us)<0)begin=critical_current.deadline_us;
    *clipped=begin;return end-begin;
}
#include "publish_cost_trace.inc"
#include "row_lock_trace.inc"
static void critical_phase_flush(uint32_t now)
{
    uint32_t begin=0,span=critical_clip(critical_live.phase_at,now,&begin);
    if(span) {
        if(critical_live.phase>=14)critical_invalid();
        else {
            uint32_t total=(uint32_t)critical_current.phase_us[critical_live.phase]+span;
            if(total>65535u){total=65535u;critical_current.flags|=8u;}
            critical_current.phase_us[critical_live.phase]=(uint16_t)total;
        }
    }
    critical_live.phase_at=now;
}
static void critical_phase(uint32_t phase)
{
    if(critical_active())critical_phase_flush((uint32_t)hal_time_us());
    critical_live.phase=phase;
}
static void critical_cancel(void)
{
    if(critical_active())critical_increment(&sbb_critical_window_trace.canceled);
#if defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE
    row_trace_cancel(critical_active());
#endif
    critical_current.flags&=~1u;
#if defined(SBB_DIAG_R2_PUBLISH_COST_TRACE) && SBB_DIAG_R2_PUBLISH_COST_TRACE
    publish_cost_cancel();
#endif
}
void hal_critical_window_program(uint32_t epoch)
{
    if(sbb_critical_window_trace.current_epoch!=epoch)critical_cancel();
    sbb_critical_window_trace.current_epoch=epoch;
#if defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE
    sbb_row_lock_trace.current_epoch=epoch;
#endif
#if defined(SBB_DIAG_R2_PUBLISH_COST_TRACE) && SBB_DIAG_R2_PUBLISH_COST_TRACE
    sbb_publish_cost_trace.current_epoch=epoch;
#endif
}
static void critical_reset(void)
{
    uint32_t serial=critical_live.serial,epoch=sbb_critical_window_trace.current_epoch;
    memset(&critical_current,0,sizeof critical_current);memset(&critical_live,0,sizeof critical_live);
    critical_live.serial=serial;
    /* Character copy avoids a large volatile structure temporary on the stack. */
    volatile unsigned char *p=(volatile unsigned char *)&sbb_critical_window_trace;
    for(unsigned i=0;i<sizeof sbb_critical_window_trace;++i)p[i]=0;
    sbb_critical_window_trace.version=1;sbb_critical_window_trace.current_epoch=epoch;
#if defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE
    row_trace_reset(epoch);
#endif
#if defined(SBB_DIAG_R2_PUBLISH_COST_TRACE) && SBB_DIAG_R2_PUBLISH_COST_TRACE
    publish_cost_reset(epoch);
#endif
}
static void critical_wait(uint32_t due,uint32_t now)
{
    if(critical_active()){critical_invalid();critical_cancel();}
    memset(&critical_current,0,sizeof critical_current);
    if(!++critical_live.serial)++critical_live.serial;
    critical_current.id=critical_live.serial;
    critical_current.program_epoch=sbb_critical_window_trace.current_epoch;
    critical_current.deadline_us=due;critical_current.flags=1;
    critical_live.phase_at=now;
#if defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE
    row_trace_wait();
#endif
#if defined(SBB_DIAG_R2_PUBLISH_COST_TRACE) && SBB_DIAG_R2_PUBLISH_COST_TRACE
    publish_cost_wait();
#endif
}
static void critical_armed(uint32_t now)
{if(critical_active()){critical_current.armed_us=now;critical_current.flags|=4u;}}
static void critical_ready(uint32_t now)
{if(critical_active()){critical_current.ready_us=now;critical_current.flags|=2u;}}
void hal_critical_window_fragment_begin(uint8_t pt,uint64_t start)
{
    if(critical_live.fragment_pt&&critical_active())critical_invalid();
    critical_live.fragment_at=(uint32_t)start;critical_live.fragment_pt=(uint32_t)pt+1u;
}
static void critical_fragment_account(uint32_t end)
{
    if(!critical_active()||!critical_live.fragment_pt||critical_live.fragment_pt==1u)return;
    uint32_t begin=0,span=critical_clip(critical_live.fragment_at,end,&begin);
    if(!span)return;
    critical_current.other_vm_us=critical_add(critical_current.other_vm_us,span);critical_count(0);
    if(span>critical_current.fragment_max_us){
        critical_current.fragment_max_us=span;critical_current.fragment_pt=critical_live.fragment_pt-1u;
        critical_current.fragment_begin_us=begin;
    }
}
void hal_critical_window_fragment_end(uint64_t end)
{critical_fragment_account((uint32_t)end);critical_live.fragment_pt=0;}
static void critical_syscall_begin(uint8_t pt,uint32_t pc,uint16_t service)
{
    if(critical_live.syscall_meta&&critical_active())critical_invalid();
    critical_live.syscall_at=(uint32_t)hal_time_us();critical_live.syscall_pc=pc;
    critical_live.syscall_meta=((uint32_t)pt+1u)<<16|service;
#if defined(SBB_DIAG_R2_PUBLISH_COST_TRACE) && SBB_DIAG_R2_PUBLISH_COST_TRACE
    publish_cost_begin(pt,pc,service,critical_live.syscall_at);
#endif
}
static void critical_syscall_account(uint32_t end)
{
    if(!critical_active()||!critical_live.syscall_meta)return;
    uint32_t begin=0,span=critical_clip(critical_live.syscall_at,end,&begin);
    if(!span)return;
    uint32_t post=0;
    if((critical_current.flags&2u)&&(int32_t)(end-critical_current.ready_us)>0) {
        uint32_t after=(int32_t)(begin-critical_current.ready_us)<0?critical_current.ready_us:begin;
        post=end-after;
    }
    critical_current.syscall_pre_us=critical_add(critical_current.syscall_pre_us,span-post);
    critical_current.syscall_post_us=critical_add(critical_current.syscall_post_us,post);critical_count(1);
    if(span>critical_current.syscall_max_us){
        critical_current.syscall_max_us=span;critical_current.syscall_meta=critical_live.syscall_meta;
        critical_current.syscall_pc=critical_live.syscall_pc;
        critical_current.syscall_begin_us=begin;critical_current.syscall_end_us=end;
    }
}
static void critical_syscall_end(void)
{
    if(critical_live.syscall_meta){
        uint32_t now=(uint32_t)hal_time_us();critical_syscall_account(now);
#if defined(SBB_DIAG_R2_PUBLISH_COST_TRACE) && SBB_DIAG_R2_PUBLISH_COST_TRACE
        publish_cost_end(now);
#endif
    }
    critical_live.syscall_meta=0;
}
static void critical_finish(uint32_t now)
{
    if(!critical_active())return;
    if(!(critical_current.flags&2u)||now-critical_current.deadline_us>=UINT32_C(0x80000000)) {
        critical_invalid();critical_cancel();return;
    }
    critical_phase_flush(now);
    /* Covers a fragment crossing first PT0 execution without double counting
     * its later end. In practice the live fragment is PT0 and is excluded. */
    critical_fragment_account(now);critical_syscall_account(now);
    critical_current.resume_us=now;
#if defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE
    row_trace_finish(now);
#endif
    if(!sbb_critical_window_trace.worst.id||
       sbb_critical_window_trace.worst.program_epoch!=critical_current.program_epoch||
       now-critical_current.deadline_us>sbb_critical_window_trace.worst.resume_us-sbb_critical_window_trace.worst.deadline_us) {
#if defined(SBB_DIAG_R2_PUBLISH_COST_TRACE) && SBB_DIAG_R2_PUBLISH_COST_TRACE
        publish_cost_record();
#endif
        const unsigned char *a=(const unsigned char *)&critical_current;
        volatile unsigned char *b=(volatile unsigned char *)&sbb_critical_window_trace.worst;
        for(unsigned i=0;i<sizeof critical_current;++i)b[i]=a[i];
    }
    critical_current.flags&=~1u;
}
#endif
