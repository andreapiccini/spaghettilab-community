#include "hal_cpu_tasks_esp32s3.h"
#include <string.h>
#include "hal_storage.h"
#include "error_codes.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
/* Private backend primitive: only the ownership engine may invoke it. */
ErrorCode storage_boot_select_private(uint8_t slot, uint8_t trial);

static ErrorCode bootSelect(uint8_t slot, uint8_t trial)
{
    return storage_boot_select_private(slot, trial);
}

/* DEC-OTA-FINALIZE-20261216: lazy persistent worker, <=5KiB internal budget.
 * Sleeping between jobs avoids repeated allocation and Idle-task reclamation. */
#include "../storage_core/finalize.inc"
static TaskHandle_t finalize_worker;

static void finalizeTask(void *unused)
{
    (void)unused;
    SBB_CPU_TASK_REGISTER(HAL_CPU_TASK_FW, xTaskGetCurrentTaskHandle());

    for (;;)
    {
        (void)ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        finalizeExecute();
    }
}

static ErrorCode finalizeEnsureWorker(void)
{
    if (finalize_worker)
    {
        return ERR_OK;
    }
#if defined(SBB_EXPERIMENT_R2_FINALIZE_BACKGROUND) && SBB_EXPERIMENT_R2_FINALIZE_BACKGROUND
    /* A CPU-bound SDK verification must not starve the priority2 R2 heartbeat.
     * The SDK job, protections, stack, core and 30s owner deadline stay intact. */
    const unsigned priority = 1;
#else
    const unsigned priority = 3;
#endif
    if (xTaskCreatePinnedToCore(
            finalizeTask, "hal_fw", 4096, NULL, priority, &finalize_worker, 0) == pdPASS)
    {
        return ERR_OK;
    }
    else
    {
        return SYS_OUT_OF_MEMORY;
    }
}

static void finalizeNotify(void)
{
    xTaskNotifyGive(finalize_worker);
}

static void finalizeProgress(void)
{
} /* Comm never executes SDK finalization. */
