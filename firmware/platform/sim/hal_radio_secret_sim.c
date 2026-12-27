/** Test model of protected NVS. Bytes in host RAM are NOT encrypted hardware
 * storage; tests explicitly provision/unprovision this boundary. */
#include <string.h>
#include "hal_radio.h"
#include "sim_control.h"
#include "hmac_sha256.h"
#include "error_codes.h"
static uint8_t present = 1;
static uint8_t root = 1;
static uint8_t stored;
static uint8_t key[32];
static uint8_t failRead;
static uint8_t failWrite;
static uint8_t failErase;
static uint64_t randomSerial;

void simRadioSecretReset(int power_on)
{
    failRead = failWrite = failErase = 0;
    if (power_on)
    {
        present = root = 1;
        stored = 0;
        crypto_wipe(key, sizeof key);
        randomSerial = 0;
    }
}

void simRadioSecureAvailable(uint8_t partition, uint8_t protectedRoot)
{
    present = !!partition;
    root = !!protectedRoot;
}

void simRadioSecretFailNext(uint8_t read, uint8_t write, uint8_t erase)
{
    failRead = read;
    failWrite = write;
    failErase = erase;
}

ErrorCode hal_radio_secret_get(uint8_t psk[32])
{
    if (!psk)
    {
        return HAL_INVALID_PARAM;
    }
    memset(psk, 0, 32);
    if (!present || !root)
    {
        return HAL_NOT_SUPPORTED;
    }
    if (failRead)
    {
        failRead = 0;
        return HAL_IO;
    }
    if (!stored)
    {
        return HAL_UNKNOWN_ID;
    }
    memcpy(psk, key, 32);
    return ERR_OK;
}

ErrorCode hal_radio_secret_set(const uint8_t psk[32])
{
    if (!psk)
    {
        return HAL_INVALID_PARAM;
    }
    if (!present || !root)
    {
        return HAL_NOT_SUPPORTED;
    }
    uint8_t failure = failWrite;
    failWrite = 0;
    if (failure == 1)
    {
        return HAL_IO;
    }
    memcpy(key, psk, 32);
    stored = 1;
    if (failure == 3)
    {
        failErase = 1; /* ambiguous commit followed by failed revocation */
    }
    if (failure == 4)
    {
        key[0] ^= 1;
        return ERR_OK;
    } /* acknowledged corrupt write */
    if (failure)
    {
        return HAL_IO;
    }
    else
    {
        return ERR_OK;
    } /* mode2 models an unknown commit outcome */
}

ErrorCode hal_radio_secret_erase(void)
{
    if (!present)
    {
        return ERR_OK;
    }
    if (failErase)
    {
        failErase = 0;
        return HAL_IO;
    }
    crypto_wipe(key, 32);
    stored = 0;
    return ERR_OK;
}

ErrorCode hal_radio_random(uint8_t *bytes, uint16_t len)
{
    if (!bytes || !len || len > 64)
    {
        return HAL_INVALID_PARAM;
    }
    crypto_wipe(bytes, len);
    uint8_t on = 0;
    (void)hal_radio_status(&on);
    if (!on)
    {
        return HAL_BUSY;
    }
    uint8_t running = 0;

    for (unsigned i = 0; i < RADIO_TRANSPORT_COUNT; i++)
    {
        RadioStatus status;
        if (hal_radio_link_status((RadioTransport)i, &status) == ERR_OK &&
            (status.state == RADIO_LISTENING || status.state == RADIO_CONNECTED))
        {
            running = 1;
        }
    }
    if (!running)
    {
        return HAL_BUSY;
    }

    for (unsigned offset = 0; offset < len;)
    {
        if (randomSerial == UINT64_MAX)
        {
            crypto_wipe(bytes, len);
            return HAL_IO;
        }
        uint8_t serial[8];
        uint8_t digest[32];
        uint64_t n = ++randomSerial;

        for (unsigned i = 0; i < 8; i++)
        {
            serial[i] = (uint8_t)n;
            n >>= 8;
        }
        Sha256 h;
        sha256_init(&h);
        sha256_update(&h, serial, sizeof serial);
        sha256_final(&h, digest);
        unsigned count = len - offset;
        if (count > 32)
        {
            count = 32;
        }
        memcpy(bytes + offset, digest, count);
        offset += count;
        crypto_wipe(digest, sizeof digest);
        crypto_wipe(&h, sizeof h);
    }
    return ERR_OK;
}
