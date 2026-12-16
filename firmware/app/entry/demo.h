/** Local test-program startup only. Backlog: VM-07 (replaced by PRG-03). */
#pragma once
#include <stdint.h>
#include "error_code.h"
ErrorCode demo_prepare(const uint8_t *package, uint32_t size);
