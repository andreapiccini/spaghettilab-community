#include <string.h>
#include "hmac_sha256.h"

void crypto_wipe(void *data, uint32_t len)
{
    volatile uint8_t *p = data;

    while (len--)
    {
        *p++ = 0;
    }
}

void hmac_sha256_init(HmacSha256 *s, const uint8_t *key, uint32_t len)
{
    uint8_t block[64] = {0};
    if (len > 64)
    {
        Sha256 hash;
        sha256_init(&hash);
        sha256_update(&hash, key, len);
        sha256_final(&hash, block);
        crypto_wipe(&hash, sizeof hash);
    }
    else if (len)
    {
        memcpy(block, key, len);
    }

    for (unsigned i = 0; i < 64; i++)
    {
        s->outer[i] = block[i] ^ 0x5c;
        block[i] ^= 0x36;
    }
    sha256_init(&s->inner);
    sha256_update(&s->inner, block, 64);
    crypto_wipe(block, sizeof block);
}

void hmac_sha256_update(HmacSha256 *s, const uint8_t *data, uint32_t len)
{
    sha256_update(&s->inner, data, len);
}

void hmac_sha256_final(HmacSha256 *s, uint8_t digest[32])
{
    uint8_t inner[32];
    sha256_final(&s->inner, inner);
    sha256_init(&s->inner);
    sha256_update(&s->inner, s->outer, 64);
    sha256_update(&s->inner, inner, 32);
    sha256_final(&s->inner, digest);
    crypto_wipe(inner, sizeof inner);
    crypto_wipe(s, sizeof *s);
}
