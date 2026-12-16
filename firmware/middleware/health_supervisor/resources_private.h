#pragma once
#include "error_code.h"
ErrorCode health_resources_init(void);
/** System context only. Resource pressure never initiates a watchdog reset. */
ErrorCode health_resources_round(void);
