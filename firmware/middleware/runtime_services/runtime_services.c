#include "runtime_services.h"
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
#include <stdatomic.h>
#include <string.h>
#include "error_codes.h"
#include "health_supervisor.h"
#include "hal_system.h"
/* Descriptor channels retain32jobs; two private telemetry buffers are enough
 * because telemetry is coalescible, not an IO capacity limit. No VM pointers. */
typedef struct {uint32_t epoch,sequence,kind,slot;} Descriptor;
typedef struct {RuntimeStatusInput input;RuntimeStatusOutput output;} StatusSlot;
volatile uint32_t sbb_runtime_service_queue_heap_bytes;
static StatusSlot status_slot[2];
static RuntimeStatusInput last_status;
static HalQueue *requests,*completions,*runtime_queue;
static atomic_uint generation,worker_started;
static uint32_t sequence,last_epoch;
static uint8_t used,last_valid,ready;
/* Only the worker accesses this pending reply; a full queue never frees it. */
static Descriptor pending;
static uint8_t pending_valid;
_Static_assert(sizeof(Descriptor)==16,"bounded descriptor layout");
ErrorCode runtime_services_init(HalQueue *runtime)
{
    if(!runtime)return HAL_INVALID_PARAM;
    ready=used=last_valid=pending_valid=0;sequence=last_epoch=0;
    atomic_init(&generation,1);atomic_init(&worker_started,0);runtime_queue=runtime;
    memset(status_slot,0,sizeof status_slot);memset(&last_status,0,sizeof last_status);
    uint32_t before=0,after=0,psram=0;
    (void)hal_memory_free(&before,&psram);
    ErrorCode err=hal_queue_create(32,sizeof(Descriptor),&requests);
    if(err==ERR_OK)err=hal_queue_create(32,sizeof(Descriptor),&completions);
    (void)hal_memory_free(&after,&psram);
    sbb_runtime_service_queue_heap_bytes=before>after?before-after:0;
    ready=err==ERR_OK;return err;
}
uint32_t runtime_services_generation(void)
{return ready?atomic_load_explicit(&generation,memory_order_acquire):0;}
void runtime_services_invalidate(void)
{
    if(!ready)return;
    uint32_t next=atomic_load_explicit(&generation,memory_order_relaxed)+1u;
    if(!next)next=1;
    atomic_store_explicit(&generation,next,memory_order_release);last_valid=0;
}
ErrorCode runtime_services_status_submit(const RuntimeStatusInput *in)
{
    if(!ready)return HAL_NOT_SUPPORTED;
    if(!in||in->count>32)return SYS_INVALID_VALUE;
    uint32_t epoch=atomic_load_explicit(&generation,memory_order_acquire);
    if(last_valid&&last_epoch==epoch&&in->count==last_status.count&&in->alive_mask==last_status.alive_mask&&!memcmp(in->turn_max,last_status.turn_max,sizeof in->turn_max))return ERR_OK;
    unsigned slot;
    for(slot=0;slot<2;++slot)if(!(used&(1u<<slot)))break;
    if(slot==2)return HAL_BUSY; /* Runtime retries newest telemetry, no user error. */
    Descriptor request={epoch,sequence+1u,1,slot};
    status_slot[slot].input=*in;
    ErrorCode err=hal_queue_send(requests,&request);
    if(err!=ERR_OK)return err;
    used|=(uint8_t)(1u<<slot);sequence=request.sequence;
    last_status=*in;last_epoch=epoch;last_valid=1;return ERR_OK;
}
uint8_t runtime_services_status_take(RuntimeStatusOutput *out)
{
    if(!ready||!out)return 0;
    Descriptor reply;uint8_t have=0;
    for(unsigned n=0;n<32&&hal_queue_receive(completions,&reply,0)==ERR_OK;++n) {
        if(reply.kind!=1||reply.slot>=2||!(used&(1u<<reply.slot)))continue;
        RuntimeStatusOutput value=status_slot[reply.slot].output;
        used&=(uint8_t)~(1u<<reply.slot);
        if(reply.epoch!=atomic_load_explicit(&generation,memory_order_acquire))continue;
        if(value.epoch!=reply.epoch||value.sequence!=reply.sequence)continue;
        if(!have||(int32_t)(value.sequence-out->sequence)>0){*out=value;have=1;}
    }
    return have;
}
uint8_t runtime_services_worker_ready(void)
{return ready&&atomic_load_explicit(&worker_started,memory_order_acquire)!=0;}
ErrorCode runtime_services_admission(void)
{return !ready?HAL_NOT_SUPPORTED:runtime_services_worker_ready()?ERR_OK:HAL_BUSY;}
uint8_t runtime_services_worker_idle(void){return ready&&!used;}
void runtime_services_round(void)
{
    health_supervisor_service_heartbeat();
    if(ready&&!atomic_load_explicit(&worker_started,memory_order_relaxed)) {
        atomic_store_explicit(&worker_started,1,memory_order_release);
        const HalCompletion started={HAL_OPERATION_WAKE,ERR_OK,0};
        (void)hal_queue_send(runtime_queue,&started);
    }
    if(!ready){hal_context_cooperate();return;}
    if(!pending_valid) {
        if(hal_queue_receive(requests,&pending,20000)!=ERR_OK)return;
        pending_valid=1;
        if(pending.kind==1&&pending.slot<2) {
            StatusSlot *slot=&status_slot[pending.slot];
            RuntimeStatusOutput value={.epoch=pending.epoch,.sequence=pending.sequence,.alive_mask=slot->input.alive_mask};
            if(pending.epoch==atomic_load_explicit(&generation,memory_order_acquire)) {
                for(unsigned pt=0;pt<slot->input.count;++pt) {
                    if((value.alive_mask&(UINT32_C(1)<<pt))&&value.count<16)value.running[value.count++]=(uint8_t)pt;
                    if(slot->input.turn_max[pt]>value.slowest)value.slowest=slot->input.turn_max[pt];
                }
            }
            slot->output=value;
        }
    }
    if(hal_queue_send(completions,&pending)==ERR_OK) {
        pending_valid=0;
        const HalCompletion wake={HAL_OPERATION_WAKE,ERR_OK,0};
        (void)hal_queue_send(runtime_queue,&wake); /* Full already wakes Runtime. */
    } else hal_context_cooperate();
}
#endif
