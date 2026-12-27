/** CH446DS1 v1D, sections 5/7.2; documented before code in
 * platform/esp32s3/CH446_PROTOCOL.md. Backlog: ROW-03.
 * Masks: RST=1, DAT=2, CK=4, STB=8. Caller validates X/Y.
 */
#pragma once
#include <stdint.h>
#define CH446_STEPS 24u

static inline void ch446Levels(uint8_t row, uint8_t column, uint8_t connect,
                               uint8_t out[CH446_STEPS])
{
    uint8_t address = (uint8_t)((column << 4) | row);
    uint8_t n = 0;

    for (int bit = 6; bit >= 0; --bit)
    {
        uint8_t data;
        if ((address & (1u << bit)))
        {
            data = 2;
        }
        else
        {
            data = 0;
        }
        out[n++] = data;
        out[n++] = (uint8_t)(data | 4);
        out[n++] = data;
    }
    uint8_t data;
    if (connect)
    {
        data = 2;
    }
    else
    {
        data = 0;
    }
    out[n++] = data;
    out[n++] = (uint8_t)(data | 8);
    out[n] = data;
}
