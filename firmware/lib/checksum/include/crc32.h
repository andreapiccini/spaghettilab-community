/** Backlog COM-01. Start with crc=0; pass the returned value to continue.
 * Reflected polynomial 0xEDB88320, internal init/final XOR 0xFFFFFFFF.
 * data may be NULL only when len=0. */
#pragma once
#include <stdint.h>
uint32_t crc32_update(uint32_t crc, const uint8_t *data, uint32_t len);
