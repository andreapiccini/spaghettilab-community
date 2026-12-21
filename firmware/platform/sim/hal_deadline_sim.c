/* Functional backend, never evidence of hardware timing. */
#include "hal_platform_services.h"
#include "error_codes.h"
#include <stdatomic.h>
#include <stddef.h>
#include "../deadline_trace.inc"
#if defined(SBB_EXPERIMENT_DEADLINE_TIMER) && SBB_EXPERIMENT_DEADLINE_TIMER
static _Atomic(HalQueue *) queue;
static atomic_uint_fast64_t target;
static atomic_uchar armed,pending;
void sim_deadline_reset(void){
#if defined(SBB_DIAG_DEADLINE_TRACE) && SBB_DIAG_DEADLINE_TRACE
trace_request=trace_irq=trace_phase=trace_irq_phase=0;sbb_deadline_resume_trace=(HalDeadlineResumeTrace){0};trace_short=0;trace_short_target=0;sbb_deadline_lock_trace=(HalDeadlineLockTrace){0};
#endif
queue=NULL;target=0;armed=pending=0;}
uint64_t sim_deadline_next(void){return armed?target:UINT64_MAX;}
void sim_deadline_tick(void){if(armed&&(int64_t)(hal_time_us()-target)>=0){armed=0;pending=1;
#if defined(SBB_DIAG_DEADLINE_TRACE) && SBB_DIAG_DEADLINE_TRACE
atomic_store(&trace_irq_phase,atomic_load(&trace_phase));atomic_store(&trace_irq,(uint32_t)hal_time_us());
#endif
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
(void)hal_runtime_deadline_signal();
#else
HalCompletion wake={HAL_OPERATION_WAKE,ERR_OK,0};(void)hal_queue_send(queue,&wake);
#endif
}}
ErrorCode hal_deadline_init(HalQueue *q){if(!q)return HAL_INVALID_PARAM;
#if defined(SBB_SIM_THREADS) && defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
/* A direct deadline wait must not depend on an unrelated periodic timer. */
extern ErrorCode sim_system_start_clock(void);ErrorCode err=sim_system_start_clock();if(err!=ERR_OK)return err;
#endif
queue=q;target=0;armed=pending=0;return ERR_OK;}
ErrorCode hal_deadline_arm(uint64_t at){if(!queue)return HAL_INVALID_PARAM;if(armed&&target==at)return ERR_OK;target=at;armed=1;pending=0;
#if defined(SBB_DIAG_DEADLINE_TRACE) && SBB_DIAG_DEADLINE_TRACE
deadline_trace_arm(at,hal_time_us());deadline_trace_armed(at);
#endif
sim_deadline_tick();return ERR_OK;}
void hal_deadline_cancel(void){armed=pending=0;
#if defined(SBB_DIAG_DEADLINE_TRACE) && SBB_DIAG_DEADLINE_TRACE
trace_short=0;
#endif
}
void hal_deadline_ack(void){pending=0;}
uint8_t hal_deadline_pending(void){sim_deadline_tick();return pending;}
uint8_t hal_deadline_active(void){return armed||hal_deadline_pending();}
#else
ErrorCode hal_deadline_init(HalQueue *queue){(void)queue;return HAL_NOT_SUPPORTED;}
ErrorCode hal_deadline_arm(uint64_t at){(void)at;return HAL_NOT_SUPPORTED;}
void hal_deadline_cancel(void){}
void hal_deadline_ack(void){}
uint8_t hal_deadline_pending(void){return 0;}
uint8_t hal_deadline_active(void){return 0;}
#endif
