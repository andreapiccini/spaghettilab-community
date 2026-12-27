#pragma once
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "hal_comm.h"
typedef int esp_err_t;
#define ESP_OK 0
#define ESP_FAIL -1
#define ESP_ERR_NO_MEM -2
#define MALLOC_CAP_INTERNAL 1
#define MALLOC_CAP_8BIT 2
#define IRAM_ATTR
#define portMUX_INITIALIZER_UNLOCKED 0
typedef int portMUX_TYPE;
#define portENTER_CRITICAL(x) ((void)(x))
#define portEXIT_CRITICAL(x) ((void)(x))
#define portENTER_CRITICAL_ISR(x) ((void)(x))
#define portEXIT_CRITICAL_ISR(x) ((void)(x))
typedef int BaseType_t;
typedef void *TaskHandle_t;
typedef void *QueueHandle_t;
typedef int StaticSemaphore_t;
typedef void *SemaphoreHandle_t;
#define pdFALSE 0
#define pdTRUE 1
#define pdPASS 1
#define tskIDLE_PRIORITY 0
#define portMAX_DELAY UINT32_MAX
#define pdMS_TO_TICKS(x) (x)
static uint64_t fakeNow;
static int fakeHeapError;
static int fakeNewError;
static int fakeAborts;
static int fakeNotify;
static int fakeRecover;
static int fakeTransmits;
static int fakeSendError;
static int fakeQueueFull;
static int fakeReceived;
static CanFrame fakeDelivered;

static int64_t esp_timer_get_time(void)
{
    return (int64_t)fakeNow;
}

static inline void *heap_caps_calloc(size_t count, size_t size, int flags)
{
    assert(flags == (MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
    if (fakeHeapError)
    {
        return NULL;
    }
    else
    {
        return calloc(count, size);
    }
}

static inline TaskHandle_t xTaskGetCurrentTaskHandle(void)
{
    return (void *)1;
}

static inline void vTaskNotifyGiveFromISR(TaskHandle_t task, BaseType_t *wake)
{
    assert(task);
    fakeNotify++;
    *wake = pdTRUE;
}

static inline void xTaskNotifyGive(TaskHandle_t task)
{
    assert(task);
    fakeNotify++;
}

static inline uint32_t ulTaskNotifyTake(int clear, uint32_t ticks)
{
    (void)clear;
    (void)ticks;
    return 0;
}

static inline SemaphoreHandle_t xSemaphoreCreateBinaryStatic(StaticSemaphore_t *storage)
{
    return storage;
}

static inline int xSemaphoreGive(SemaphoreHandle_t sem)
{
    (void)sem;
    return pdTRUE;
}

static inline int xSemaphoreTake(SemaphoreHandle_t sem, uint32_t ticks)
{
    (void)sem;
    (void)ticks;
    return pdTRUE;
}

static inline void vTaskDelay(uint32_t ticks)
{
    (void)ticks;
}

static inline void vTaskDelete(TaskHandle_t task)
{
    (void)task;
}

static inline int xTaskCreatePinnedToCore(void (*fn)(void *), const char *name, int stack,
                                          void *arg, int priority, TaskHandle_t *task, int core)
{
    (void)fn;
    (void)name;
    (void)arg;
    assert(stack == 4096 && priority == 3 && core == 0);
    *task = (void *)1;
    return pdPASS;
}

static inline int xQueueSendFromISR(QueueHandle_t queue, const void *frame, BaseType_t *wake)
{
    assert(queue);
    if (fakeQueueFull)
    {
        return pdFALSE;
    }
    memcpy(&fakeDelivered, frame, sizeof fakeDelivered);
    fakeReceived++;
    *wake = pdTRUE;
    return pdTRUE;
}

typedef enum
{
    TWAI_ERROR_ACTIVE,
    TWAI_ERROR_WARNING,
    TWAI_ERROR_PASSIVE,
    TWAI_ERROR_BUS_OFF
} twai_error_state_t;

typedef struct
{
    uint32_t id;
    uint16_t dlc;
    uint8_t ide;
    uint8_t rtr;
} twai_frame_header_t;

typedef struct
{
    twai_frame_header_t header;
    uint8_t *buffer;
    size_t buffer_len;
} twai_frame_t;

typedef struct
{
    bool is_tx_success;
    const twai_frame_t *done_tx_frame;
} twai_tx_done_event_data_t;

typedef struct
{
    int unused;
} twai_rx_done_event_data_t;

typedef struct
{
    twai_error_state_t old_sta;
    twai_error_state_t new_sta;
} twai_state_change_event_data_t;
struct FakeNode;
typedef struct FakeNode *twai_node_handle_t;

typedef struct
{
    bool (*on_rx_done)(twai_node_handle_t, const twai_rx_done_event_data_t *, void *);
    bool (*on_tx_done)(twai_node_handle_t, const twai_tx_done_event_data_t *, void *);
    bool (*on_state_change)(twai_node_handle_t, const twai_state_change_event_data_t *, void *);
} twai_event_callbacks_t;

typedef struct
{
    struct
    {
        int tx;
        int rx;
        int quanta_clk_out;
        int bus_off_indicator;
    } io_cfg;

    struct
    {
        int bitrate;
    } bit_timing;

    int fail_retry_cnt;
    int tx_queue_depth;

    struct
    {
        int no_receive_rtr;
    } flags;
} twai_onchip_node_config_t;

typedef struct
{
    uint32_t id;
    uint32_t mask;
    bool is_ext;
} twai_mask_filter_config_t;

typedef struct
{
    twai_error_state_t state;
} twai_node_status_t;

static struct FakeNode
{
    twai_event_callbacks_t callbacks;
    const twai_frame_t *current;
    twai_error_state_t state;
} fake_node;

static twai_frame_t fakeRx;

static inline int twai_new_node_onchip(const twai_onchip_node_config_t *config,
                                       twai_node_handle_t *out)
{
    assert(config->tx_queue_depth == 1 && config->bit_timing.bitrate == 500000 &&
           config->fail_retry_cnt == -1);
    if (fakeNewError)
    {
        return ESP_ERR_NO_MEM;
    }
    *out = &fake_node;
    return ESP_OK;
}

static inline int twai_node_register_event_callbacks(twai_node_handle_t n,
                                                     const twai_event_callbacks_t *cb, void *arg)
{
    (void)arg;
    n->callbacks = *cb;
    return ESP_OK;
}

static inline int twai_node_config_mask_filter(twai_node_handle_t n, int index,
                                               const twai_mask_filter_config_t *filter)
{
    (void)n;
    assert(index == 0 && filter->mask == 0 && filter->is_ext);
    return ESP_OK;
}

static inline int twai_node_enable(twai_node_handle_t n)
{
    n->state = TWAI_ERROR_ACTIVE;
    return ESP_OK;
}

static inline int twai_node_disable(twai_node_handle_t n)
{
    n->state = TWAI_ERROR_BUS_OFF;
    return ESP_OK;
}

static inline int twai_node_delete(twai_node_handle_t n)
{
    (void)n;
    return ESP_OK;
}

static inline int twai_node_get_info(twai_node_handle_t n, twai_node_status_t *info, void *records)
{
    (void)records;
    info->state = n->state;
    return ESP_OK;
}

static inline int twai_node_recover(twai_node_handle_t n)
{
    assert(n->state == TWAI_ERROR_BUS_OFF);
    fakeRecover++;
    return ESP_OK;
}

static inline int twai_node_transmit(twai_node_handle_t n, const twai_frame_t *frame, int timeout)
{
    assert(timeout == 0 && !n->current);
    if (fakeSendError)
    {
        return ESP_FAIL;
    }
    n->current = frame;
    fakeTransmits++;
    return ESP_OK;
}

static inline int twai_node_receive_from_isr(twai_node_handle_t n, twai_frame_t *frame)
{
    (void)n;
    frame->header = fakeRx.header;
    size_t bytes;
    if (fakeRx.buffer_len < frame->buffer_len)
    {
        bytes = fakeRx.buffer_len;
    }
    else
    {
        bytes = frame->buffer_len;
    }
    memcpy(frame->buffer, fakeRx.buffer, bytes);
    return ESP_OK;
}

#define SOC_TWAI_CONTROLLER_NUM 1

static inline struct FakeNode *fakeTwaiNode(uint64_t id)
{
    if (id == 0)
    {
        return &fake_node;
    }

    return NULL;
}

#define TWAI_LL_GET_HW(id) fakeTwaiNode(id)

static inline void twai_ll_set_cmd_abort_tx(struct FakeNode *hw)
{
    assert(hw == &fake_node && hw->current && hw->state != TWAI_ERROR_BUS_OFF);
    fakeAborts++;
}
