#pragma once
#if defined(SBB_DIAG_SAMPLER_STAGES) && SBB_DIAG_SAMPLER_STAGES
#include <stdint.h>
#include "esp_timer.h"

typedef struct
{
    uint32_t maximumUs[5];
    uint32_t total_us[5];
    uint32_t runtimeStart;
    uint32_t runtimeUs;
    uint32_t operationStartUs;
    uint32_t operationEndUs;
    uint32_t reserved[2];
} SamplerStageProfile;

extern SamplerStageProfile samplerStageProfile;
void samplerStageNote(unsigned stage, uint64_t begin);
#endif
