/** Byte-wise package helpers (never cast untrusted flash). PRG-01..05. */
#pragma once
#include <stdint.h>

static inline uint16_t pkgU16(const uint8_t *p)
{
    return (uint16_t)p[0] | (uint16_t)p[1] << 8;
}

static inline uint32_t pkgU32(const uint8_t *p)
{
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}
