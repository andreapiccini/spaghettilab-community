/* One watched mutex. Holders publish only while owning it, before Give.
 * Runtime readers use one sequenced snapshot; no retry/spin or ISR work. */
#if defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE
#include <stdatomic.h>
enum {RO_GEN,RO_ACTIVE,RO_META,RO_PC,RO_BEGIN,RO_RELEASE_GEN,RO_RELEASE_META,
      RO_RELEASE_PC,RO_RELEASE_BEGIN,RO_RELEASE_AT,RO_FIELDS};
static struct {atomic_uint sequence,value[RO_FIELDS];} row_owner;
static atomic_uintptr_t row_watched;
static HalRowLockWaitSample row_pending,row_candidate;
static uint32_t row_pending_generation,row_pending_active;
volatile HalRowLockTrace sbb_row_lock_trace;
#ifdef ESP_PLATFORM
#define ROW_TRACE_PLATFORM_BYTES (CONTEXT_COUNT*sizeof(uintptr_t))
#elif defined(SBB_SIM_THREADS) && SBB_SIM_THREADS
#define ROW_TRACE_PLATFORM_BYTES (sizeof(uintptr_t)+sizeof(uint8_t))
#else
#define ROW_TRACE_PLATFORM_BYTES (sizeof(int)+sizeof(uint8_t))
#endif
_Static_assert(sizeof(HalRowLockWaitSample)==52,"row witness layout");
_Static_assert(sizeof(row_owner)+sizeof(row_watched)+sizeof(row_pending)+sizeof(row_candidate)+
 sizeof(row_pending_generation)+sizeof(row_pending_active)+sizeof(sbb_row_lock_trace)+
 ROW_TRACE_PLATFORM_BYTES<=256,"row observer256B incl platform identity");
typedef struct {uint32_t value[RO_FIELDS];} RowOwnerSnapshot;
static uint8_t row_snapshot(RowOwnerSnapshot *out)
{
 uint32_t a=atomic_load(&row_owner.sequence);if(a&1u)return 0;
 for(unsigned i=0;i<RO_FIELDS;++i)out->value[i]=atomic_load(&row_owner.value[i]);
 return a==atomic_load(&row_owner.sequence);
}
static uint8_t row_is_watched(HalLock *lock)
{uintptr_t p=atomic_load_explicit(&row_watched,memory_order_acquire);return p&&p==(uintptr_t)lock;}
ErrorCode hal_row_lock_trace_watch(HalLock *lock)
{
 if(!lock)return HAL_INVALID_PARAM;
 uintptr_t empty=0;
 if(atomic_compare_exchange_strong(&row_watched,&empty,(uintptr_t)lock)||empty==(uintptr_t)lock)return ERR_OK;
 return HAL_BUSY; /* Immutable until a quiescent platform reset. */
}
static void row_invalid(void){critical_increment(&sbb_row_lock_trace.invalid);}
static uint32_t row_overlap(const HalRowLockWaitSample *p)
{
 if(p->wait_end_us-p->wait_begin_us>=UINT32_C(0x80000000))return 0;
 if((int32_t)(p->wait_end_us-p->deadline_us)<=0)return 0;
 uint32_t start=(int32_t)(p->wait_begin_us-p->deadline_us)<0?p->deadline_us:p->wait_begin_us;
 return p->wait_end_us-start;
}
void hal_row_lock_trace_take_begin(HalLock *lock,uint32_t pc)
{
 if(!row_is_watched(lock)||!hal_runtime_trace_owner())return;
 if(!critical_active())return;
 if(row_pending_active)row_invalid();
 memset(&row_pending,0,sizeof row_pending);row_pending_active=1;
 row_pending.wait_begin_us=(uint32_t)hal_time_us();row_pending.waiter_pc=pc;
 row_pending.wait_id=critical_current.id;row_pending.program_epoch=critical_current.program_epoch;
 row_pending.deadline_us=critical_current.deadline_us;
 RowOwnerSnapshot before;
 if(row_snapshot(&before)&&before.value[RO_ACTIVE]){
  row_pending.flags=2u;row_pending_generation=before.value[RO_GEN];
  row_pending.holder_meta=before.value[RO_META];row_pending.holder_pc=before.value[RO_PC];
  row_pending.holder_begin_us=before.value[RO_BEGIN];
 }else {row_pending.flags=8u;row_pending_generation=0;}
}
void hal_row_lock_trace_take_end(HalLock *lock,uint32_t pc,uint8_t acquired)
{
 if(!row_is_watched(lock))return;
 uint8_t runtime_owner=hal_runtime_trace_owner();
 if(!acquired){if(runtime_owner&&row_pending_active){row_invalid();row_pending_active=0;}return;}
 uint32_t now=(uint32_t)hal_time_us();RowOwnerSnapshot before;
 uint8_t coherent=row_snapshot(&before);
 if(runtime_owner&&row_pending_active){
  row_pending_active=0;row_pending.wait_end_us=now;
  if(critical_active()&&row_pending.wait_id==critical_current.id&&row_pending.program_epoch==critical_current.program_epoch){
   if(coherent&&(row_pending.flags&2u)&&!before.value[RO_ACTIVE]&&
      before.value[RO_GEN]==row_pending_generation&&before.value[RO_RELEASE_GEN]==row_pending_generation&&
      before.value[RO_RELEASE_META]==row_pending.holder_meta&&before.value[RO_RELEASE_PC]==row_pending.holder_pc&&
      before.value[RO_RELEASE_BEGIN]==row_pending.holder_begin_us&&
      (int32_t)(before.value[RO_RELEASE_AT]-row_pending.wait_begin_us)>=0&&
      (int32_t)(now-before.value[RO_RELEASE_AT])>=0){
       row_pending.holder_release_us=before.value[RO_RELEASE_AT];row_pending.flags|=4u;
   }else row_pending.flags|=8u;
   if(now-row_pending.wait_begin_us>=UINT32_C(0x80000000)){row_pending.flags|=16u;row_invalid();}
   uint32_t span=row_overlap(&row_pending);
   if(span&&(!row_candidate.wait_id||span>row_overlap(&row_candidate)))row_candidate=row_pending;
  }
 }
 /* The actual mutex is owned now, so only this holder can publish. No CAS loop. */
 uint32_t seq=atomic_load(&row_owner.sequence)&~1u;
 atomic_store(&row_owner.sequence,seq+1u);
 uint32_t gen=atomic_load(&row_owner.value[RO_GEN])+1u;if(!gen)gen=1;
 atomic_store(&row_owner.value[RO_GEN],gen);atomic_store(&row_owner.value[RO_ACTIVE],1);
 atomic_store(&row_owner.value[RO_META],hal_row_lock_trace_context());
 atomic_store(&row_owner.value[RO_PC],pc);atomic_store(&row_owner.value[RO_BEGIN],now);
 atomic_store(&row_owner.sequence,seq+2u);
}
void hal_row_lock_trace_unlock(HalLock *lock)
{
 if(!row_is_watched(lock))return;
 uint32_t now=(uint32_t)hal_time_us(),seq=atomic_load(&row_owner.sequence)&~1u;
 atomic_store(&row_owner.sequence,seq+1u);
 if(atomic_load(&row_owner.value[RO_ACTIVE])){
  atomic_store(&row_owner.value[RO_RELEASE_GEN],atomic_load(&row_owner.value[RO_GEN]));
  atomic_store(&row_owner.value[RO_RELEASE_META],atomic_load(&row_owner.value[RO_META]));
  atomic_store(&row_owner.value[RO_RELEASE_PC],atomic_load(&row_owner.value[RO_PC]));
  atomic_store(&row_owner.value[RO_RELEASE_BEGIN],atomic_load(&row_owner.value[RO_BEGIN]));
  atomic_store(&row_owner.value[RO_RELEASE_AT],now);
 }
 atomic_store(&row_owner.value[RO_ACTIVE],0);atomic_store(&row_owner.sequence,seq+2u);
 /* The backend calls xSemaphoreGive/pthread_mutex_unlock only AFTER this returns. */
}
static void row_trace_reset(uint32_t epoch)
{
 memset(&row_pending,0,sizeof row_pending);memset(&row_candidate,0,sizeof row_candidate);
 row_pending_generation=row_pending_active=0;
 volatile unsigned char *p=(volatile unsigned char *)&sbb_row_lock_trace;
 for(unsigned i=0;i<sizeof sbb_row_lock_trace;++i)p[i]=0;
 sbb_row_lock_trace.version=1;sbb_row_lock_trace.current_epoch=epoch;
 /* No reset of shared owner data while another core may hold the mutex. */
}
#ifndef ESP_PLATFORM
static void row_trace_platform_reset(void)
{
 atomic_store(&row_watched,0);atomic_store(&row_owner.sequence,0);
 for(unsigned i=0;i<RO_FIELDS;++i)atomic_store(&row_owner.value[i],0);
 row_trace_reset(0); /* Native caller has already joined every task/engine. */
}
#endif
static void row_trace_cancel(uint8_t active)
{
 if(active&&(row_pending_active||row_candidate.wait_id))critical_increment(&sbb_row_lock_trace.canceled);
 row_pending_active=0;memset(&row_candidate,0,sizeof row_candidate);
}
static void row_trace_wait(void)
{
 if(row_pending_active){row_invalid();row_pending_active=0;}
 memset(&row_candidate,0,sizeof row_candidate);
}
static void row_trace_finish(uint32_t now)
{
 if(row_pending_active){row_invalid();row_pending_active=0;}
 if(!row_candidate.wait_id)return;
 if(row_candidate.wait_id!=critical_current.id||row_candidate.program_epoch!=critical_current.program_epoch){row_invalid();memset(&row_candidate,0,sizeof row_candidate);return;}
 row_candidate.ready_us=critical_current.ready_us;row_candidate.resume_us=now;row_candidate.flags|=1u;
 uint32_t previous_span=0;
 if(sbb_row_lock_trace.worst.wait_id){
  uint32_t begin=sbb_row_lock_trace.worst.wait_begin_us,deadline=sbb_row_lock_trace.worst.deadline_us;
  if((int32_t)(begin-deadline)<0)begin=deadline;
  previous_span=sbb_row_lock_trace.worst.wait_end_us-begin;
 }
 if(!sbb_row_lock_trace.worst.wait_id||sbb_row_lock_trace.worst.program_epoch!=row_candidate.program_epoch||row_overlap(&row_candidate)>previous_span){
  const unsigned char *a=(const unsigned char *)&row_candidate;
  volatile unsigned char *b=(volatile unsigned char *)&sbb_row_lock_trace.worst;
  for(unsigned i=0;i<sizeof row_candidate;++i)b[i]=a[i];
 }
 memset(&row_candidate,0,sizeof row_candidate);
}
#endif
