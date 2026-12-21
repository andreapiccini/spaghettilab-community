/** R2: bounded service worker. VM pointers and application callbacks forbidden. */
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
/** Admission stays closed until the real worker has entered its first round. */
uint8_t runtime_services_worker_ready(void);
/** ERR_OK=started,HAL_BUSY=initializing,NOT_SUPPORTED=module not initialized. */
ErrorCode runtime_services_admission(void);
#endif
