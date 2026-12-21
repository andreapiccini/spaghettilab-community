/* Runtime-owned supplement to critical_window_trace.inc. No ISR hooks. */
#if defined(SBB_DIAG_R2_PUBLISH_COST_TRACE) && SBB_DIAG_R2_PUBLISH_COST_TRACE
static HalPublishCostSample publish_current,publish_max;
static struct {uint32_t at,phase,depth,active;} publish_live;
volatile HalPublishCostTrace sbb_publish_cost_trace;
_Static_assert(sizeof(HalPublishCostSample)==44,"publish sample layout");
_Static_assert(sizeof(publish_current)+sizeof(publish_max)+sizeof(publish_live)+sizeof(sbb_publish_cost_trace)<=192,"publish192B budget");
static void publish_bad(void)
{publish_current.flags|=8u;critical_increment(&sbb_publish_cost_trace.invalid);}
static uint32_t publish_clip(uint32_t begin,uint32_t end,uint32_t *clipped)
{
    if(end-begin>=UINT32_C(0x80000000)){publish_bad();return 0;}
    if((int32_t)(end-critical_current.deadline_us)<=0)return 0;
    if((int32_t)(begin-critical_current.deadline_us)<0)begin=critical_current.deadline_us;
    *clipped=begin;return end-begin;
}
static void publish_flush(uint32_t now)
{
    uint32_t begin=0,span=publish_clip(publish_live.at,now,&begin);
    if(span){
        if(publish_live.phase>=7)publish_bad();
        else {
            uint32_t total=(uint32_t)publish_current.phase_us[publish_live.phase]+span;
            if(total>65535u){total=65535u;publish_current.flags|=4u;}
            publish_current.phase_us[publish_live.phase]=(uint16_t)total;
        }
    }
    publish_live.at=now;
}
void hal_publish_trace_phase(uint8_t phase)
{
    /* Task identity is tested BEFORE accessing Runtime-owned state. A worker
     * may publish concurrently even while this VM syscall is being observed. */
    if(!hal_runtime_trace_owner())return;
    if(!publish_live.active||publish_live.depth!=1)return;
    publish_flush((uint32_t)hal_time_us());publish_live.phase=phase;
}
void hal_publish_trace_bus_begin(void)
{
    if(!hal_runtime_trace_owner())return;
    if(!publish_live.active)return;
    if(publish_live.depth==UINT32_MAX){publish_bad();return;}
    if(++publish_live.depth==1)hal_publish_trace_phase(1);
    else publish_current.flags|=2u; /* Included in the outer callback, not restarted. */
}
void hal_publish_trace_bus_end(void)
{
    if(!hal_runtime_trace_owner())return;
    if(!publish_live.active)return;
    if(!publish_live.depth){publish_bad();return;}
    if(publish_live.depth==1)hal_publish_trace_phase(6);
    --publish_live.depth;
}
static void publish_cost_cancel(void)
{
    if(publish_live.active||publish_max.wait_id)critical_increment(&sbb_publish_cost_trace.canceled);
    memset(&publish_current,0,sizeof publish_current);memset(&publish_max,0,sizeof publish_max);
    memset(&publish_live,0,sizeof publish_live);
}
static void publish_cost_reset(uint32_t epoch)
{
    memset(&publish_current,0,sizeof publish_current);memset(&publish_max,0,sizeof publish_max);
    memset(&publish_live,0,sizeof publish_live);
    volatile unsigned char *p=(volatile unsigned char *)&sbb_publish_cost_trace;
    for(unsigned i=0;i<sizeof sbb_publish_cost_trace;++i)p[i]=0;
    sbb_publish_cost_trace.version=1;sbb_publish_cost_trace.current_epoch=epoch;
}
static void publish_cost_wait(void)
{
    if(publish_live.active){publish_bad();publish_cost_cancel();}
    memset(&publish_max,0,sizeof publish_max);
}
static void publish_cost_begin(uint8_t pt,uint32_t pc,uint16_t service,uint32_t now)
{
    if(!hal_runtime_trace_owner())return;
    if(!critical_active()||service!=0x0400u)return;
    if(publish_live.active){publish_bad();publish_cost_cancel();return;}
    memset(&publish_current,0,sizeof publish_current);
    publish_current.wait_id=critical_current.id;publish_current.program_epoch=critical_current.program_epoch;
    publish_current.context_meta=((uint32_t)pt+1u)<<16|service;publish_current.vm_pc=pc;
    publish_current.begin_us=now;
    publish_live.at=now;publish_live.phase=publish_live.depth=0;publish_live.active=1;
}
static void publish_cost_end(uint32_t now)
{
    if(!publish_live.active)return;
    publish_flush(now);if(publish_live.depth)publish_bad();
    uint32_t begin=0,span=publish_clip(publish_current.begin_us,now,&begin);
    publish_live.active=0;publish_live.depth=0;
    if(!span)return;
    publish_current.begin_us=begin;publish_current.end_us=now;publish_current.flags|=1u;
    if(!publish_max.wait_id||span>publish_max.end_us-publish_max.begin_us)publish_max=publish_current;
}
static void publish_cost_record(void)
{
    if(publish_live.active){publish_bad();publish_live.active=0;}
    if(!publish_max.wait_id){
        /* An absent publish is still explicitly joined to the selected window. */
        publish_max.wait_id=critical_current.id;publish_max.program_epoch=critical_current.program_epoch;
    }
    const unsigned char *a=(const unsigned char *)&publish_max;
    volatile unsigned char *b=(volatile unsigned char *)&sbb_publish_cost_trace.worst;
    for(unsigned i=0;i<sizeof publish_max;++i)b[i]=a[i];
}
#endif
