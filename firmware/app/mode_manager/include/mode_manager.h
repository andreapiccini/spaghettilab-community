/** SYS-01/SYS-03: startup/Comm owns transitions; current() is a locked snapshot. */
#pragma once
#include "error_code.h"
#include "sbb_types.h"
ErrorCode mode_manager_init(void);
ErrorCode mode_manager_boot(void);
/** Embedded/local fixture: process safe flag but do not load a saved slot. */
ErrorCode mode_manager_boot_local(void);
ErrorCode mode_manager_current(BoardMode *mode);
/** Lifecycle callers must first quiesce hardware/VM for non-running modes. */
ErrorCode mode_manager_request(BoardMode mode);
ErrorCode mode_manager_round(void);

/** TOP-02 startup only: malformed saved topology keeps code dormant in Safe. */
void mode_manager_set_topology_error(ErrorCode error);
