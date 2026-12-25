#include "sampler_profile_esp32s3.h"
#if defined(SBB_DIAG_SAMPLER_STAGES) && SBB_DIAG_SAMPLER_STAGES
SamplerStageProfile sampler_stage_profile;
_Static_assert(sizeof sampler_stage_profile==64,"Private64B stage metadata");
void sampler_stage_note(unsigned stage,uint64_t begin)
{
    if(stage>=5)return;
    uint64_t elapsed=(uint64_t)esp_timer_get_time()-begin;
    sampler_stage_profile.total_us[stage]+=(uint32_t)elapsed;
    if(elapsed>sampler_stage_profile.maximum_us[stage])
        sampler_stage_profile.maximum_us[stage]=elapsed>UINT32_MAX?UINT32_MAX:(uint32_t)elapsed;
}
#endif
