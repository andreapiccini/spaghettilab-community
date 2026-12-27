#pragma once
#if defined(SBB_DIAG_CPU_PROFILE) && SBB_DIAG_CPU_PROFILE
#include "hal_system.h" /* IDs remain visible to the context-map assertion. */
#endif
#if defined(SBB_DIAG_CPU_PROFILE) && SBB_DIAG_CPU_PROFILE &&                                       \
    (!defined(SBB_DIAG_CPU_SKIP_TASKS) || !SBB_DIAG_CPU_SKIP_TASKS)
#include "hal_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
/* Platform-private, task context, write once after successful creation/init.
 * Registered task lifetime must extend to reset. No deleted/failed-init task. */
void hal_cpu_task_register_private(unsigned id, TaskHandle_t handle);
#define SBB_CPU_TASK_REGISTER(id, handle) hal_cpu_task_register_private((id), (handle))
#else
#define SBB_CPU_TASK_REGISTER(id, handle) ((void)0)
#endif
