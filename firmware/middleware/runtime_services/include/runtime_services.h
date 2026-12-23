/** R2: bounded service worker. No VM pointers; the worker may advance explicitly bound middleware only. */
#pragma once
#include <stdint.h>
#include "hal_platform_services.h"
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
typedef struct {
    uint32_t alive_mask,turn_max[32];
    uint8_t count;
} RuntimeStatusInput;
typedef struct {
    uint32_t epoch,sequence,alive_mask,slowest;
    uint8_t count,running[16];
} RuntimeStatusOutput;
/** Startup only. Two32-entry descriptor channels; status buffers stay private. */
ErrorCode runtime_services_init(HalQueue *runtime);
/** Runtime only. No overwrite/release of in-flight buffers; coalesce telemetry. */
ErrorCode runtime_services_status_submit(const RuntimeStatusInput *input);
/** Runtime only, bounded drain. Discards retired generations, releases buffers. */
uint8_t runtime_services_status_take(RuntimeStatusOutput *output);
/** Runtime lifecycle boundary; old jobs still retire normally before reuse. */
void runtime_services_invalidate(void);
uint32_t runtime_services_generation(void);
/** Worker only; waits when no work, persists a result on completion backpressure. */
void runtime_services_round(void);
uint8_t runtime_services_worker_idle(void);
/** Runtime-only telemetry ownership, independent of an empty maintenance job. */
uint8_t runtime_services_telemetry_idle(void);
#if defined(SBB_EXPERIMENT_R2_REGISTRY_WORKER) && SBB_EXPERIMENT_R2_REGISTRY_WORKER
/** Runtime only. At most one complete Registry round is queued/running. */
ErrorCode runtime_services_registry_request(void);
/** Runtime only. Close admissions; BUSY until the WHOLE round has returned. */
ErrorCode runtime_services_registry_close(void);
/** Runtime only. Reopen only after every old job has retired. */
ErrorCode runtime_services_registry_open(void);
uint8_t runtime_services_registry_idle(void);
#if defined(SBB_EXPERIMENT_R2_CORE1_SERVICE_PREEMPT) && SBB_EXPERIMENT_R2_CORE1_SERVICE_PREEMPT
/** Sole VM producer: reserve a completion wake before testing the job lease.
 * Returns1 only while a job is still pending. No unconditional empty-job wake. */
uint8_t runtime_services_registry_handoff(void);
#endif
/** Aggregate board evidence, written only by the actual service worker. */
extern volatile uint32_t sbb_runtime_registry_round_count;
#endif
/** Admission stays closed until the real worker has entered its first round. */
uint8_t runtime_services_worker_ready(void);
/** ERR_OK=started,HAL_BUSY=initializing,NOT_SUPPORTED=module not initialized. */
ErrorCode runtime_services_admission(void);
#endif
