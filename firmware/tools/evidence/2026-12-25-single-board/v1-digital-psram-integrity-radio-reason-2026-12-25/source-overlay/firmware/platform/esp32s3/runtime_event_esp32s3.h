/** Platform-private coalescing wake, not a completion or a new queue. */
#pragma once
#include "hal_platform_services.h"
#if defined(SBB_EXPERIMENT_SAMPLER_DATA_WAKE) && SBB_EXPERIMENT_SAMPLER_DATA_WAKE
void platform_runtime_data_ready(HalQueue *queue);
#endif
