/** Platform-only interlock shared by GPIO and immediate alert. SAF-02. */
#pragma once
#include <stdint.h>
#include "error_code.h"
ErrorCode platform_safety_vport_write(uint8_t gpio, uint8_t level);
