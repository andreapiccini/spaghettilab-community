/** IO-04/HAL-06: one platform worker owns channel lifetime. IRQs only
 * latch completion metadata; no timer APIs, buffer copies or deletion in ISR.
 * Timeout/cancel disables and deletes hardware before publishing completion. */
#include <string.h>
#include "driver/rmt_rx.h"
#include "driver/rmt_tx.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "board.h"
#include "error_codes.h"
#include "hal_platform_services.h"
#include "hal_pulse.h"
#include "hal_pin.h"
#include "hal_system.h"
#include "pulse_symbols.h"
#include "row_gpio_esp32s3.h"
#if defined(SBB_EXPERIMENT_RMT_CHANNEL_POOL) && SBB_EXPERIMENT_RMT_CHANNEL_POOL
#include "soc/soc_caps.h"
#define RX_SLOTS (SOC_RMT_GROUPS * SOC_RMT_RX_CANDIDATES_PER_GROUP)
#define TX_SLOTS (SOC_RMT_GROUPS * SOC_RMT_TX_CANDIDATES_PER_GROUP)
_Static_assert(SOC_RMT_GROUPS == 1 && RX_SLOTS == 4 && TX_SLOTS == 4,
               "Audited ESP32-S3 channel counts");
#endif
#define ITEMS 256u
#define WORDS 512u
#define RMT_HZ 10000000u
#define RX_MAX_IDLE_NS 3276700u

typedef enum
{
    IDLE,
    PREPARING,
    QUEUED,
    RUNNING,
    FINISHING,
    NOTICE
} State;

typedef struct
{
    rmt_encoder_t base;
    rmt_encoder_handle_t copy;
    PulseStreamEncoder stream;
} PulseEncoder;

typedef struct
{
    State state;
    uint8_t rx;
    uint8_t cancel;
    uint8_t irqDone;
    uint8_t gpioOwned;
    uint16_t count;
    uint16_t length;
    uint32_t idle_us;
    uint32_t timeout_us;
    uint64_t deadline;
    ErrorCode status;
    Completion done;
    uint32_t *target;
    rmt_channel_handle_t channel;
    rmt_encoder_handle_t encoder;
    PulseEncoder tx;
#if defined(SBB_EXPERIMENT_RMT_CHANNEL_POOL) && SBB_EXPERIMENT_RMT_CHANNEL_POOL
    uint8_t slot; /* Worker-owned, 255 until a real channel exists. */
#else
    /* DEC-MEM-RMT-20261216: one direction per row until cleanup AND notice.
       No storage is shared between rows. prepare() admits only IDLE jobs;
       FINISHING/NOTICE keep both views unavailable to the next operation. */
    union
    {
        uint32_t items[ITEMS];
        uint32_t words[WORDS];
    };
#endif
} PulseJob;

_Static_assert(WORDS >= ITEMS, "RX storage must also hold the full TX sequence");
static PulseJob jobs[BOARD_ROW_COUNT];
#if defined(SBB_EXPERIMENT_RMT_CHANNEL_POOL) && SBB_EXPERIMENT_RMT_CHANNEL_POOL
static uint32_t rx_pool[RX_SLOTS][WORDS];
static uint32_t tx_pool[TX_SLOTS][ITEMS];
static uint8_t rx_used;
static uint8_t tx_used; /* Sole platform worker owns both masks. */
static void *pulse_tx_staging_storage;

ErrorCode hal_pulse_storage_init(void)
{
    return hal_big_static_alloc(BOARD_ROW_COUNT * ITEMS * sizeof(uint32_t),
                                &pulse_tx_staging_storage);
}

static uint32_t *queuedItems(PulseJob *job)
{
    return ((uint32_t(*)[ITEMS])pulse_tx_staging_storage)[job - jobs];
}

static uint32_t *activeItems(PulseJob *job)
{
    return tx_pool[job->slot];
}

static uint32_t *activeWords(PulseJob *job)
{
    return rx_pool[job->slot];
}

static uint8_t acquireSlot(PulseJob *job)
{
    uint8_t *used;
    if (job->rx)
    {
        used = &rx_used;
    }
    else
    {
        used = &tx_used;
    }
    unsigned limit;
    if (job->rx)
    {
        limit = RX_SLOTS;
    }
    else
    {
        limit = TX_SLOTS;
    }

    for (unsigned i = 0; i < limit; ++i)
    {
        if (!(*used & (1u << i)))
        {
            *used |= (uint8_t)(1u << i);
            job->slot = (uint8_t)i;
            return 1;
        }
    }
    return 0;
}

static void releaseSlot(PulseJob *job)
{
    if (job->slot == 255)
    {
        return;
    }
    uint8_t *used;
    if (job->rx)
    {
        used = &rx_used;
    }
    else
    {
        used = &tx_used;
    }
    *used &= (uint8_t)~(1u << job->slot);
    job->slot = 255;
}
#else
static uint32_t *queuedItems(PulseJob *job)
{
    return job->items;
}

static uint32_t *activeItems(PulseJob *job)
{
    return job->items;
}

static uint32_t *activeWords(PulseJob *job)
{
    return job->words;
}
#endif
static portMUX_TYPE guard = portMUX_INITIALIZER_UNLOCKED;
static TaskHandle_t worker;

typedef struct
{
    rmt_encoder_handle_t copy;
    rmt_channel_handle_t channel;
} CopySink;

static uint8_t copy_word(void *arg, const uint32_t *word)
{
    CopySink *sink = arg;
    rmt_encode_state_t state = RMT_ENCODING_RESET;
    (void)sink->copy->encode(sink->copy, sink->channel, word, 4, &state);
    uint32_t selectedFlags = 0;
    if ((state & RMT_ENCODING_COMPLETE))
    {
        selectedFlags |= PULSE_SINK_CONSUMED;
    }
    if ((state & RMT_ENCODING_MEM_FULL))
    {
        selectedFlags |= PULSE_SINK_FULL;
    }
    return selectedFlags;
}

/* The tested portable encoder retains one symbol across hardware refills. */
static size_t encode(rmt_encoder_t *base, rmt_channel_handle_t channel, const void *data,
                     size_t size, rmt_encode_state_t *state)
{
    PulseEncoder *e = (PulseEncoder *)base;
    CopySink sink = {e->copy, channel};
    uint8_t complete;
    uint8_t full;
    uint32_t written = pulse_stream_encode(
        &e->stream, data, (uint16_t)(size / 4), copy_word, &sink, &complete, &full);
    uint32_t selectedFlags2 = 0;
    if (complete)
    {
        selectedFlags2 |= RMT_ENCODING_COMPLETE;
    }
    if (full)
    {
        selectedFlags2 |= RMT_ENCODING_MEM_FULL;
    }
    *state = selectedFlags2;
    return written;
}

static esp_err_t reset_encoder(rmt_encoder_t *base)
{
    PulseEncoder *e = (PulseEncoder *)base;
    e->stream = (PulseStreamEncoder){0};
    return rmt_encoder_reset(e->copy);
}

static esp_err_t deleteEncoder(rmt_encoder_t *base)
{
    PulseEncoder *e = (PulseEncoder *)base;
    esp_err_t err = rmt_del_encoder(e->copy);
    if (err == ESP_OK)
    {
        e->copy = NULL;
    }
    return err; /* Embedded encoder itself is static. */
}

static bool on_sent(rmt_channel_handle_t ch, const rmt_tx_done_event_data_t *e, void *arg)
{
    (void)ch;
    (void)e;
    PulseJob *job = arg;
    portENTER_CRITICAL_ISR(&guard);
    if (job->state == RUNNING)
    {
        job->irqDone = 1;
        job->length = 0;
    }
    portEXIT_CRITICAL_ISR(&guard);
    BaseType_t woken = pdFALSE;
    vTaskNotifyGiveFromISR(worker, &woken);
    return woken == pdTRUE;
}

static bool onReceived(rmt_channel_handle_t ch, const rmt_rx_done_event_data_t *e, void *arg)
{
    (void)ch;
    PulseJob *job = arg;
    portENTER_CRITICAL_ISR(&guard);
    if (job->state == RUNNING)
    {
        job->irqDone = 1;
        job->length = (uint16_t)e->num_symbols;
    }
    portEXIT_CRITICAL_ISR(&guard);
    BaseType_t woken = pdFALSE;
    vTaskNotifyGiveFromISR(worker, &woken);
    return woken == pdTRUE;
}

static ErrorCode free_channel(PulseJob *job)
{
    if (job->channel)
    {
        (void)rmt_disable(job->channel);
        if (rmt_del_channel(job->channel) != ESP_OK)
        {
            return HAL_BUSY;
        }
        job->channel = NULL;
#if defined(SBB_EXPERIMENT_RMT_CHANNEL_POOL) && SBB_EXPERIMENT_RMT_CHANNEL_POOL
        /* Confirmed channel deletion ends all TX payload access, even if
         * encoder deletion must retry. RX stays owned until conversion. */
        if (!job->rx)
        {
            releaseSlot(job);
        }
#endif
    }
    if (job->encoder)
    {
        if (rmt_del_encoder(job->encoder) != ESP_OK)
        {
            return HAL_BUSY;
        }
        job->encoder = NULL;
    }
    return ERR_OK;
}

static ErrorCode start_channel(RowId row, PulseJob *job)
{
    if (job->rx)
    {
        rmt_rx_channel_config_t cfg = {.gpio_num = board_rows[row].mcu_pin,
                                       .clk_src = RMT_CLK_SRC_DEFAULT,
                                       .resolution_hz = RMT_HZ,
                                       .mem_block_symbols = 48};
        rmt_rx_event_callbacks_t cbs = {.on_recv_done = onReceived};
        if (rmt_new_rx_channel(&cfg, &job->channel) != ESP_OK)
        {
            return HAL_IO;
        }
#if defined(SBB_EXPERIMENT_RMT_CHANNEL_POOL) && SBB_EXPERIMENT_RMT_CHANNEL_POOL
        if (!acquireSlot(job))
        {
            return HAL_IO;
        }
#endif
        if (rmt_rx_register_event_callbacks(job->channel, &cbs, job) != ESP_OK ||
            rmt_enable(job->channel) != ESP_OK)
        {
            return HAL_IO;
        }
        uint64_t ns = (uint64_t)job->idle_us * 1000u;
        uint32_t selectedSignalRangeMaxNs;
        if (ns > RX_MAX_IDLE_NS)
        {
            selectedSignalRangeMaxNs = RX_MAX_IDLE_NS;
        }
        else
        {
            selectedSignalRangeMaxNs = (uint32_t)ns;
        }
        rmt_receive_config_t rx = {.signal_range_min_ns = 100,
                                   .signal_range_max_ns = selectedSignalRangeMaxNs};
        if (rmt_receive(job->channel, activeWords(job), WORDS * sizeof(uint32_t), &rx) == ESP_OK)
        {
            return ERR_OK;
        }
        else
        {
            return HAL_IO;
        }
    }
    uint8_t inhibited = 1;
    (void)hal_safety_output_state(&inhibited);
    if (inhibited)
    {
        return SAF_OVERCURRENT;
    }
    uint8_t nonzero = 0;

    for (unsigned i = 0; i < job->count; ++i)
    {
        if (queuedItems(job)[i] & 0x7fffffffu)
        {
            nonzero = 1;
        }
    }
    if (!nonzero)
    {
        return HAL_INVALID_PARAM;
    }
    rmt_tx_channel_config_t cfg = {.gpio_num = board_rows[row].mcu_pin,
                                   .clk_src = RMT_CLK_SRC_DEFAULT,
                                   .resolution_hz = RMT_HZ,
                                   .mem_block_symbols = 48,
                                   .trans_queue_depth = 1};
    rmt_copy_encoder_config_t enc = {};
    rmt_tx_event_callbacks_t cbs = {.on_trans_done = on_sent};
    if (rmt_new_tx_channel(&cfg, &job->channel) != ESP_OK)
    {
        return HAL_IO;
    }
#if defined(SBB_EXPERIMENT_RMT_CHANNEL_POOL) && SBB_EXPERIMENT_RMT_CHANNEL_POOL
    if (!acquireSlot(job))
    {
        return HAL_IO;
    }
    memcpy(activeItems(job), queuedItems(job), (size_t)job->count * sizeof(uint32_t));
#endif
    memset(&job->tx, 0, sizeof job->tx);
    if (rmt_new_copy_encoder(&enc, &job->tx.copy) != ESP_OK)
    {
        return HAL_IO;
    }
    job->tx.base = (rmt_encoder_t){.encode = encode, .reset = reset_encoder, .del = deleteEncoder};
    job->encoder = &job->tx.base;
    if (rmt_tx_register_event_callbacks(job->channel, &cbs, job) != ESP_OK ||
        rmt_enable(job->channel) != ESP_OK)
    {
        return HAL_IO;
    }
    (void)hal_safety_output_state(&inhibited);
    if (inhibited)
    {
        return SAF_OVERCURRENT;
    }
    portENTER_CRITICAL(&guard);
    uint8_t cancel = job->cancel;
    portEXIT_CRITICAL(&guard);
    if (cancel)
    {
        return HAL_TIMEOUT;
    }
    rmt_transmit_config_t tx = {.loop_count = 0};
    if (rmt_transmit(job->channel, job->encoder, activeItems(job), (size_t)job->count * 4, &tx) ==
        ESP_OK)
    {
        return ERR_OK;
    }
    else
    {
        return HAL_IO;
    }
}

static void finish(RowId row, PulseJob *job, ErrorCode status)
{
    portENTER_CRITICAL(&guard);
    job->state = FINISHING;
    job->status = status;
    uint16_t words = job->length;
    portEXIT_CRITICAL(&guard);
    (void)hal_pin_mode(row, PIN_INPUT);
    /* Retain handles, staging and the busy barrier if the driver cannot yet
       confirm cleanup. Never publish a false hardware-cancellation notice. */
    if (free_channel(job) != ERR_OK)
    {
        return;
    }
    (void)hal_pin_mode(row, PIN_INPUT);
    if (job->gpioOwned)
    {
        platform_row_digital_release((uint16_t)(1u << row));
        job->gpioOwned = 0;
    }
    uint16_t length = 0;
    if (status == ERR_OK && job->rx)
    {
        length = pulse_words_to_items(activeWords(job), words, job->target, job->count);
    }
#if defined(SBB_EXPERIMENT_RMT_CHANNEL_POOL) && SBB_EXPERIMENT_RMT_CHANNEL_POOL
    if (job->rx)
    {
        releaseSlot(job); /* Conversion ended, before NOTICE. */
    }
#endif
    portENTER_CRITICAL(&guard);
    if (job->cancel)
    {
        status = HAL_TIMEOUT;
        length = 0;
    }
    job->status = status;
    job->length = length;
    job->state = NOTICE;
    portEXIT_CRITICAL(&guard);
}

static void task(void *unused)
{
    (void)unused;

    for (;;)
    {
#if defined(SBB_EXPERIMENT_PULSE_IDLE_NOTIFY_WAIT) && SBB_EXPERIMENT_PULSE_IDLE_NOTIFY_WAIT
        uint8_t active = 0;
#endif
        for (unsigned row = 0; row < BOARD_ROW_COUNT; ++row)
        {
            PulseJob *job = &jobs[row];
            portENTER_CRITICAL(&guard);
            State state = job->state;
            uint8_t cancel = job->cancel;
            if (state == QUEUED)
            {
                job->state = RUNNING;
                if (job->timeout_us)
                {
                    job->deadline = hal_time_us() + job->timeout_us;
                }
                else
                {
                    job->deadline = 0;
                }
            }
            uint8_t done = job->irqDone;
            uint64_t deadline = job->deadline;
            portEXIT_CRITICAL(&guard);
            if (state == QUEUED)
            {
                ErrorCode err;
                if (cancel)
                {
                    err = HAL_TIMEOUT;
                }
                else
                {
                    err = start_channel((RowId)row, job);
                }
                if (err != ERR_OK)
                {
                    finish((RowId)row, job, err);
                }
            }
            else if (state == FINISHING)
            {
                finish((RowId)row, job, job->status);
            }
            else if (state == RUNNING)
            {
                uint8_t inhibited = 0;
                if (!job->rx)
                {
                    (void)hal_safety_output_state(&inhibited);
                }
                if (cancel || inhibited || (deadline && (int64_t)(hal_time_us() - deadline) >= 0))
                {
                    ErrorCode selectedStatus;
                    if (inhibited)
                    {
                        selectedStatus = SAF_OVERCURRENT;
                    }
                    else
                    {
                        selectedStatus = HAL_TIMEOUT;
                    }
                    finish((RowId)row, job, selectedStatus);
                }
                else if (done)
                {
                    finish((RowId)row, job, ERR_OK);
                }
            }
            /* Nonblocking queue send while holding the metadata guard prevents
               a new call from racing the posted completion/IDLE handoff. */
            portENTER_CRITICAL(&guard);
            if (job->state == NOTICE)
            {
                ErrorCode selectedStatus2;
                if (job->cancel)
                {
                    selectedStatus2 = HAL_TIMEOUT;
                }
                else
                {
                    selectedStatus2 = job->status;
                }
                uint16_t selectedLength;
                if (job->cancel)
                {
                    selectedLength = 0;
                }
                else
                {
                    selectedLength = job->length;
                }
                HalCompletion c = {job->done.operation_id, selectedStatus2, selectedLength};
                if (!job->done.queue || hal_queue_send(job->done.queue, &c) == ERR_OK)
                {
                    job->state = IDLE;
                }
            }
#if defined(SBB_EXPERIMENT_PULSE_IDLE_NOTIFY_WAIT) && SBB_EXPERIMENT_PULSE_IDLE_NOTIFY_WAIT
            /* NOTICE/cleanup retry and PREPARING still need the old tick.
             * Producers publish QUEUED before giving a counted notification. */
            if (job->state != IDLE)
            {
                active = 1;
            }
#endif
            portEXIT_CRITICAL(&guard);
        }
#if defined(SBB_EXPERIMENT_PULSE_IDLE_NOTIFY_WAIT) && SBB_EXPERIMENT_PULSE_IDLE_NOTIFY_WAIT
        uint32_t selectedWaitTicks;
        if (active)
        {
            selectedWaitTicks = 1;
        }
        else
        {
            selectedWaitTicks = portMAX_DELAY;
        }
        (void)ulTaskNotifyTake(pdTRUE, selectedWaitTicks);
#else
        (void)ulTaskNotifyTake(pdTRUE, 1);
#endif
    }
}

static ErrorCode prepare(RowId row, uint8_t rx, uint16_t count, uint32_t idle, uint32_t timeout,
                         Completion done, PulseJob **out)
{
    if (row >= BOARD_ROW_COUNT)
    {
        return HAL_UNKNOWN_ID;
    }
    if (!worker && xTaskCreatePinnedToCore(
                       task, "pulse", 4096, NULL, tskIDLE_PRIORITY + 4, &worker, 0) != pdPASS)
    {
        return SYS_OUT_OF_MEMORY;
    }
    portENTER_CRITICAL(&guard);
    PulseJob *job = &jobs[row];
    if (job->state != IDLE)
    {
        portEXIT_CRITICAL(&guard);
        return HAL_BUSY;
    }
    ErrorCode claim = platform_row_digital_claim((uint16_t)(1u << row));
    if (claim != ERR_OK)
    {
        portEXIT_CRITICAL(&guard);
        return claim;
    }
#if defined(SBB_EXPERIMENT_RMT_CHANNEL_POOL) && SBB_EXPERIMENT_RMT_CHANNEL_POOL
    job->slot = 255;
#endif
    job->gpioOwned = 1;
    job->state = PREPARING;
    job->rx = rx;
    job->cancel = job->irqDone = 0;
    job->length = 0;
    job->count = count;
    job->idle_us = idle;
    job->timeout_us = timeout;
    job->deadline = 0;
    job->done = done;
    portEXIT_CRITICAL(&guard);
    *out = job;
    return ERR_OK;
}

ErrorCode hal_pulse_send(RowId row, const uint32_t *items, uint16_t count, Completion done)
{
    if (!items || !count || count > ITEMS)
    {
        return HAL_INVALID_PARAM;
    }
#if defined(SBB_EXPERIMENT_RMT_CHANNEL_POOL) && SBB_EXPERIMENT_RMT_CHANNEL_POOL
    if (!pulse_tx_staging_storage)
    {
        return SYS_OUT_OF_MEMORY;
    }
#endif
    PulseJob *job;
    ErrorCode err = prepare(row, 0, count, 0, 0, done, &job);
    if (err != ERR_OK)
    {
        return err;
    }
    memcpy(queuedItems(job), items, (size_t)count * 4);
    portENTER_CRITICAL(&guard);
    job->state = QUEUED;
    portEXIT_CRITICAL(&guard);
    if (worker)
    {
        xTaskNotifyGive(worker);
    }
    return ERR_OK;
}

ErrorCode hal_pulse_receive(RowId row, uint32_t *buffer, uint16_t max, uint32_t idle,
                            uint32_t timeout, Completion done)
{
    if (!buffer || !max || max > ITEMS || !idle || !timeout)
    {
        return HAL_INVALID_PARAM;
    }
    PulseJob *job;
    ErrorCode err = prepare(row, 1, max, idle, timeout, done, &job);
    if (err != ERR_OK)
    {
        return err;
    }
    job->target = buffer;
    portENTER_CRITICAL(&guard);
    job->state = QUEUED;
    portEXIT_CRITICAL(&guard);
    if (worker)
    {
        xTaskNotifyGive(worker);
    }
    return ERR_OK;
}

ErrorCode hal_pulse_cancel(RowId row, uint16_t id)
{
    if (row >= BOARD_ROW_COUNT)
    {
        return HAL_UNKNOWN_ID;
    }
    portENTER_CRITICAL(&guard);
    PulseJob *job = &jobs[row];
    if (job->state != IDLE && (!id || id == job->done.operation_id))
    {
        job->cancel = 1;
    }
    portEXIT_CRITICAL(&guard);
    if (worker)
    {
        xTaskNotifyGive(worker);
    }
    return ERR_OK;
}

ErrorCode hal_pulse_quiescent(RowId row)
{
    if (row >= BOARD_ROW_COUNT)
    {
        return HAL_UNKNOWN_ID;
    }
    portENTER_CRITICAL(&guard);
    uint8_t busy = jobs[row].state != IDLE;
    portEXIT_CRITICAL(&guard);
    if (busy)
    {
        return HAL_BUSY;
    }
    else
    {
        return ERR_OK;
    }
}
