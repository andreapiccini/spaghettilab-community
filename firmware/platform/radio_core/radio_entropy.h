/** RF lifetime fence, shared with the actual ESP entropy call. No entropy
 * generator lives here: the callback must read a running hardware source. */
#pragma once
#include <stdatomic.h>
#include "hal_radio.h"
typedef void (*RadioEntropyRead)(uint8_t *bytes, uint16_t len, void *context);
ErrorCode radio_entropy_fill(const _Atomic uint32_t *rfOperation, const _Atomic uint32_t *wanted,
                             uint8_t *bytes, uint16_t len, RadioEntropyRead read, void *context);
