/** Runtime watchpoint helpers. Backlog: DBG-04. */
#pragma once
#include "flow.pb.h"
#include "error_code.h"
ErrorCode debug_watch_init(void);
ErrorCode debug_watch_add(const sbb_Watchpoint *request, uint32_t epoch, uint32_t program,
                          uint32_t vm, uint32_t *id, uint32_t *generation);
ErrorCode debug_watch_remove(uint32_t id);
void debug_watch_clear(void);
void debug_watch_round(void);

ErrorCode debug_schedule_boundary(void);

uint8_t debug_watch_runtime_idle(void);
