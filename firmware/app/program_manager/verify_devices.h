/** TOP-02: Comm-only preview, no VM access and no full typed-state allocation. */
#pragma once
#include "error_code.h"
#include <stdint.h>
ErrorCode program_package_check_devices(const uint8_t *package, uint32_t size, const uint16_t *ids,
                                        uint8_t count, uint32_t *position);
