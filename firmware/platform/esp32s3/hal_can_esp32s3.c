#include "hal_cpu_tasks_esp32s3.h"
/** CAN: bounded copied descriptors, one SDK-owned in-flight frame.
 * Only the core0 worker submits to the driver, whose ISR is allocated by that
 * same worker. SDK callbacks finish before this worker can reuse a descriptor.
 * Bus-off recovery has no SDK queue to replay. ISR never allocates/calls Flow.
 */
#include <string.h>
#include <stdlib.h>
#include "esp_attr.h"
#include "esp_heap_caps.h"
#include "esp_timer.h"
#include "esp_twai.h"
#include "esp_twai_onchip.h"
#include "hal/twai_ll.h"
#include "soc/soc_caps.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "board.h"
#include "hal_comm.h"
#include "error_codes.h"
/* Match the SDK's cache-safe configuration. Keeping callbacks in IRAM when
 * the SDK ISR itself is flash-resident provides no cache-off guarantee. */
#if CONFIG_TWAI_ISR_CACHE_SAFE
#define CAN_ISR_ATTR IRAM_ATTR
#else
#define CAN_ISR_ATTR
#endif
/* The direct abort below is specific to the single classic controller on S3.
 * SDK5.5.x and the HAL/LL contract are pinned by the platform CMake guard. */
_Static_assert(SOC_TWAI_CONTROLLER_NUM == 1, "CAN abort requires the single S3 controller");
#define CAN_QUEUED 16
#define CAN_TRACKED 16
#define CAN_SLOTS (CAN_QUEUED + 1) /* preserve16 waiting plus hardware in-flight */
#define SLOT_FREE 0
#define SLOT_QUEUED 1
#define SLOT_ACTIVE 2
#define SLOT_DONE 3

typedef struct
{
    twai_frame_t frame;
    uint8_t data[8];
    uint64_t deadline;
    uint64_t order;
    uint64_t at;
    uint32_t token;
    ErrorCode result;
    uint8_t state;
    uint8_t abortRequested;
} CanTxSlot;

_Static_assert(sizeof(CanTxSlot) <= 80, "CAN descriptor pool must remain bounded");
static portMUX_TYPE guard = portMUX_INITIALIZER_UNLOCKED;
static CanTxSlot *slots; /* fixed internal allocation, never PSRAM */
static twai_node_handle_t node;
static TaskHandle_t worker;
static HalQueue *receiver;
static uint64_t serial;
static int active = -1;
static int ready;
static int starting;
static int init_finished;
static int recovering;
static int recovered;
static CanState state = CAN_BUS_OFF;
static ErrorCode init_result;
#if defined(SBB_DIAG_CAN_PROFILE) && SBB_DIAG_CAN_PROFILE
/* Existing guard owns these five words in ISR/task context. No log in ISR. */
static struct
{
    uint32_t tx_ok;
    uint32_t tx_failed;
    uint32_t rx_valid;
    uint32_t rx_dropped;
    uint32_t error_flags;
} canDiagnostic;

static bool CAN_ISR_ATTR diagnosticError(twai_node_handle_t handle,
                                         const twai_error_event_data_t *event, void *arg)
{
    (void)handle;
    (void)arg;
    uint32_t selectedFlags = ((unsigned int)(event->err_flags.arb_lost != 0));
    if (event->err_flags.bit_err)
    {
        selectedFlags |= 2u;
    }
    if (event->err_flags.form_err)
    {
        selectedFlags |= 4u;
    }
    if (event->err_flags.stuff_err)
    {
        selectedFlags |= 8u;
    }
    if (event->err_flags.ack_err)
    {
        selectedFlags |= 16u;
    }
    uint32_t bits = selectedFlags;
    portENTER_CRITICAL_ISR(&guard);
    canDiagnostic.error_flags |= bits;
    portEXIT_CRITICAL_ISR(&guard);
    return false;
}
#endif
static void CAN_ISR_ATTR finishLocked(CanTxSlot *s, ErrorCode result, uint64_t at)
{
#if defined(SBB_DIAG_CAN_PROFILE) && SBB_DIAG_CAN_PROFILE
    if (result == ERR_OK)
    {
        canDiagnostic.tx_ok++;
    }
    else
    {
        canDiagnostic.tx_failed++;
    }
#endif
    s->result = result;
    if (result == ERR_OK)
    {
        s->at = at;
    }
    else
    {
        s->at = 0;
    }
    if (s->token)
    {
        s->state = SLOT_DONE;
    }
    else
    {
        s->state = SLOT_FREE;
    }
}

static bool CAN_ISR_ATTR rx_done(twai_node_handle_t handle, const twai_rx_done_event_data_t *event,
                                 void *arg)
{
    (void)event;
    (void)arg;
    CanFrame f = {0};
    /* Capture before any task scheduling. This is a software ISR observation,
     * not the controller's bit-accurate hardware start/end-of-frame timestamp. */
    f.timestamp_us = (uint64_t)esp_timer_get_time();
    twai_frame_t wire = {.buffer = f.data, .buffer_len = 8};
    if (twai_node_receive_from_isr(handle, &wire) != ESP_OK || !wire.header.ide ||
        wire.header.rtr || wire.header.dlc > 8)
    {
        return false;
    }
    f.id = wire.header.id;
    f.len = (uint8_t)wire.header.dlc;
    BaseType_t wake = pdFALSE;
    portENTER_CRITICAL_ISR(&guard);
#if defined(SBB_DIAG_CAN_PROFILE) && SBB_DIAG_CAN_PROFILE
    canDiagnostic.rx_valid++;
    if (!receiver || xQueueSendFromISR((QueueHandle_t)receiver, &f, &wake) != pdTRUE)
    {
        canDiagnostic.rx_dropped++;
    }
#else
    if (receiver)
    {
        xQueueSendFromISR((QueueHandle_t)receiver, &f, &wake);
    }
#endif
    portEXIT_CRITICAL_ISR(&guard);
    return wake == pdTRUE;
}

static bool CAN_ISR_ATTR tx_done(twai_node_handle_t handle, const twai_tx_done_event_data_t *event,
                                 void *arg)
{
    (void)handle;
    (void)arg;
    uint64_t at = (uint64_t)esp_timer_get_time();
    portENTER_CRITICAL_ISR(&guard);
    if (active >= 0 && event->done_tx_frame == &slots[active].frame &&
        slots[active].state == SLOT_ACTIVE)
    {
        CanTxSlot *s = &slots[active];
        /* An abort can set the controller TCS bit, so the SDK's success flag
         * alone cannot distinguish delivery from cancellation. */
        ErrorCode result;
        if (s->abortRequested)
        {
            result = IO_TIMEOUT;
        }
        else
        {
            if (event->is_tx_success && state != CAN_BUS_OFF && !recovering && !recovered)
            {
                if (at < s->deadline)
                {
                    result = ERR_OK;
                }
                else
                {
                    result = IO_TIMEOUT;
                }
            }
            else
            {
                result = HAL_IO;
            }
        }
        finishLocked(s, result, at);
        active = -1;
    }
    portEXIT_CRITICAL_ISR(&guard);
    BaseType_t wake = pdFALSE;
    vTaskNotifyGiveFromISR(worker, &wake);
    return wake == pdTRUE;
}

static bool CAN_ISR_ATTR stateChanged(twai_node_handle_t handle,
                                      const twai_state_change_event_data_t *event, void *arg)
{
    (void)handle;
    (void)arg;
    portENTER_CRITICAL_ISR(&guard);
    if (event->new_sta == TWAI_ERROR_BUS_OFF)
    {
        state = CAN_BUS_OFF;
    }
    else
    {
        if (event->new_sta == TWAI_ERROR_PASSIVE)
        {
            state = CAN_PASSIVE;
        }
        else
        {
            state = CAN_ACTIVE;
        }
    }
    if (event->old_sta == TWAI_ERROR_BUS_OFF && event->new_sta == TWAI_ERROR_ACTIVE)
    {
        recovered = 1;
    }
    portEXIT_CRITICAL_ISR(&guard);
    BaseType_t wake = pdFALSE;
    vTaskNotifyGiveFromISR(worker, &wake);
    return wake == pdTRUE;
}

static ErrorCode createDriver(void)
{
    twai_onchip_node_config_t config = {.io_cfg = {.tx = board_can.tx,
                                                   .rx = board_can.rx,
                                                   .quanta_clk_out = -1,
                                                   .bus_off_indicator = -1},
                                        .bit_timing = {.bitrate = 500000},
                                        .fail_retry_cnt = -1,
                                        .tx_queue_depth = 1,
                                        .flags = {.no_receive_rtr = 1}};
    esp_err_t err = twai_new_node_onchip(&config, &node);
    if (err != ESP_OK)
    {
        if (err == ESP_ERR_NO_MEM)
        {
            return SYS_OUT_OF_MEMORY;
        }
        else
        {
            return HAL_IO;
        }
    }
    twai_event_callbacks_t callbacks = {
        .on_rx_done = rx_done, .on_tx_done = tx_done, .on_state_change = stateChanged};
#if defined(SBB_DIAG_CAN_PROFILE) && SBB_DIAG_CAN_PROFILE
    callbacks.on_error = diagnosticError;
#endif
    twai_mask_filter_config_t filter = {.id = 0, .mask = 0, .is_ext = 1};
    if (twai_node_register_event_callbacks(node, &callbacks, NULL) != ESP_OK ||
        twai_node_config_mask_filter(node, 0, &filter) != ESP_OK ||
        twai_node_enable(node) != ESP_OK)
    {
        /* Before enable a failed setup is already stopped. */
        (void)twai_node_disable(node);
        if (twai_node_delete(node) == ESP_OK)
        {
            node = NULL;
        }
        return HAL_IO;
    }
    twai_node_status_t info;
    portENTER_CRITICAL(&guard);
    esp_err_t query = twai_node_get_info(node, &info, NULL);
    if (query == ESP_OK)
    {
        if (info.state == TWAI_ERROR_BUS_OFF)
        {
            state = CAN_BUS_OFF;
        }
        else
        {
            if (info.state == TWAI_ERROR_PASSIVE)
            {
                state = CAN_PASSIVE;
            }
            else
            {
                state = CAN_ACTIVE;
            }
        }
    }
    portEXIT_CRITICAL(&guard);
    if (query != ESP_OK)
    {
        (void)twai_node_disable(node);
        if (twai_node_delete(node) == ESP_OK)
        {
            node = NULL;
        }
        return HAL_IO;
    }
    return ERR_OK;
}

static void canPump(void)
{
    uint64_t now = (uint64_t)esp_timer_get_time();
    int candidate = -1;
    int beginRecovery = 0;
    portENTER_CRITICAL(&guard);
    /* The recovery ISR has returned before this core0 worker executes.
     * Driver's empty mounting queue clears hw_busy on recovery; no old
     * descriptor is freed/reused before that boundary. */
    if (recovered)
    {
        if (active >= 0)
        {
            ErrorCode selectedResult;
            if (slots[active].abortRequested)
            {
                selectedResult = IO_TIMEOUT;
            }
            else
            {
                selectedResult = HAL_IO;
            }
            finishLocked(&slots[active], selectedResult, 0);
            active = -1;
        }
        recovered = 0;
        recovering = 0;
    }
    if (state == CAN_BUS_OFF && !recovering)
    {
        recovering = 1;
        beginRecovery = 1;
    }
    if (state != CAN_BUS_OFF && active >= 0 && now >= slots[active].deadline &&
        !slots[active].abortRequested)
    {
        /* Only this core0 worker submits/aborts, and its driver ISR is on core0.
         * The critical section excludes RX release / new TX register writes.
         * TRM31.5.3.2: an aborted request generates TXI. Keep descriptor ownership
         * until SDK callback (or standard recovery), even if that IRQ is delayed.
         * Frames already on the wire may finish; never promise recall. */
        slots[active].abortRequested = 1;
        twai_ll_set_cmd_abort_tx(TWAI_LL_GET_HW(0));
    }

    for (unsigned i = 0; i < CAN_SLOTS; i++)
    {
        if (slots[i].state == SLOT_QUEUED)
        {
            if (now >= slots[i].deadline)
            {
                finishLocked(&slots[i], IO_TIMEOUT, 0);
            }
            else if (candidate < 0 || slots[i].order < slots[candidate].order)
            {
                candidate = (int)i;
            }
        }
    }
    if (state == CAN_BUS_OFF || active >= 0)
    {
        candidate = -1;
    }
    if (candidate >= 0)
    {
        active = candidate;
        slots[candidate].state = SLOT_ACTIVE;
    }
    portEXIT_CRITICAL(&guard);
    if (beginRecovery && twai_node_recover(node) != ESP_OK)
    {
        portENTER_CRITICAL(&guard);
        recovering = 0;
        portEXIT_CRITICAL(&guard);
    }
    if (candidate >= 0 && (uint64_t)esp_timer_get_time() >= slots[candidate].deadline)
    {
        portENTER_CRITICAL(&guard);
        finishLocked(&slots[candidate], IO_TIMEOUT, 0);
        active = -1;
        portEXIT_CRITICAL(&guard);
        candidate = -1;
    }
    if (candidate >= 0 && twai_node_transmit(node, &slots[candidate].frame, 0) != ESP_OK)
    {
        portENTER_CRITICAL(&guard);
        /* Failed admission never transfers descriptor ownership. */
        if (active == candidate)
        {
            finishLocked(&slots[candidate], HAL_IO, 0);
            active = -1;
        }
        portEXIT_CRITICAL(&guard);
    }
}

static void canWorker(void *arg)
{
    (void)arg;
    worker = xTaskGetCurrentTaskHandle();
    slots = heap_caps_calloc(CAN_SLOTS, sizeof *slots, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    if (slots)
    {
        init_result = createDriver();
    }
    else
    {
        init_result = SYS_OUT_OF_MEMORY;
    }
    portENTER_CRITICAL(&guard);
    ready = init_result == ERR_OK;
    init_finished = 1;
    portEXIT_CRITICAL(&guard);
    if (init_result != ERR_OK)
    {
        /* Failed setup is latched. If SDK teardown failed, retain its storage
         * and the notification target rather than free memory an ISR may use. */
        if (node)
        {
            for (;;)
            {
                ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
            }
        }
        portENTER_CRITICAL(&guard);
        CanTxSlot *retired = slots;
        slots = NULL;
        portEXIT_CRITICAL(&guard);
        free(retired);
        vTaskDelete(NULL);
        return;
    }
    SBB_CPU_TASK_REGISTER(HAL_CPU_TASK_CAN_HAL, xTaskGetCurrentTaskHandle());

    for (;;)
    {
        canPump();
        uint32_t selectedWaitTicks;
        if (pdMS_TO_TICKS(1))
        {
            selectedWaitTicks = pdMS_TO_TICKS(1);
        }
        else
        {
            selectedWaitTicks = 1;
        }
        ulTaskNotifyTake(pdTRUE, selectedWaitTicks);
    }
}

static ErrorCode canStart(void)
{
    portENTER_CRITICAL(&guard);
    if (ready)
    {
        portEXIT_CRITICAL(&guard);
        return ERR_OK;
    }
    if (starting)
    {
        ErrorCode err;
        if (init_finished)
        {
            err = init_result;
        }
        else
        {
            err = HAL_BUSY;
        }
        portEXIT_CRITICAL(&guard);
        return err;
    }
    starting = 1;
    portEXIT_CRITICAL(&guard);
    if (xTaskCreatePinnedToCore(canWorker, "can", 4096, NULL, tskIDLE_PRIORITY + 3, &worker, 0) !=
        pdPASS)
    {
        portENTER_CRITICAL(&guard);
        init_result = SYS_OUT_OF_MEMORY;
        init_finished = 1;
        portEXIT_CRITICAL(&guard);
        return init_result;
    }

    /* Initialization only. All send/result/state operations are nonblocking
     * after the receiver is installed during normal firmware startup. */
    for (;;)
    {
        portENTER_CRITICAL(&guard);
        int finished = init_finished;
        ErrorCode result = init_result;
        portEXIT_CRITICAL(&guard);
        if (finished)
        {
            return result;
        }
        vTaskDelay(1); /* startup only; yield to the core0 worker */
    }
}

ErrorCode hal_can_send_until(uint32_t id, const uint8_t *data, uint8_t len, uint64_t deadline,
                             uint32_t token)
{
    if (len > 8 || (!data && len) || id > 0x1fffffffu)
    {
        return HAL_INVALID_PARAM;
    }
    uint64_t now = (uint64_t)esp_timer_get_time();
    if (deadline <= now)
    {
        return IO_TIMEOUT;
    }
    ErrorCode err = canStart();
    if (err != ERR_OK)
    {
        return err;
    }
    int freeSlot = -1;
    unsigned queued = 0;
    unsigned trackedCount = 0;
    portENTER_CRITICAL(&guard);
    if (state == CAN_BUS_OFF)
    {
        portEXIT_CRITICAL(&guard);
        return HAL_IO;
    }

    for (unsigned i = 0; i < CAN_SLOTS; i++)
    {
        queued += slots[i].state == SLOT_QUEUED;
        trackedCount += slots[i].state != SLOT_FREE && slots[i].token != 0;
        if (token && slots[i].state != SLOT_FREE && slots[i].token == token)
        {
            portEXIT_CRITICAL(&guard);
            return HAL_BUSY;
        }
        if (slots[i].state == SLOT_FREE && freeSlot < 0)
        {
            freeSlot = (int)i;
        }
    }
    if (freeSlot < 0 || queued >= CAN_QUEUED || (token && trackedCount >= CAN_TRACKED) ||
        serial == UINT64_MAX)
    {
        portEXIT_CRITICAL(&guard);
        return HAL_QUEUE_FULL;
    }
    CanTxSlot *s = &slots[freeSlot];
    memset(s, 0, sizeof *s);
    if (len)
    {
        memcpy(s->data, data, len);
    }
    s->frame = (twai_frame_t){
        .header = {.id = id, .dlc = len, .ide = 1}, .buffer = s->data, .buffer_len = len};
    s->deadline = deadline;
    s->token = token;
    s->order = ++serial;
    s->state = SLOT_QUEUED;
    portEXIT_CRITICAL(&guard);
    xTaskNotifyGive(worker);
    return ERR_OK;
}

ErrorCode hal_can_send(uint32_t id, const uint8_t *data, uint8_t len)
{
    return hal_can_send_until(id, data, len, UINT64_MAX, 0);
}

ErrorCode hal_can_tx_result(uint32_t token, uint64_t *at, ErrorCode *result)
{
    if (!token || !at || !result)
    {
        return HAL_INVALID_PARAM;
    }
    portENTER_CRITICAL(&guard);

    for (unsigned i = 0; slots && i < CAN_SLOTS; i++)
    {
        if (slots[i].state != SLOT_FREE && slots[i].token == token)
        {
            if (slots[i].state != SLOT_DONE)
            {
                portEXIT_CRITICAL(&guard);
                return HAL_BUSY;
            }
            *at = slots[i].at;
            *result = slots[i].result;
            slots[i].state = SLOT_FREE;
            portEXIT_CRITICAL(&guard);
            return ERR_OK;
        }
    }
    portEXIT_CRITICAL(&guard);
    return HAL_UNKNOWN_ID;
}

ErrorCode hal_can_set_receiver(HalQueue *queue)
{
    portENTER_CRITICAL(&guard);
    receiver = queue;
    portEXIT_CRITICAL(&guard);
    return canStart();
}

ErrorCode hal_can_state(CanState *out)
{
    if (!out)
    {
        return HAL_INVALID_PARAM;
    }
    portENTER_CRITICAL(&guard);
    if (ready)
    {
        *out = state;
    }
    else
    {
        *out = CAN_BUS_OFF;
    }
    portEXIT_CRITICAL(&guard);
    return ERR_OK;
}

ErrorCode hal_can_diagnostic_read(HalCanDiagnostic *out)
{
    if (!out)
    {
        return HAL_INVALID_PARAM;
    }
#if defined(SBB_DIAG_CAN_PROFILE) && SBB_DIAG_CAN_PROFILE
    HalCanDiagnostic sample = {0};
    twai_node_handle_t observed;
    portENTER_CRITICAL(&guard);
    if (!ready)
    {
        portEXIT_CRITICAL(&guard);
        return HAL_BUSY;
    }
    /* Once ready this driver/handle is never deleted. Avoid project -> SDK
     * nested locking here; ISR software counters are copied separately. */
    observed = node;
    sample.tx_ok = canDiagnostic.tx_ok;
    sample.tx_failed = canDiagnostic.tx_failed;
    sample.rx_valid = canDiagnostic.rx_valid;
    sample.rx_dropped = canDiagnostic.rx_dropped;
    sample.error_flags = canDiagnostic.error_flags;
    portEXIT_CRITICAL(&guard);
    twai_node_status_t status;
    twai_node_record_t statistics;
    if (twai_node_get_info(observed, &status, &statistics) != ESP_OK)
    {
        return HAL_IO;
    }
    if (status.state == TWAI_ERROR_BUS_OFF)
    {
        sample.state = CAN_BUS_OFF;
    }
    else
    {
        if (status.state == TWAI_ERROR_PASSIVE)
        {
            sample.state = CAN_PASSIVE;
        }
        else
        {
            sample.state = CAN_ACTIVE;
        }
    }
    sample.tx_errors = status.tx_error_count;
    sample.rx_errors = status.rx_error_count;
    sample.bus_errors = statistics.bus_err_num;
    *out = sample;
    return ERR_OK;
#else
    return HAL_NOT_SUPPORTED;
#endif
}
