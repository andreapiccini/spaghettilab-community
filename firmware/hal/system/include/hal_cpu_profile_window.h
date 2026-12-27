/* Internal arithmetic shared by HAL system backends and their tests.
 * No SDK types, allocation, clocks or global sampling state here. */
#ifndef SBB_HAL_CPU_PROFILE_WINDOW_H
#define SBB_HAL_CPU_PROFILE_WINDOW_H
#include "hal_system.h"
#include "error_codes.h"

typedef struct
{
    uint64_t time_us;
    uint64_t idle[2];
    uint8_t sampled;
} HalCpuProfileAnchor;

static inline ErrorCode hal_cpu_profile_window(HalCpuProfileAnchor *anchor, uint64_t now,
                                               uint64_t idle0, uint64_t idle1, unsigned bits,
                                               HalCpuProfileSnapshot *snapshot)
{
    if (!anchor || !snapshot || (bits != 32 && bits != 64))
    {
        return HAL_INVALID_PARAM;
    }
    HalCpuProfileAnchor prior = *anchor;
    *anchor = (HalCpuProfileAnchor){.time_us = now, .idle = {idle0, idle1}, .sampled = 1};
    if (!prior.sampled)
    {
        return HAL_BUSY;
    }
    if (now == prior.time_us)
    {
        return HAL_BUSY;
    }
    if (now < prior.time_us)
    {
        return HAL_IO;
    }
    uint64_t span = now - prior.time_us;
    if (bits == 32 && span >= UINT64_C(0x100000000))
    {
        return HAL_IO;
    }
    uint64_t mask;
    if (bits == 32)
    {
        mask = UINT32_MAX;
    }
    else
    {
        mask = UINT64_MAX;
    }
    uint64_t a = (idle0 - prior.idle[0]) & mask;
    uint64_t b = (idle1 - prior.idle[1]) & mask;
    if (a > span || b > span)
    {
        return HAL_IO;
    }
    *snapshot = (HalCpuProfileSnapshot){.elapsed_us = span, .idle_us = {a, b}};
    return ERR_OK;
}
#endif
