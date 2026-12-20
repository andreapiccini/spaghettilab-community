#pragma once
#if defined(SBB_DIAG_VM_TIMING) && SBB_DIAG_VM_TIMING
#include "error_code.h"
#include <stdint.h>
void vm_timing_probe_init(void);
void vm_timing_probe_wait(uint32_t requested);
void vm_timing_probe_return(ErrorCode result);
void vm_timing_probe_scheduler(void);
void vm_timing_probe_end(void);
#endif
