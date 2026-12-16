/** Runtime-owned debugger. Backlog: DBG-01. */
#pragma once
#include "error_code.h"
#include <stdint.h>
/** Startup after Flow, Scheduler and Interpreter initialization. */
ErrorCode debug_control_init(void);
/** Runtime only, between turns; receives copied commands and drains notices. */
ErrorCode debug_control_round(void);

/** TOP-02: Runtime fences queued debug commands and clears old watches. */
void debug_control_reconfigure(uint8_t entering);
