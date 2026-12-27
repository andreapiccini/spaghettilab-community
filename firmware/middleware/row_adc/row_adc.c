#include <string.h>
#include "row_adc.h"
#include "settings.h"
#include "system_tables.h"

ErrorCode row_adc_snapshot(float *gain)
{
    if (!gain)
    {
        return SYS_INVALID_VALUE;
    }
    uint8_t bytes[4];
    uint16_t size = 0;
    ErrorCode err = settings_read(SETTING_CAL_ROW_ADC_GAIN, bytes, sizeof bytes, &size);
    if (err != ERR_OK)
    {
        return err;
    }
    if (size != sizeof bytes)
    {
        return SYS_INVALID_VALUE;
    }
    uint32_t bits = (uint32_t)bytes[0] | ((uint32_t)bytes[1] << 8) | ((uint32_t)bytes[2] << 16) |
                    ((uint32_t)bytes[3] << 24);
    float value;
    memcpy(&value, &bits, sizeof value);
    if (!isfinite(value) || value < .9f || value > 1.1f)
    {
        return SYS_INVALID_VALUE;
    }
    *gain = value;
    return ERR_OK;
}
