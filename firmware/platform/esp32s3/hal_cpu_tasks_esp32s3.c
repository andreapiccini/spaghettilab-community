#include "hal_system.h"
#include "error_codes.h"
#if defined(SBB_DIAG_CPU_PROFILE) && SBB_DIAG_CPU_PROFILE &&                                       \
    (!defined(SBB_DIAG_CPU_SKIP_TASKS) || !SBB_DIAG_CPU_SKIP_TASKS)
#include <stdatomic.h>
#include <string.h>
#include "esp_timer.h"
#include "hal_cpu_tasks_esp32s3.h"

_Static_assert(sizeof(configRUN_TIME_COUNTER_TYPE) == 4,
               "Task profile budget requires audited 32-bit SDK counters");
/* SDK/GCC reports pointer atomics as sometimes lock-free, as it also does
 * for existing firmware atomics. Keep standard acquire/release semantics;
 * CAS is startup-only, no spin loop or new lock/heap is introduced here. */
_Static_assert(sizeof(TaskHandle_t) == 4, "Task profile registry budget assumes 32-bit handles");
static _Atomic(TaskHandle_t) handles[HAL_CPU_TASK_COUNT];
static atomic_uint conflicts;
/* Only Health/System owns previous/primed/last. Registry entries are immutable. */
static configRUN_TIME_COUNTER_TYPE previous[HAL_CPU_TASK_COUNT];
static uint64_t last;
static uint16_t primed;

void hal_cpu_task_register_private(unsigned id, TaskHandle_t handle)
{
    if (id >= HAL_CPU_TASK_COUNT || !handle)
    {
        atomic_store(&conflicts, 1);
        return;
    }
    TaskHandle_t expected = NULL;
    if (!atomic_compare_exchange_strong_explicit(
            &handles[id], &expected, handle, memory_order_acq_rel, memory_order_acquire) &&
        expected != handle)
    {
        atomic_store(&conflicts, 1);
    }
}

static void registerSdkTasks(void)
{
    /* These SDK service tasks live until reset. Never look up either "can". */
    if (!atomic_load_explicit(&handles[HAL_CPU_TASK_ESP_TIMER], memory_order_acquire))
    {
        TaskHandle_t task = xTaskGetHandle("esp_timer");
        if (task)
        {
            hal_cpu_task_register_private(HAL_CPU_TASK_ESP_TIMER, task);
        }
    }
    if (!atomic_load_explicit(&handles[HAL_CPU_TASK_TIMER_SERVICE], memory_order_acquire))
    {
        TaskHandle_t task = xTaskGetHandle(configTIMER_SERVICE_TASK_NAME);
        if (task)
        {
            hal_cpu_task_register_private(HAL_CPU_TASK_TIMER_SERVICE, task);
        }
    }
}

ErrorCode hal_cpu_tasks_profile_read(HalCpuTasksSnapshot *snapshot)
{
    if (!snapshot)
    {
        return HAL_INVALID_PARAM;
    }
    registerSdkTasks();
    uint64_t now = (uint64_t)esp_timer_get_time();
    uint64_t span = now - last;
    HalCpuTasksSnapshot next = {.elapsed_us = span};
    uint8_t invalid = atomic_load(&conflicts) != 0 || (last && (now <= last || span > UINT32_MAX));

    for (unsigned id = 0; id < HAL_CPU_TASK_COUNT; ++id)
    {
        next.tasks[id].core = -1;
        TaskHandle_t handle = atomic_load_explicit(&handles[id], memory_order_acquire);
        if (!handle)
        {
            continue;
        }
        TaskStatus_t info;
        vTaskGetInfo(handle, &info, pdFALSE, eInvalid); /* No stack scanning. */
        configRUN_TIME_COUNTER_TYPE counter = info.ulRunTimeCounter;
        configRUN_TIME_COUNTER_TYPE delta = counter - previous[id];
        previous[id] = counter;
        next.tasks[id].state = HAL_CPU_TASK_PRIMING;
        if (primed & (1u << id))
        {
            next.tasks[id].state = HAL_CPU_TASK_VALID;
            next.tasks[id].cpu_us = delta;
            if (last && (uint64_t)delta > span)
            {
                invalid = 1;
            }
        }
        primed |= (uint16_t)(1u << id);
        if (id <= HAL_CPU_TASK_LED || id == HAL_CPU_TASK_FW)
        {
            if (id == HAL_CPU_TASK_RUNTIME)
            {
                next.tasks[id].core = 1;
            }
            else
            {
                next.tasks[id].core = 0;
            }
        }
#if configTASKLIST_INCLUDE_COREID == 1
        else if (info.xCoreID == 0 || info.xCoreID == 1)
        {
            next.tasks[id].core = (int8_t)info.xCoreID;
        }
#endif
    }
    uint8_t first = last == 0;
    last = now;
    if (invalid)
    {
        primed = 0;
        return HAL_IO;
    }
    if (first)
    {
        return HAL_BUSY;
    }
    *snapshot = next;
    return ERR_OK;
}
#else
ErrorCode hal_cpu_tasks_profile_read(HalCpuTasksSnapshot *snapshot)
{
    if (snapshot)
    {
        return HAL_NOT_SUPPORTED;
    }
    else
    {
        return HAL_INVALID_PARAM;
    }
}
#endif
