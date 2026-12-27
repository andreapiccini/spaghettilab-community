/** Incremental HMAC-SHA-256 (RFC 2104/4231), no allocation. */
#pragma once
#include "sha256.h"

typedef struct
{
    Sha256 inner;
    uint8_t outer[64];
} HmacSha256;

void hmac_sha256_init(HmacSha256 *s, const uint8_t *key, uint32_t len);
void hmac_sha256_update(HmacSha256 *s, const uint8_t *data, uint32_t len);
/** Final destroys the keyed context. Output must not overlap it. */
void hmac_sha256_final(HmacSha256 *s, uint8_t digest[32]);
/** Volatile wipe for short-lived secrets. */
void crypto_wipe(void *data, uint32_t len);
