/** Continuous uniform acquisition for oscilloscope/logic-analyzer capture.
 * HAL-owned FIFO storage: Runtime copies samples with read(). No caller
 * buffers are borrowed by the legacy start API. Selected rows must already be configured as INPUT.
 * A single terminal notice follows stop/error, retained
 * under queue pressure. ESP32 callers must use an internal-RAM task stack. Digital samples are row
 * bitmasks; analog samples mV.
 */
#pragma once
#include "error_code.h"
#include "hal_types.h"

typedef struct
{
    uint16_t rows;
    uint8_t analog;
    uint32_t rate_hz;
} HalSamplerConfig;

ErrorCode hal_sampler_start(const HalSamplerConfig *config, Completion done);
#if defined(SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE) && SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE
/* Optional digital-only loan. Caller retains ownership and must keep the entire
 * span disjoint from all other live data until terminal completion AND quiescent.
 * HAL never frees it. Requirements include worst-case start-alignment padding.
 * NULL workspace or {NULL,0} preserves legacy allocation and capacity. */
#define HAL_SAMPLER_DIGITAL_WORKSPACE_BYTES 32320u
#define HAL_SAMPLER_DIGITAL_WORKSPACE_ALIGN 64u

typedef struct
{
    void *data;
    uint32_t bytes;
} HalSamplerWorkspace;

ErrorCode hal_sampler_workspace_requirements(uint32_t *bytes, uint32_t *alignment);
ErrorCode hal_sampler_start_with_workspace(const HalSamplerConfig *config, Completion done,
                                           const HalSamplerWorkspace *workspace);
#endif

/** Nonblocking, at most 512 samples/call: ERR_OK with count>0, HAL_BUSY if empty;
 * error means samples
 * were lost/invalid and the whole acquisition must be discarded. */
ErrorCode hal_sampler_read(uint16_t *samples, uint16_t max, uint16_t *count);
ErrorCode hal_sampler_stop(void);
/** ERR_OK only after hardware cleanup and terminal-notice enqueue. */
ErrorCode hal_sampler_quiescent(void);

#if defined(SBB_EXPERIMENT_SAMPLER_FIFO_PSRAM) && SBB_EXPERIMENT_SAMPLER_FIFO_PSRAM
/** Startup-only idempotent reservation; full FIFO remains admitted until reboot. */
ErrorCode hal_sampler_storage_init(void);
#endif
