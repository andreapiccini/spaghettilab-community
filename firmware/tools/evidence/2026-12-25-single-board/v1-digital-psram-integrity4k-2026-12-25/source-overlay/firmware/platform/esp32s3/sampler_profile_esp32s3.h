#pragma once
#if defined(SBB_DIAG_SAMPLER_STAGES) && SBB_DIAG_SAMPLER_STAGES
#include <stdint.h>
#include "esp_timer.h"
typedef struct {
    uint32_t maximum_us[5],total_us[5];
    uint32_t runtime_start,runtime_us,operation_start_us,operation_end_us;
    uint32_t reserved[2];
} SamplerStageProfile;
extern SamplerStageProfile sampler_stage_profile;
void sampler_stage_note(unsigned stage,uint64_t begin);
#endif
