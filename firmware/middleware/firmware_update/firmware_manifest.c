/** FW-03/04 filename contract; no heap, flash writes, scheduler or CAN callback. */
#include <string.h>
#include "firmware_manifest.h"
#include "firmware_writer.h"
#include "error_codes.h"
static const char prefix[] = "sbb-fw1/";
static const char hex[] = "0123456789abcdef";

static int nibble(uint8_t c)
{
    if (c >= '0' && c <= '9')
    {
        return c - '0';
    }
    else
    {
        if (c >= 'a' && c <= 'f')
        {
            return c - 'a' + 10;
        }
        else
        {
            return -1;
        }
    }
}

static uint8_t hardwareChar(uint8_t c)
{
    return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == '-';
}

static uint16_t boundedLength(const char *text, uint16_t max)
{
    uint16_t n = 0;

    while (n < max && text[n])
    {
        n++;
    }
    return n;
}

ErrorCode firmware_manifest_path(const FirmwareManifest *m, char *path, uint16_t capacity,
                                 uint16_t *length)
{
    if (!m || !path || !length)
    {
        return HAL_INVALID_PARAM;
    }
    uint16_t hardware = boundedLength(m->hardware, sizeof m->hardware);
    uint16_t version = boundedLength(m->version, sizeof m->version);
    if (!m->size || m->size > FIRMWARE_SLOT_BYTES || !hardware || hardware >= sizeof m->hardware ||
        version >= sizeof m->version)
    {
        return FW_INVALID_IMAGE;
    }

    for (unsigned i = 0; i < hardware; i++)
    {
        if (!hardwareChar((uint8_t)m->hardware[i]))
        {
            return FW_INVALID_IMAGE;
        }
    }
    char result[FW_IMAGE_PATH_MAX + 1];
    uint16_t at = 0;
    memcpy(result, prefix, sizeof prefix - 1);
    at = sizeof prefix - 1;
    memcpy(result + at, m->hardware, hardware);
    at += hardware;
    result[at++] = '/';
    if (!version)
    {
        result[at++] = '-';
    }

    for (unsigned i = 0; i < version; i++)
    {
        uint8_t c = (uint8_t)m->version[i];
        result[at++] = hex[c >> 4];
        result[at++] = hex[c & 15];
    }
    result[at++] = '/';

    for (unsigned i = 0; i < 6; i++)
    {
        result[at++] = hex[(m->size >> (4 * (5 - i))) & 15];
    }
    result[at++] = '/';

    for (unsigned i = 0; i < 32; i++)
    {
        result[at++] = hex[m->sha256[i] >> 4];
        result[at++] = hex[m->sha256[i] & 15];
    }
    memcpy(result + at, ".bin", 4);
    at += 4;
    result[at] = 0;
    if (capacity <= at)
    {
        return HAL_INVALID_PARAM;
    }
    memcpy(path, result, at + 1);
    *length = at;
    return ERR_OK;
}

ErrorCode firmware_manifest_parse(const uint8_t *path, uint16_t length, FirmwareManifest *manifest)
{
    if (!path || !manifest)
    {
        return HAL_INVALID_PARAM;
    }
    if (length > FW_IMAGE_PATH_MAX || length < sizeof prefix - 1 ||
        memcmp(path, prefix, sizeof prefix - 1))
    {
        return FW_INVALID_IMAGE;
    }
    FirmwareManifest m = {0};
    unsigned at = sizeof prefix - 1;
    unsigned start = at;

    while (at < length && path[at] != '/')
    {
        if (at - start >= sizeof m.hardware - 1 || !hardwareChar(path[at]))
        {
            return FW_INVALID_IMAGE;
        }
        m.hardware[at - start] = (char)path[at];
        at++;
    }
    if (at == start || at == length)
    {
        return FW_INVALID_IMAGE;
    }
    start = ++at;

    while (at < length && path[at] != '/')
    {
        at++;
    }
    unsigned n = at - start;
    if (!n || at == length)
    {
        return FW_INVALID_IMAGE;
    }
    if (!(n == 1 && path[start] == '-'))
    {
        if (n > 2 * (sizeof m.version - 1) || (n & 1))
        {
            return FW_INVALID_IMAGE;
        }

        for (unsigned i = 0; i < n / 2; i++)
        {
            int high = nibble(path[start + 2 * i]);
            int low = nibble(path[start + 2 * i + 1]);
            if (high < 0 || low < 0 || (!high && !low))
            {
                return FW_INVALID_IMAGE;
            }
            m.version[i] = (char)((high << 4) | low);
        }
    }
    at++;
    if (length - at != 6 + 1 + 64 + 4)
    {
        return FW_INVALID_IMAGE;
    }

    for (unsigned i = 0; i < 6; i++)
    {
        int digit = nibble(path[at++]);
        if (digit < 0)
        {
            return FW_INVALID_IMAGE;
        }
        m.size = (m.size << 4) | (uint32_t)digit;
    }
    if (path[at++] != '/' || !m.size || m.size > FIRMWARE_SLOT_BYTES)
    {
        return FW_INVALID_IMAGE;
    }

    for (unsigned i = 0; i < 32; i++)
    {
        int high = nibble(path[at++]);
        int low = nibble(path[at++]);
        if (high < 0 || low < 0)
        {
            return FW_INVALID_IMAGE;
        }
        m.sha256[i] = (uint8_t)((high << 4) | low);
    }
    if (memcmp(path + at, ".bin", 4))
    {
        return FW_INVALID_IMAGE;
    }
    *manifest = m;
    return ERR_OK;
}

ErrorCode firmware_manifest_read(const FirmwareManifest *m, PartitionId part, const uint8_t *path,
                                 uint16_t path_length, uint64_t offset,
                                 uint8_t bytes[FW_IMAGE_READ_BYTES], uint16_t *length)
{
    if (!m || !path || !bytes || !length)
    {
        return HAL_INVALID_PARAM;
    }
    *length = 0;
    if (part != PARTITION_FW_0 && part != PARTITION_FW_1)
    {
        return HAL_INVALID_PARAM;
    }
    char expected[FW_IMAGE_PATH_MAX + 1];
    uint16_t expected_length;
    ErrorCode err = firmware_manifest_path(m, expected, sizeof expected, &expected_length);
    if (err != ERR_OK)
    {
        return err;
    }
    if (expected_length != path_length || memcmp(path, expected, path_length) || offset > m->size)
    {
        return FW_INVALID_IMAGE;
    }
    uint32_t count = m->size - (uint32_t)offset;
    if (count > FW_IMAGE_READ_BYTES)
    {
        count = FW_IMAGE_READ_BYTES;
    }
    if (!count)
    {
        return ERR_OK;
    }
    err = hal_storage_read(part, (uint32_t)offset, bytes, count);
    if (err == ERR_OK)
    {
        *length = (uint16_t)count;
    }
    return err;
}
