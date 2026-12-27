/** Incremental SHA-256 (FIPS 180-4). Backlog: PRG-01. */
#pragma once
#include <stdint.h>

typedef struct
{
    uint32_t state[8];
    uint64_t bits;
    uint8_t buffer[64];
    uint8_t used;
} Sha256;

void sha256_init(Sha256 *s);
void sha256_update(Sha256 *s, const uint8_t *data, uint32_t len);
void sha256_final(Sha256 *s, uint8_t digest[32]);
