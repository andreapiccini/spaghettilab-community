/** Bounded COBS framing with trailing CRC-32. Backlog: COM-01, D51. */
#include <stddef.h>
#include <string.h>
#include "message_codec.h"
#include "crc32.h"
#include "error_codes.h"

ErrorCode message_codec_frame(const uint8_t *data, uint16_t len, uint8_t *out, uint16_t max,
                              uint16_t *out_len)
{
    if (!out_len)
    {
        return COM_INTEGRITY;
    }
    *out_len = 0;
    if ((!data && len) || !out || len > CODEC_MAX_PACKET - 6u)
    {
        return COM_INTEGRITY;
    }
    uint8_t raw[CODEC_MAX_PACKET];
    if (len)
    {
        memcpy(raw, data, len);
    }
    uint32_t crc = crc32_update(0, data, len);

    for (unsigned i = 0; i < 4; i++)
    {
        raw[len + i] = (uint8_t)(crc >> (8 * i));
    }
    uint16_t end = len + 4u;
    uint16_t write = 1;
    uint16_t code_at = 0;
    uint8_t code = 1;
    if (max < 2)
    {
        return COM_INTEGRITY;
    }

    for (uint16_t read = 0; read < end; read++)
    {
        if (raw[read] == 0)
        {
            out[code_at] = code;
            if (write >= max)
            {
                return COM_INTEGRITY;
            }
            code_at = write++;
            code = 1;
        }
        else
        {
            if (write >= max)
            {
                return COM_INTEGRITY;
            }
            out[write++] = raw[read];
            if (++code == 0xff)
            {
                out[code_at] = code;
                if (write >= max)
                {
                    return COM_INTEGRITY;
                }
                code_at = write++;
                code = 1;
            }
        }
    }
    if (write >= max || write + 1u > CODEC_MAX_PACKET)
    {
        return COM_INTEGRITY;
    }
    out[code_at] = code;
    out[write++] = 0;
    *out_len = write;
    return ERR_OK;
}

ErrorCode message_codec_unframe(const uint8_t *packet, uint16_t len, uint8_t *data, uint16_t max,
                                uint16_t *data_len)
{
    if (!data_len)
    {
        return COM_INTEGRITY;
    }
    *data_len = 0;
    if (!packet || !data || !len || len >= CODEC_MAX_PACKET)
    {
        return COM_INTEGRITY;
    }
    uint8_t raw[CODEC_MAX_PACKET];
    uint16_t read = 0;
    uint16_t write = 0;

    while (read < len)
    {
        uint8_t code = packet[read++];
        if (!code || (uint32_t)read + code - 1u > len)
        {
            return COM_INTEGRITY;
        }

        for (unsigned i = 1; i < code; i++)
        {
            if (!packet[read] || write >= sizeof raw)
            {
                return COM_INTEGRITY;
            }
            raw[write++] = packet[read++];
        }
        if (code != 0xff && read < len)
        {
            if (write >= sizeof raw)
            {
                return COM_INTEGRITY;
            }
            raw[write++] = 0;
        }
    }
    if (write < 4 || write - 4u > max)
    {
        return COM_INTEGRITY;
    }
    uint16_t payload = write - 4;
    uint32_t crc = 0;

    for (unsigned i = 0; i < 4; i++)
    {
        crc |= (uint32_t)raw[payload + i] << (8 * i);
    }
    if (crc32_update(0, raw, payload) != crc)
    {
        return COM_INTEGRITY;
    }
    if (payload)
    {
        memcpy(data, raw, payload);
    }
    *data_len = payload;
    return ERR_OK;
}
