/** Factory row-ADC gain after platform/eFuse conversion, applied exactly once. */
#pragma once
#include <math.h>
#include "hal_analog.h"
#include "error_codes.h"
/** One coherent cached setting snapshot per measurement/acquisition batch. */
ErrorCode row_adc_snapshot(float *gain);

/** Raw and corrected mV must remain inside the consumer's allowed range.
 * Does not modify output on failure or silently clip an overrange sample. */
static inline ErrorCode row_adc_apply(float raw_mv, float gain, float maximum_mv,
                                      float *corrected_mv)
{
    if (!corrected_mv)
    {
        return SYS_INVALID_VALUE;
    }
    if (!isfinite(maximum_mv) || maximum_mv < 0 || maximum_mv > 65535.0f || !isfinite(raw_mv) ||
        raw_mv < 0 || raw_mv > maximum_mv || !isfinite(gain) || gain < .9f || gain > 1.1f)
    {
        return MEAS_OUT_OF_RANGE;
    }
    float value = raw_mv * gain;
    if (!isfinite(value) || value > maximum_mv)
    {
        return MEAS_OUT_OF_RANGE;
    }
    *corrected_mv = value;
    return ERR_OK;
}
