/** Row-state LED rendering, system context, 50 Hz. Backlog: LED-01. */
#pragma once
#include "error_code.h"
#include "hal_types.h"
ErrorCode led_manager_init(HalQueue *system_queue);
/** Settings/NVS reads belong to init or comm, not the system round. */
ErrorCode led_manager_reload(void);
ErrorCode led_manager_round(void);
ErrorCode led_manager_on_completion(const HalCompletion *completion);

#include "sbb_types.h"
/** LED-02: thread-safe mode snapshot; System owns the actual LED transfer. */
ErrorCode led_manager_show_mode(BoardMode mode, uint8_t percent);
