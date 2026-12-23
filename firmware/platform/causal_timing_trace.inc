/* Bench-only, included once in each deadline backend. Runtime owns current
 * and totals; ISR publishes only atomic32 words. No allocation/lock/log in ISR. */
#if defined(SBB_DIAG_R2_CAUSAL_TIMING) && SBB_DIAG_R2_CAUSAL_TIMING
#include <stdatomic.h>
#include <limits.h>
#ifndef SBB_CAUSAL_IRAM
#define SBB_CAUSAL_IRAM
#endif
volatile HalCausalTiming sbb_causal_timing;
static atomic_uint causal_request,causal_enabled,causal_mode;
static uint32_t causal_bad_base;
static atomic_uint causal_arm_seq,causal_arm_lo,causal_arm_hi,causal_arm_due;
static atomic_uint causal_irq_seq,causal_irq_due,causal_irq_when,causal_irq_bad;
static struct {
 uint32_t active,due,entered,irq_before,ready,entry,phase,phase_at;
 uint32_t receive_before,receive_after,phase_us[14];
 uint32_t observed,checkpoint,drained,guarded;
} causal_current;
_Static_assert(sizeof(atomic_uint)==4 && _Alignof(atomic_uint)>=4,"Lock-free aligned32 diagnostic words");
_Static_assert(sizeof(HalCausalTiming)+sizeof(causal_current)+11u*sizeof(atomic_uint)<=1024,"causal observer1KiB budget");
static void causal_add(volatile uint32_t *to,uint32_t value)
{if(value>UINT32_MAX-*to){++sbb_causal_timing.invalid;return;}*to+=value;}
void hal_causal_registry_mode(uint8_t exclude)
{
#if !defined(SBB_DIAG_R2_CAUSAL_REGISTRY_ABLATION) || !SBB_DIAG_R2_CAUSAL_REGISTRY_ABLATION
 exclude=0; /* The observer by itself must remain functionally read-only. */
#endif
 atomic_store_explicit(&causal_mode,exclude!=0,memory_order_release);
}
uint8_t hal_causal_registry_excluded(void)
{
#if defined(SBB_DIAG_R2_CAUSAL_REGISTRY_ABLATION) && SBB_DIAG_R2_CAUSAL_REGISTRY_ABLATION
 return sbb_causal_timing.enabled && sbb_causal_timing.mode==1u;
#else
 return 0;
#endif
}
void hal_causal_request(uint8_t on)
{
 unsigned old=atomic_load_explicit(&causal_request,memory_order_relaxed),next;
 do {next=on?(old?old|1u:0u):((old&~1u)+2u);if(!on&&!next)next=2u;}
 while(!atomic_compare_exchange_weak_explicit(&causal_request,&old,next,memory_order_release,memory_order_relaxed));
}
void hal_causal_cancel(void)
{if(causal_current.active){++sbb_causal_timing.canceled;causal_current.active=0;}}
uint8_t hal_causal_poll(void)
{
 uint32_t request=atomic_load_explicit(&causal_request,memory_order_acquire);
 if(request==sbb_causal_timing.applied_request)return 0;
 atomic_store_explicit(&causal_enabled,0,memory_order_release);
 uint8_t report=sbb_causal_timing.enabled && !(request&1u);
 if(request&1u){
  volatile unsigned char *p=(volatile unsigned char *)&sbb_causal_timing;
  for(unsigned i=0;i<sizeof sbb_causal_timing;++i)p[i]=0;
  causal_bad_base=atomic_load_explicit(&causal_irq_bad,memory_order_acquire);
  causal_current.active=0;sbb_causal_timing.version=3;sbb_causal_timing.mode=atomic_load_explicit(&causal_mode,memory_order_acquire);sbb_causal_timing.min_us=UINT32_MAX;
 } else hal_causal_cancel();
 sbb_causal_timing.applied_request=request;sbb_causal_timing.enabled=request&1u;
 sbb_causal_timing.irq_rejected=atomic_load_explicit(&causal_irq_bad,memory_order_acquire)-causal_bad_base;
 atomic_store_explicit(&causal_enabled,request&1u,memory_order_release);return report;
}
static void causal_flush(uint32_t now)
{
 uint32_t begin=causal_current.phase_at;
 if(now-begin>=0x80000000u){++sbb_causal_timing.invalid;return;}
 if((int32_t)(now-causal_current.due)>0){
  if((int32_t)(begin-causal_current.due)<0)begin=causal_current.due;
  if(causal_current.phase<14)causal_current.phase_us[causal_current.phase]+=now-begin;
  else ++sbb_causal_timing.invalid;
 }
 causal_current.phase_at=now;
}
void hal_causal_phase(uint32_t phase)
{if(causal_current.active)causal_flush((uint32_t)hal_time_us());causal_current.phase=phase;}
void hal_causal_wait(uint64_t due)
{
 if(!sbb_causal_timing.enabled)return;
 hal_causal_cancel();uint32_t now=(uint32_t)hal_time_us();
 if((int32_t)((uint32_t)due-now)>2000 || (int32_t)((uint32_t)due-now)<-2000)return;
 causal_current.active=1;causal_current.due=(uint32_t)due;causal_current.entered=now;
 causal_current.irq_before=atomic_load_explicit(&causal_irq_seq,memory_order_acquire);
 causal_current.ready=causal_current.entry=0;
 causal_current.observed=causal_current.checkpoint=causal_current.drained=causal_current.guarded=0;causal_current.receive_before=causal_current.receive_after=0;
 causal_current.phase_at=now;for(unsigned i=0;i<14;++i)causal_current.phase_us[i]=0;
}
void hal_causal_observed(void)
{if(causal_current.active && !causal_current.ready && !causal_current.observed)causal_current.observed=(uint32_t)hal_time_us();}
void hal_causal_checkpoint(uint8_t stage)
{
 if(!causal_current.active || causal_current.ready)return;
 if(stage==0 && !causal_current.checkpoint)causal_current.checkpoint=(uint32_t)hal_time_us();
 if(!causal_current.checkpoint)return;
 if(stage==1 && !causal_current.drained)causal_current.drained=(uint32_t)hal_time_us();
 if(stage==2 && !causal_current.guarded)causal_current.guarded=(uint32_t)hal_time_us();
}
void hal_causal_ready(void)
{if(causal_current.active)causal_current.ready=(uint32_t)hal_time_us();}
void hal_causal_entry(void)
{if(causal_current.active && !causal_current.entry)causal_current.entry=(uint32_t)hal_time_us();}
void hal_causal_receive(uint32_t before,uint32_t after)
{if(causal_current.active){causal_current.receive_before=before;causal_current.receive_after=after;}}
static void causal_arm(uint64_t due,uint64_t count)
{
 if(!atomic_load_explicit(&causal_enabled,memory_order_acquire))return;
 uint32_t serial=atomic_load_explicit(&causal_arm_seq,memory_order_relaxed);
 atomic_store_explicit(&causal_arm_seq,serial+1u,memory_order_release);
 atomic_store_explicit(&causal_arm_lo,(uint32_t)count,memory_order_relaxed);
 atomic_store_explicit(&causal_arm_hi,(uint32_t)(count>>32),memory_order_relaxed);
 atomic_store_explicit(&causal_arm_due,(uint32_t)due,memory_order_relaxed);
 atomic_store_explicit(&causal_arm_seq,serial+2u,memory_order_release);
}
static void SBB_CAUSAL_IRAM causal_irq(uint64_t alarm,uint32_t when)
{
 if(!atomic_load_explicit(&causal_enabled,memory_order_acquire))return;
 uint32_t before=atomic_load_explicit(&causal_arm_seq,memory_order_acquire);
 uint32_t lo=atomic_load_explicit(&causal_arm_lo,memory_order_relaxed),hi=atomic_load_explicit(&causal_arm_hi,memory_order_relaxed);
 uint32_t due=atomic_load_explicit(&causal_arm_due,memory_order_relaxed);
 if(!before || (before&1u) || before!=atomic_load_explicit(&causal_arm_seq,memory_order_acquire) ||
    lo!=(uint32_t)alarm || hi!=(uint32_t)(alarm>>32)){
  uint32_t bad=atomic_load_explicit(&causal_irq_bad,memory_order_relaxed);atomic_store_explicit(&causal_irq_bad,bad+1u,memory_order_release);return;
 }
 uint32_t serial=atomic_load_explicit(&causal_irq_seq,memory_order_relaxed);
 atomic_store_explicit(&causal_irq_seq,serial+1u,memory_order_release);
 atomic_store_explicit(&causal_irq_due,due,memory_order_relaxed);
 atomic_store_explicit(&causal_irq_when,when,memory_order_relaxed);
 atomic_store_explicit(&causal_irq_seq,serial+2u,memory_order_release);
}
void hal_causal_value(uint64_t time)
{
 if(!causal_current.active || !causal_current.entry)return;
 uint32_t now=(uint32_t)time,due=causal_current.due,ready=causal_current.ready,entry=causal_current.entry,total=now-due;
 if(!ready || total>=0x80000000u || ready-due>=0x80000000u || entry-ready>=0x80000000u || now-entry>=0x80000000u){++sbb_causal_timing.invalid;causal_current.active=0;return;}
 causal_flush(now);causal_current.active=0;++sbb_causal_timing.count;causal_add(&sbb_causal_timing.total_us,total);
 if(total<sbb_causal_timing.min_us)sbb_causal_timing.min_us=total;
 if(total>sbb_causal_timing.max_us)sbb_causal_timing.max_us=total;
 uint32_t sum=0;for(unsigned i=0;i<14;++i){sum+=causal_current.phase_us[i];causal_add(&sbb_causal_timing.phase_us[i],causal_current.phase_us[i]);}
 if(sum!=total)++sbb_causal_timing.phase_mismatch;
 uint32_t serial=atomic_load_explicit(&causal_irq_seq,memory_order_acquire);
 uint32_t irq=atomic_load_explicit(&causal_irq_when,memory_order_relaxed),irq_due=atomic_load_explicit(&causal_irq_due,memory_order_relaxed);
 if((serial&1u) || serial!=atomic_load_explicit(&causal_irq_seq,memory_order_acquire) || serial==causal_current.irq_before || irq_due!=due || irq-due>=0x80000000u || ready-irq>=0x80000000u){++sbb_causal_timing.no_irq;return;}
 uint32_t part[4]={irq-due,ready-irq,entry-ready,now-entry};++sbb_causal_timing.matched;
 for(unsigned i=0;i<4;++i){causal_add(&sbb_causal_timing.stage_us[i],part[i]);if(part[i]>sbb_causal_timing.stage_max_us[i])sbb_causal_timing.stage_max_us[i]=part[i];}
 uint32_t c=causal_current.checkpoint,g=causal_current.drained,h=causal_current.guarded,p=causal_current.observed;
 if(c && g && h && c-irq<0x80000000u && g-c<0x80000000u && h-g<0x80000000u && ready-h<0x80000000u){
  ++sbb_causal_timing.ready_parts_count;uint32_t pieces[4]={c-irq,g-c,h-g,ready-h};
  for(unsigned i=0;i<4;++i)causal_add(&sbb_causal_timing.ready_parts_us[i],pieces[i]);
  if(p && p-irq<0x80000000u && c-p<0x80000000u){++sbb_causal_timing.poll_parts_count;causal_add(&sbb_causal_timing.poll_parts_us[0],p-irq);causal_add(&sbb_causal_timing.poll_parts_us[1],c-p);}
 }
 uint32_t before=causal_current.receive_before,after=causal_current.receive_after;
 if(before && irq-before<0x80000000u && after-irq<0x80000000u && ready-after<0x80000000u){
  ++sbb_causal_timing.receive_span;causal_add(&sbb_causal_timing.receive_us[0],after-irq);causal_add(&sbb_causal_timing.receive_us[1],ready-after);
 }else ++sbb_causal_timing.without_receive_span;
}
#endif
