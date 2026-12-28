#include "runtime_event_esp32s3.h"
#include "hal_cpu_tasks_esp32s3.h"
/**
 * @file hal_platform_services_esp32s3.c
 * @brief HAL "platform_services" on ESP32-S3 (ESP-IDF / FreeRTOS).
 *
 * Backlog: HAL-03. Manual 11 "contesti_esecuzione", section "Come si mettono
 * i contesti sul micro" (D83): the trust group decides the core.
 */
#include <stdlib.h>
#include <stdatomic.h>
#include "esp_attr.h"

#if defined(SBB_DIAG_FLASH_BOOT_META) && SBB_DIAG_FLASH_BOOT_META
#include "esp_ota_ops.h"

volatile struct
{
    int32_t error;
    uint32_t done;
    char idf_ver[32];
} sbb_flash_bootloader_meta;

_Static_assert(sizeof sbb_flash_bootloader_meta == 40, "only public bootloader version metadata");
#endif
#include "esp_heap_caps.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

#include "error_codes.h"
#include "hal_platform_services.h"
#if defined(SBB_DIAG_NATIVE_TIMER_PHASE) && SBB_DIAG_NATIVE_TIMER_PHASE
#include "native_clock_probe.h"
#endif
#include "../big_static_storage.inc"
#if defined(SBB_DIAG_PSRAM_INTEGRITY) && SBB_DIAG_PSRAM_INTEGRITY
#include "psram_integrity_esp32s3.h"
static ContextRound psramIntegrityOwner;
#endif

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
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
    [CONTEXT_SERVICE] = "services",
#endif
};

#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
/* Bound once before contexts start. Runtime alone publishes its own handle.
 * Notification index0 belongs to this HAL wait on Runtime; peripheral drivers
 * use their own worker tasks, not Runtime's notification slot. */
volatile uint32_t sbb_runtime_service_task_heap_bytes;
/* Startup-only bench snapshots; no periodic scan or SDK configuration change. */
volatile uint32_t sbb_runtime_service_internal_free;
volatile uint32_t sbb_runtime_service_internal_largest;
static HalQueue *runtime_events;
static atomic_uintptr_t runtime_receiver;
#if defined(SBB_EXPERIMENT_TIMER_NOTIFY_ONLY_WAITING) && SBB_EXPERIMENT_TIMER_NOTIFY_ONLY_WAITING
#include "deadline_notify_esp32s3.h"
static atomic_uint timerReceiverWaiting;
_Static_assert(sizeof timerReceiverWaiting == 4, "bounded timer wait handshake");
#endif
#if defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE
static atomic_uintptr_t rowTraceTasks[CONTEXT_COUNT];

uint32_t hal_row_lock_trace_context(void)
{
    uintptr_t self = (uintptr_t)xTaskGetCurrentTaskHandle();
    uint32_t meta = (uint32_t)xPortGetCoreID() << 8;

    for (unsigned i = 0; i < CONTEXT_COUNT; ++i)
    {
        if (atomic_load_explicit(&rowTraceTasks[i], memory_order_acquire) == self)
        {
            return meta | (i + 1u);
        }
    }
    uint32_t selectedFlags = (meta);
    if (hal_runtime_trace_owner())
    {
        selectedFlags |= CONTEXT_RUNTIME + 1u;
    }
    return selectedFlags;
}
#endif
#if (defined(SBB_DIAG_R2_PUBLISH_COST_TRACE) && SBB_DIAG_R2_PUBLISH_COST_TRACE) ||                 \
    (defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE)
uint8_t hal_runtime_trace_owner(void)
{
    if (xPortInIsrContext())
    {
        return 0;
    }
    uintptr_t owner = atomic_load_explicit(&runtime_receiver, memory_order_acquire);
    return owner && owner == (uintptr_t)xTaskGetCurrentTaskHandle();
}
#endif
ErrorCode hal_runtime_bind(HalQueue *queue)
{
    if (!queue)
    {
        return HAL_INVALID_PARAM;
    }
    if (runtime_events && runtime_events != queue)
    {
        return HAL_BUSY;
    }
    runtime_events = queue;
    return ERR_OK;
}

uint8_t IRAM_ATTR hal_runtime_deadline_signal(void)
{
    TaskHandle_t task = (TaskHandle_t)atomic_load_explicit(&runtime_receiver, memory_order_acquire);
    BaseType_t woken = pdFALSE;
    if (task)
    {
        (void)xTaskNotifyFromISR(task, 1u, eSetBits, &woken);
    }
    return woken == pdTRUE;
}
#if defined(SBB_EXPERIMENT_TIMER_NOTIFY_ONLY_WAITING) && SBB_EXPERIMENT_TIMER_NOTIFY_ONLY_WAITING
uint8_t platform_runtime_timer_signal(void)
{
    /* pending is already published by the core1 IRQ. The owner rechecks it
     * AFTER publishing waiting, so skipping a running owner cannot lose wake. */
    if (atomic_load_explicit(&timerReceiverWaiting, memory_order_seq_cst))
    {
        return hal_runtime_deadline_signal();
    }
    else
    {
        return 0;
    }
}
#endif
static void runtimeNotify(void)
{
    TaskHandle_t task = (TaskHandle_t)atomic_load_explicit(&runtime_receiver, memory_order_acquire);
    if (task)
    {
        (void)xTaskNotify(task, 1u, eSetBits);
    }
}
#if defined(SBB_EXPERIMENT_SAMPLER_DATA_WAKE) && SBB_EXPERIMENT_SAMPLER_DATA_WAKE
void platformRuntimeDataReady(HalQueue *queue)
{
    /* The existing notification owner/lifetime remains bound to Runtime.
     * eSetBits coalesces repeated data-ready signals without queue pressure. */
    if (queue && queue == runtime_events)
    {
        runtimeNotify();
    }
}
#endif
ErrorCode hal_runtime_receive(HalQueue *queue, void *item, uint32_t timeout_us)
{
    if (!queue || queue != runtime_events || !item)
    {
        return HAL_INVALID_PARAM;
    }
    TaskHandle_t self = xTaskGetCurrentTaskHandle();
    uintptr_t owner = atomic_load_explicit(&runtime_receiver, memory_order_acquire);
    if (owner && owner != (uintptr_t)self)
    {
        return HAL_BUSY;
    }
    atomic_store_explicit(&runtime_receiver, (uintptr_t)self, memory_order_release);
    if (xQueueReceive((QueueHandle_t)queue, item, 0) == pdTRUE)
    {
        return ERR_OK;
    }
    if (hal_deadline_pending())
    {
        return HAL_EMPTY;
    }
    TickType_t ticks;
    if (timeout_us)
    {
        ticks = (TickType_t)(((uint64_t)timeout_us * configTICK_RATE_HZ + 999999u) / 1000000u);
    }
    else
    {
        ticks = 0;
    }
    uint32_t bits = 0;
    /* Clear only on EXIT: a producer between the queue test and wait persists. */
#if defined(SBB_DIAG_R2_CAUSAL_TIMING) && SBB_DIAG_R2_CAUSAL_TIMING
    uint32_t causalBefore = (uint32_t)hal_time_us();
#endif
#if defined(SBB_EXPERIMENT_TIMER_NOTIFY_ONLY_WAITING) && SBB_EXPERIMENT_TIMER_NOTIFY_ONLY_WAITING
    if (ticks)
    {
        atomic_store_explicit(&timerReceiverWaiting, 1, memory_order_seq_cst);
        if (hal_deadline_pending())
        {
            atomic_store_explicit(&timerReceiverWaiting, 0, memory_order_seq_cst);
            return HAL_EMPTY;
        }
    }
#endif
    BaseType_t notified = xTaskNotifyWait(0, UINT32_MAX, &bits, ticks);
#if defined(SBB_EXPERIMENT_TIMER_NOTIFY_ONLY_WAITING) && SBB_EXPERIMENT_TIMER_NOTIFY_ONLY_WAITING
    if (ticks)
    {
        atomic_store_explicit(&timerReceiverWaiting, 0, memory_order_seq_cst);
    }
#endif
#if defined(SBB_DIAG_R2_CAUSAL_TIMING) && SBB_DIAG_R2_CAUSAL_TIMING
    hal_causal_receive(causalBefore, (uint32_t)hal_time_us());
#endif
    if (xQueueReceive((QueueHandle_t)queue, item, 0) == pdTRUE)
    {
        return ERR_OK;
    }
    if (notified == pdTRUE || hal_deadline_pending())
    {
        return HAL_EMPTY;
    }
    else
    {
        return HAL_TIMEOUT;
    }
}
#endif

/* Task body: call the round function forever. */
static void context_task(void *arg)
{
    ContextRound round = (ContextRound)arg;

    for (;;)
    {
        round();
#if defined(SBB_DIAG_PSRAM_INTEGRITY) && SBB_DIAG_PSRAM_INTEGRITY
        if (round == psramIntegrityOwner)
        {
            psramIntegrityRound();
        }
#endif
    }
}

/* Backlog: HAL-03. One FreeRTOS task pinned to the core of its group. */
ErrorCode hal_context_create(ContextRound round, ContextId id, ContextGroup group, uint8_t priority,
                             uint32_t stack_bytes)
{
    if (round == NULL || (unsigned)id >= CONTEXT_COUNT || (unsigned)group > GROUP_USER)
    {
        return HAL_INVALID_PARAM;
    }
#if defined(SBB_DIAG_FLASH_BOOT_META) && SBB_DIAG_FLASH_BOOT_META
    if (id == CONTEXT_SAFETY && !sbb_flash_bootloader_meta.done)
    {
        esp_bootloader_desc_t description = {0};
        esp_err_t error = esp_ota_get_bootloader_description(NULL, &description);

        for (unsigned i = 0; i < 32; ++i)
        {
            if (error == ESP_OK)
            {
                sbb_flash_bootloader_meta.idf_ver[i] = description.idf_ver[i];
            }
            else
            {
                sbb_flash_bootloader_meta.idf_ver[i] = 0;
            }
        }
        sbb_flash_bootloader_meta.error = error;
        sbb_flash_bootloader_meta.done = 1;
    }
#endif
#if defined(SBB_DIAG_PSRAM_INTEGRITY) && SBB_DIAG_PSRAM_INTEGRITY
    if (id == CONTEXT_SYSTEM)
    {
        psramIntegrityOwner = round;
    }
#endif
    BaseType_t core = group_core[group];
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
    if (id == CONTEXT_SERVICE)
    {
        core = SBB_RUNTIME_SERVICE_CORE;
    }
#endif
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
    size_t beforeService;
    if (id == CONTEXT_SERVICE)
    {
        beforeService = heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    }
    else
    {
        beforeService = 0;
    }
#endif
    TaskHandle_t handle = NULL;
    BaseType_t ok = xTaskCreatePinnedToCore(context_task,
                                            context_name[id],
                                            stack_bytes,
                                            (void *)round,
                                            tskIDLE_PRIORITY + priority,
                                            &handle,
                                            core);
#if defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE
    if (ok == pdPASS)
    {
        atomic_store_explicit(&rowTraceTasks[id], (uintptr_t)handle, memory_order_release);
    }
#endif
#if defined(SBB_DIAG_CPU_PROFILE) && SBB_DIAG_CPU_PROFILE
    _Static_assert((unsigned)CONTEXT_SAFETY == (unsigned)HAL_CPU_TASK_SAFETY &&
                       (unsigned)CONTEXT_RUNTIME == (unsigned)HAL_CPU_TASK_RUNTIME &&
                       (unsigned)CONTEXT_COMM == (unsigned)HAL_CPU_TASK_COMM &&
                       (unsigned)CONTEXT_CAN == (unsigned)HAL_CPU_TASK_CAN_APP &&
                       (unsigned)CONTEXT_SYSTEM == (unsigned)HAL_CPU_TASK_SYSTEM,
                   "Context diagnostic ID map changed");
#endif
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
    if (id == CONTEXT_SERVICE)
    {
        extern volatile uint32_t sbb_runtime_service_task_heap_bytes;
        size_t after = heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
        if (beforeService > after)
        {
            sbb_runtime_service_task_heap_bytes = (uint32_t)(beforeService - after);
        }
        else
        {
            sbb_runtime_service_task_heap_bytes = 0;
        }
        sbb_runtime_service_internal_free = (uint32_t)after;
        sbb_runtime_service_internal_largest =
            (uint32_t)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
        /* Context role5 must NOT overwrite the existing I2C diagnostic task5.
         * Total per-core accounting includes this worker through idle counts. */
    }
    else
#endif
        if (ok == pdPASS)
    {
        SBB_CPU_TASK_REGISTER((unsigned)id, handle);
    }
    if (ok == pdPASS)
    {
        return ERR_OK;
    }
    else
    {
        return SYS_OUT_OF_MEMORY;
    }
}

/* Backlog: HAL-03. HalQueue* is a FreeRTOS QueueHandle_t. */
ErrorCode hal_queue_create(uint16_t slots, uint16_t item_size, HalQueue **queue)
{
    if (slots == 0 || item_size == 0 || queue == NULL)
    {
        return HAL_INVALID_PARAM;
    }
    QueueHandle_t q = xQueueCreate(slots, item_size);
    if (q == NULL)
    {
        return SYS_OUT_OF_MEMORY;
    }
    *queue = (HalQueue *)q;
    return ERR_OK;
}

/* Backlog: HAL-03. Also valid inside an interrupt. */
ErrorCode hal_queue_send(HalQueue *queue, const void *item)
{
    if (queue == NULL || item == NULL)
    {
        return HAL_INVALID_PARAM;
    }
    BaseType_t ok;
    if (xPortInIsrContext())
    {
        BaseType_t woken = pdFALSE;
        ok = xQueueSendFromISR((QueueHandle_t)queue, item, &woken);
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
        if (queue == runtime_events && hal_runtime_deadline_signal())
        {
            woken = pdTRUE;
        }
#endif
        if (woken)
        {
            portYIELD_FROM_ISR();
        }
    }
    else
    {
        ok = xQueueSend((QueueHandle_t)queue, item, 0);
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
        if (queue == runtime_events)
        {
            runtimeNotify(); /* Full is already readable. */
        }
#endif
    }
    if (ok == pdTRUE)
    {
        return ERR_OK;
    }
    else
    {
        return HAL_QUEUE_FULL;
    }
}

/* Backlog: HAL-03. timeout_us rounded up to whole ticks. */
ErrorCode hal_queue_receive(HalQueue *queue, void *item, uint32_t timeout_us)
{
    if (queue == NULL || item == NULL)
    {
        return HAL_INVALID_PARAM;
    }
    TickType_t ticks = 0;
    if (timeout_us > 0)
    {
        ticks = (TickType_t)(((uint64_t)timeout_us * configTICK_RATE_HZ + 999999u) / 1000000u);
        if (ticks == 0)
        {
            ticks = 1;
        }
    }
    if (xQueueReceive((QueueHandle_t)queue, item, ticks) == pdTRUE)
    {
        return ERR_OK;
    }
    else
    {
        return HAL_TIMEOUT;
    }
}

/* Backlog: HAL-03. HalLock* is a FreeRTOS mutex. */
ErrorCode hal_lock_create(HalLock **lock)
{
    if (lock == NULL)
    {
        return HAL_INVALID_PARAM;
    }
    SemaphoreHandle_t m = xSemaphoreCreateMutex();
    if (m == NULL)
    {
        return SYS_OUT_OF_MEMORY;
    }
    *lock = (HalLock *)m;
    return ERR_OK;
}

ErrorCode hal_lock(HalLock *lock)
{
    if (lock == NULL)
    {
        return HAL_INVALID_PARAM;
    }
#if defined(SBB_DIAG_DEADLINE_TRACE) && SBB_DIAG_DEADLINE_TRACE &&                                 \
    (!defined(SBB_DIAG_R2_LATENCY_LIGHT) || !SBB_DIAG_R2_LATENCY_LIGHT)
    HalDeadlineLockSample sample = {0};
    if (xPortGetCoreID() == 1
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
        && atomic_load_explicit(&runtime_receiver, memory_order_acquire) ==
               (uintptr_t)xTaskGetCurrentTaskHandle()
#endif
    )
    {
        hal_deadline_trace_lock_begin(&sample);
    }
#endif
#if defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE
    hal_row_lock_trace_take_begin(lock, (uint32_t)(uintptr_t)__builtin_return_address(0));
    BaseType_t taken = xSemaphoreTake((SemaphoreHandle_t)lock, portMAX_DELAY);
    hal_row_lock_trace_take_end(
        lock, (uint32_t)(uintptr_t)__builtin_return_address(0), taken == pdTRUE);
#else
    xSemaphoreTake((SemaphoreHandle_t)lock, portMAX_DELAY);
#endif
#if defined(SBB_DIAG_DEADLINE_TRACE) && SBB_DIAG_DEADLINE_TRACE &&                                 \
    (!defined(SBB_DIAG_R2_LATENCY_LIGHT) || !SBB_DIAG_R2_LATENCY_LIGHT)
    if (sample.active)
    {
        hal_deadline_trace_lock_end(
            &sample, (uint32_t)(uintptr_t)lock, (uint32_t)(uintptr_t)__builtin_return_address(0));
    }
#endif
    return ERR_OK;
}

ErrorCode hal_try_lock(HalLock *lock)
{
    if (!lock || xPortInIsrContext())
    {
        return HAL_INVALID_PARAM;
    }
#if defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE
    hal_row_lock_trace_take_begin(lock, (uint32_t)(uintptr_t)__builtin_return_address(0));
#endif
    BaseType_t taken = xSemaphoreTake((SemaphoreHandle_t)lock, 0);
#if defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE
    hal_row_lock_trace_take_end(
        lock, (uint32_t)(uintptr_t)__builtin_return_address(0), taken == pdTRUE);
#endif
    if (taken == pdTRUE)
    {
        return ERR_OK;
    }
    else
    {
        return HAL_BUSY;
    }
}

ErrorCode hal_unlock(HalLock *lock)
{
    if (lock == NULL)
    {
        return HAL_INVALID_PARAM;
    }
#if defined(SBB_DIAG_R2_ROW_LOCK_TRACE) && SBB_DIAG_R2_ROW_LOCK_TRACE
    hal_row_lock_trace_unlock(lock);
#endif
    xSemaphoreGive((SemaphoreHandle_t)lock);
    return ERR_OK;
}

/* Backlog: HAL-03. Large memory from PSRAM, released by hal_big_free. */
ErrorCode hal_big_alloc(uint32_t size, void **ptr)
{
    if (ptr == NULL || size == 0)
    {
        return HAL_INVALID_PARAM;
    }
    *ptr = heap_caps_calloc(1, size, MALLOC_CAP_SPIRAM);
    if (*ptr != NULL)
    {
        return ERR_OK;
    }
    else
    {
        return SYS_OUT_OF_MEMORY;
    }
}

/* Backlog: HAL-03. */
uint64_t hal_time_us(void)
{
#if defined(SBB_DIAG_NATIVE_TIMER_PHASE) && SBB_DIAG_NATIVE_TIMER_PHASE
    if (nativeClockProbeOwner())
    {
        uint32_t before = hal_native_timer_cycles();
        uint64_t value = (uint64_t)esp_timer_get_time();
        uint32_t after = hal_native_timer_cycles();
        NativeClockRead *read = &sbb_native_clock_ring[(sbb_native_clock_cursor - 1u) & 31u];
        read->callerBegin = before;
        read->callerEnd = after;
        read->callerPc = (uint32_t)(uintptr_t)__builtin_return_address(0);
        return value;
    }
#endif
    return (uint64_t)esp_timer_get_time();
}

static void timerCallback(void *arg)
{
    HalCompletion tick = {HAL_OPERATION_TIMER, ERR_OK, 0};
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
    (void)hal_queue_send((HalQueue *)arg, &tick); /* Also wakes a bound Runtime. */
#else
    (void)xQueueSend((QueueHandle_t)arg, &tick, 0); /* queue full: tick lost */
#endif
}

/* Backlog: HAL-03. Periodic esp_timer sending HAL_OPERATION_TIMER. */
ErrorCode hal_timer_start(uint32_t period_us, HalQueue *queue)
{
    if (period_us == 0 || queue == NULL)
    {
        return HAL_INVALID_PARAM;
    }
    const esp_timer_create_args_t args = {
        .callback = timerCallback,
        .arg = queue,
        .dispatch_method = ESP_TIMER_TASK,
        .name = "hal_timer",
    };
    esp_timer_handle_t timer;
    if (esp_timer_create(&args, &timer) != ESP_OK)
    {
        return SYS_OUT_OF_MEMORY;
    }
    if (esp_timer_start_periodic(timer, period_us) != ESP_OK)
    {
        /* A fresh inactive handle is still ours when start is refused. */
        (void)esp_timer_delete(timer);
        return HAL_IO;
    }
    return ERR_OK;
}

/* PRG-02. */
ErrorCode hal_big_free(void *ptr)
{
    if (bigStaticReserved(ptr))
    {
        return HAL_INVALID_PARAM;
    }
    if (!ptr)
    {
        return HAL_INVALID_PARAM;
    }
    heap_caps_free(ptr);
    return ERR_OK;
}

ErrorCode hal_queue_wait_startup(HalQueue *queue, void *item, uint32_t timeout_us)
{
    return hal_queue_receive(queue, item, timeout_us);
}

/* PRG-02: unlike taskYIELD, this also lets lower-priority System run. */
void hal_context_cooperate(void)
{
    vTaskDelay(1);
}
