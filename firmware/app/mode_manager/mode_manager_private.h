#pragma once
#include "error_code.h"
#include <stdint.h>
/** Startup-only; staging must outlive a timed-out asynchronous HAL job. */
ErrorCode mode_manager_hardware_init(void);
ErrorCode mode_manager_hardware_check(uint8_t *failed_address);
