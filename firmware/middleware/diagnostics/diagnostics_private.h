#pragma once
#include "diagnostics.h"
#include "hal_platform_services.h"
ErrorCode diagnostics_black_box_open(HalLock *lock, uint32_t boot_count);
/** Caller holds the diagnostics lock. No flash writes here. */
void diagnostics_black_box_append(const LogRecord *record);

/** Startup only: forget stale handles before allocation can fail. */
void diagnostics_black_box_forget(void);
