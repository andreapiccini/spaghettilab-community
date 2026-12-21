#include "hal_cpu_tasks_esp32s3.h"
/**
 * @file hal_platform_services_esp32s3.c
 * @brief HAL "platform_services" on ESP32-S3 (ESP-IDF / FreeRTOS).
 *
 * Backlog: HAL-03. Manual 11 "contesti_esecuzione", section "Come si mettono
 * i contesti sul micro" (D83): the trust group decides the core.
 */
#include <stdlib.h>

#include "esp_heap_caps.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

#include "error_codes.h"
#include "hal_platform_services.h"

/* Trust group -> core (D83): system on core 0, user programs on core 1. */
static const BaseType_t group_core[] = {
    [GROUP_SYSTEM] = 0,
    [GROUP_USER] = 1,
};

static const char *const context_name[CONTEXT_COUNT] = {
    [CONTEXT_SAFETY] = "safety",
    [CONTEXT_RUNTIME] = "runtime",
    [CONTEXT_COMM] = "comm",
    [CONTEXT_CAN] = "can",
    [CONTEXT_SYSTEM] = "system",
};

/* Task body: call the round function forever. */
static void context_task(void *arg)
{
    ContextRound round = (ContextRound)arg;
    for (;;) {
        round();
    }
}

/* Backlog: HAL-03. One FreeRTOS task pinned to the core of its group. */
ErrorCode hal_context_create(ContextRound round, ContextId id,
                             ContextGroup group, uint8_t priority,
                             uint32_t stack_bytes)
{
    if (round == NULL || (unsigned)id >= CONTEXT_COUNT ||
        (unsigned)group > GROUP_USER) {
        return HAL_INVALID_PARAM;
    }
    TaskHandle_t handle = NULL;
    BaseType_t ok = xTaskCreatePinnedToCore(
        context_task, context_name[id], stack_bytes, (void *)round,
        tskIDLE_PRIORITY + priority, &handle, group_core[group]);
#if defined(SBB_DIAG_CPU_PROFILE) && SBB_DIAG_CPU_PROFILE
    _Static_assert((unsigned)CONTEXT_SAFETY==(unsigned)HAL_CPU_TASK_SAFETY && (unsigned)CONTEXT_RUNTIME==(unsigned)HAL_CPU_TASK_RUNTIME &&
        (unsigned)CONTEXT_COMM==(unsigned)HAL_CPU_TASK_COMM && (unsigned)CONTEXT_CAN==(unsigned)HAL_CPU_TASK_CAN_APP &&
        (unsigned)CONTEXT_SYSTEM==(unsigned)HAL_CPU_TASK_SYSTEM,"Context diagnostic ID map changed");
#endif
    if(ok==pdPASS)SBB_CPU_TASK_REGISTER((unsigned)id,handle);
    return ok == pdPASS ? ERR_OK : SYS_OUT_OF_MEMORY;
}

/* Backlog: HAL-03. HalQueue* is a FreeRTOS QueueHandle_t. */
ErrorCode hal_queue_create(uint16_t slots, uint16_t item_size,
                           HalQueue **queue)
{
    if (slots == 0 || item_size == 0 || queue == NULL) {
        return HAL_INVALID_PARAM;
    }
    QueueHandle_t q = xQueueCreate(slots, item_size);
    if (q == NULL) {
        return SYS_OUT_OF_MEMORY;
    }
    *queue = (HalQueue *)q;
    return ERR_OK;
}

/* Backlog: HAL-03. Also valid inside an interrupt. */
ErrorCode hal_queue_send(HalQueue *queue, const void *item)
{
    if (queue == NULL || item == NULL) {
        return HAL_INVALID_PARAM;
    }
    BaseType_t ok;
    if (xPortInIsrContext()) {
        BaseType_t woken = pdFALSE;
        ok = xQueueSendFromISR((QueueHandle_t)queue, item, &woken);
        if (woken) {
            portYIELD_FROM_ISR();
        }
    } else {
        ok = xQueueSend((QueueHandle_t)queue, item, 0);
    }
    return ok == pdTRUE ? ERR_OK : HAL_QUEUE_FULL;
}

/* Backlog: HAL-03. timeout_us rounded up to whole ticks. */
ErrorCode hal_queue_receive(HalQueue *queue, void *item, uint32_t timeout_us)
{
    if (queue == NULL || item == NULL) {
        return HAL_INVALID_PARAM;
    }
    TickType_t ticks = 0;
    if (timeout_us > 0) {
        ticks = (TickType_t)(((uint64_t)timeout_us * configTICK_RATE_HZ + 999999u) / 1000000u);
        if (ticks == 0) {
            ticks = 1;
        }
    }
    return xQueueReceive((QueueHandle_t)queue, item, ticks) == pdTRUE
               ? ERR_OK
               : HAL_TIMEOUT;
}

/* Backlog: HAL-03. HalLock* is a FreeRTOS mutex. */
ErrorCode hal_lock_create(HalLock **lock)
{
    if (lock == NULL) {
        return HAL_INVALID_PARAM;
    }
    SemaphoreHandle_t m = xSemaphoreCreateMutex();
    if (m == NULL) {
        return SYS_OUT_OF_MEMORY;
    }
    *lock = (HalLock *)m;
    return ERR_OK;
}

ErrorCode hal_lock(HalLock *lock)
{
    if (lock == NULL) {
        return HAL_INVALID_PARAM;
    }
#if defined(SBB_DIAG_DEADLINE_TRACE) && SBB_DIAG_DEADLINE_TRACE
    HalDeadlineLockSample sample={0};
    if(xPortGetCoreID()==1)hal_deadline_trace_lock_begin(&sample);
#endif
    xSemaphoreTake((SemaphoreHandle_t)lock, portMAX_DELAY);
#if defined(SBB_DIAG_DEADLINE_TRACE) && SBB_DIAG_DEADLINE_TRACE
    if(sample.active)hal_deadline_trace_lock_end(&sample,(uint32_t)(uintptr_t)lock,
        (uint32_t)(uintptr_t)__builtin_return_address(0));
#endif
    return ERR_OK;
}

ErrorCode hal_unlock(HalLock *lock)
{
    if (lock == NULL) {
        return HAL_INVALID_PARAM;
    }
    xSemaphoreGive((SemaphoreHandle_t)lock);
    return ERR_OK;
}

/* Backlog: HAL-03. Large memory from PSRAM, released by hal_big_free. */
ErrorCode hal_big_alloc(uint32_t size, void **ptr)
{
    if (ptr == NULL || size == 0) {
        return HAL_INVALID_PARAM;
    }
    *ptr = heap_caps_calloc(1, size, MALLOC_CAP_SPIRAM);
    return *ptr != NULL ? ERR_OK : SYS_OUT_OF_MEMORY;
}

/* Backlog: HAL-03. */
uint64_t hal_time_us(void)
{
    return (uint64_t)esp_timer_get_time();
}

static void timer_callback(void *arg)
{
    HalCompletion tick = {HAL_OPERATION_TIMER, ERR_OK, 0};
    (void)xQueueSend((QueueHandle_t)arg, &tick, 0); /* queue full: tick lost */
}

/* Backlog: HAL-03. Periodic esp_timer sending HAL_OPERATION_TIMER. */
ErrorCode hal_timer_start(uint32_t period_us, HalQueue *queue)
{
    if (period_us == 0 || queue == NULL) {
        return HAL_INVALID_PARAM;
    }
    const esp_timer_create_args_t args = {
        .callback = timer_callback,
        .arg = queue,
        .dispatch_method = ESP_TIMER_TASK,
        .name = "hal_timer",
    };
    esp_timer_handle_t timer;
    if (esp_timer_create(&args, &timer) != ESP_OK) {
        return SYS_OUT_OF_MEMORY;
    }
    if (esp_timer_start_periodic(timer, period_us) != ESP_OK) {
        /* A fresh inactive handle is still ours when start is refused. */
        (void)esp_timer_delete(timer);
        return HAL_IO;
    }
    return ERR_OK;
}

/* PRG-02. */
ErrorCode hal_big_free(void *ptr)
{
    if (!ptr) return HAL_INVALID_PARAM;
    heap_caps_free(ptr);return ERR_OK;
}

ErrorCode hal_queue_wait_startup(HalQueue *queue,void *item,uint32_t timeout_us)
{
    return hal_queue_receive(queue,item,timeout_us);
}

/* PRG-02: unlike taskYIELD, this also lets lower-priority System run. */
void hal_context_cooperate(void) {vTaskDelay(1);}
