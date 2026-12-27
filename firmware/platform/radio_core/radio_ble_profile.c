#include "radio_ble_profile.h"
#include "hmac_sha256.h"
#include "error_codes.h"

ErrorCode radio_ble_passkey(const uint8_t psk[32], uint64_t uid, uint32_t *pin)
{
    if (!pin)
    {
        return HAL_INVALID_PARAM;
    }
    *pin = 0;
    if (!psk || !uid)
    {
        return HAL_INVALID_PARAM;
    }
    const uint8_t domain[] = "SBB-RADIO-BLE-PASSKEY-v1";
    uint8_t id[8];
    uint8_t digest[32];

    for (unsigned i = 0; i < 8; i++)
    {
        id[i] = (uint8_t)(uid >> (8 * i));
    }
    HmacSha256 mac;
    hmac_sha256_init(&mac, psk, 32);
    hmac_sha256_update(&mac, domain, sizeof domain - 1);
    hmac_sha256_update(&mac, id, sizeof id);
    hmac_sha256_final(&mac, digest);
    uint32_t value = (uint32_t)digest[0] | ((uint32_t)digest[1] << 8) |
                     ((uint32_t)digest[2] << 16) | ((uint32_t)digest[3] << 24);
    *pin = value % 1000000u;
    crypto_wipe(digest, sizeof digest);
    return ERR_OK;
}
