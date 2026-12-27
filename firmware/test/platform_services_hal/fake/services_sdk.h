#pragma once
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#define ESP_OK 0
#define ESP_FAIL -1
#define pdPASS 1
#define pdTRUE 1
#define pdFALSE 0
#define configTICK_RATE_HZ 1000u
#define pdMS_TO_TICKS(n) (n)
#define tskIDLE_PRIORITY 0
#define portMAX_DELAY UINT32_MAX
#define portYIELD_FROM_ISR() ((void)0)
#define MALLOC_CAP_SPIRAM 1
#define MALLOC_CAP_INTERNAL 2
#define MALLOC_CAP_8BIT 4
#define ESP_TIMER_TASK 0
typedef int BaseType_t;
typedef unsigned UBaseType_t;
typedef uint32_t TickType_t;
typedef void *TaskHandle_t;
typedef void *QueueHandle_t;
typedef void *SemaphoreHandle_t;
typedef void (*TaskFunction_t)(void *);
typedef void *esp_timer_handle_t;

typedef enum
{
    eSetBits
} eNotifyAction;

typedef struct
{
    void (*callback)(void *);
    void *arg;
    int dispatch_method;
    const char *name;
} esp_timer_create_args_t;

int esp_timer_create(const esp_timer_create_args_t *, esp_timer_handle_t *);
int esp_timer_start_periodic(esp_timer_handle_t, uint64_t);
int esp_timer_delete(esp_timer_handle_t);
int64_t esp_timer_get_time(void);
BaseType_t xQueueSend(QueueHandle_t, const void *, TickType_t);
BaseType_t xQueueReceive(QueueHandle_t, void *, TickType_t);
TaskHandle_t xTaskGetCurrentTaskHandle(void);
BaseType_t xTaskNotify(TaskHandle_t, uint32_t, eNotifyAction);
BaseType_t xTaskNotifyFromISR(TaskHandle_t, uint32_t, eNotifyAction, BaseType_t *);
BaseType_t xTaskNotifyWait(uint32_t, uint32_t, uint32_t *, TickType_t);
size_t heap_caps_get_free_size(unsigned);
size_t heap_caps_get_largest_free_block(unsigned);

static inline QueueHandle_t xQueueCreate(unsigned n, unsigned size)
{
    (void)n;
    (void)size;
    return (void *)1;
}

static inline BaseType_t xQueueSendFromISR(QueueHandle_t q, const void *p, BaseType_t *wake)
{
    *wake = 0;
    return xQueueSend(q, p, 0);
}

static inline BaseType_t xPortInIsrContext(void)
{
    return 0;
}

static inline SemaphoreHandle_t xSemaphoreCreateMutex(void)
{
    return (void *)2;
}

static inline BaseType_t xSemaphoreTake(SemaphoreHandle_t h, TickType_t t)
{
    (void)h;
    (void)t;
    return 1;
}

static inline BaseType_t xSemaphoreGive(SemaphoreHandle_t h)
{
    (void)h;
    return 1;
}

static inline BaseType_t xTaskCreatePinnedToCore(TaskFunction_t fn, const char *name,
                                                 uint32_t stack, void *arg, UBaseType_t priority,
                                                 TaskHandle_t *out, BaseType_t core)
{
    (void)fn;
    (void)name;
    (void)stack;
    (void)arg;
    (void)priority;
    (void)core;
    *out = (void *)3;
    return pdPASS;
}

static inline void vTaskDelay(TickType_t t)
{
    (void)t;
}

static inline void *heap_caps_calloc(size_t n, size_t size, int cap)
{
    (void)cap;
    return calloc(n, size);
}

static inline void heap_caps_free(void *p)
{
    free(p);
}
