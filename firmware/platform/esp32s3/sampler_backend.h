/** Platform-private uniform-sampling sources; a single worker owns lifetime. */
#pragma once
#include "error_code.h"
#include "hal_types.h"
ErrorCode samplerDigitalStart(uint16_t rows, uint32_t rate_hz);
ErrorCode sampler_digital_read(uint16_t *samples, uint16_t max, uint16_t *count);
ErrorCode sampler_digital_stop(void);
ErrorCode sampler_analog_start(RowId row, uint32_t rate_hz);
ErrorCode sampler_analog_read(uint16_t *samples, uint16_t max, uint16_t *count);
ErrorCode sampler_analog_stop(void);

#if defined(SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE) && SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE
#include "hal_sampler.h"
ErrorCode sampler_digital_start_with_workspace(uint16_t rows, uint32_t rate_hz,
                                               const HalSamplerWorkspace *workspace);
#endif
