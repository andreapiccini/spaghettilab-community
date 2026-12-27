#include "sampler_profile_esp32s3.h"
#if defined(SBB_DIAG_SAMPLER_STAGES) && SBB_DIAG_SAMPLER_STAGES
SamplerStageProfile samplerStageProfile;
_Static_assert(sizeof samplerStageProfile == 64, "Private64B stage metadata");

void samplerStageNote(unsigned stage, uint64_t begin)
{
    if (stage >= 5)
    {
        return;
    }
    uint64_t elapsed = (uint64_t)esp_timer_get_time() - begin;
    samplerStageProfile.total_us[stage] += (uint32_t)elapsed;
    if (elapsed > samplerStageProfile.maximumUs[stage])
    {
        if (elapsed > UINT32_MAX)
        {
            samplerStageProfile.maximumUs[stage] = UINT32_MAX;
        }
        else
        {
            samplerStageProfile.maximumUs[stage] = (uint32_t)elapsed;
        }
    }
}
#endif
