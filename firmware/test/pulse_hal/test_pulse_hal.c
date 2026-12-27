/** Actual ESP backend, deterministic SDK/task model. Not ISR/MCU timing proof. */
#include <setjmp.h>
#include <string.h>
#include "unity.h"
#ifndef PULSE_HAL_SOURCE
#define PULSE_HAL_SOURCE "../../platform/esp32s3/hal_pulse_esp32s3.c"
#endif
#include PULSE_HAL_SOURCE

typedef struct
{
    unsigned used;
    unsigned active;
    unsigned rx;
    const void *payload;
    size_t bytes;
    uint32_t snapshot[ITEMS];
    void *arg;
    rmt_tx_event_callbacks_t tx_cb;
    rmt_rx_event_callbacks_t rx_cb;
} Channel;

static Channel channels[BOARD_ROW_COUNT];
static rmt_encoder_t copies[BOARD_ROW_COUNT];
static unsigned copy_count;
static unsigned noticeCount;
static unsigned queue_full;
static unsigned deleteBusy;
static unsigned encoderBusy;
static unsigned taskFail;
static unsigned rounds;
static unsigned leaseMask;
static unsigned releases;
static unsigned setupFail;
static uint32_t notifyPending;
static uint32_t lastTaken;
static uint32_t lastWaitTicks;
static unsigned enqueueAtIdleWait;
static unsigned copiesInUse[BOARD_ROW_COUNT];
static uint8_t inhibited;
static uint64_t now;
static HalCompletion notices[64];
static int taskToken;
static int queueToken;
static TaskFunction_t driver;
static jmp_buf pauseTask;
static uint32_t input[ITEMS];
static uint32_t output[ITEMS];
#if defined(SBB_EXPERIMENT_RMT_CHANNEL_POOL) && SBB_EXPERIMENT_RMT_CHANNEL_POOL
static uint32_t stagingModel[BOARD_ROW_COUNT][ITEMS];
static uint32_t rxOutputs[4][ITEMS];
static unsigned stagingFail;
static unsigned stagingReserved;
static unsigned hardwareUnbounded;
static unsigned safetyAtEncoder;
static unsigned reservedTx;
static unsigned failureStep;
static unsigned cancelAtEnable;

ErrorCode hal_big_static_alloc(uint32_t size, void **slot)
{
    TEST_ASSERT_EQUAL(sizeof stagingModel, size);
    if (!stagingReserved && stagingFail)
    {
        *slot = NULL;
        return SYS_OUT_OF_MEMORY;
    }
    stagingReserved = 1;
    *slot = stagingModel;
    return ERR_OK;
}
#endif
static Completion completion(unsigned id)
{
    return (Completion){(HalQueue *)&queueToken, (uint16_t)id};
}

void setUp(void)
{
    memset(jobs, 0, sizeof jobs);
    worker = NULL;
    guard = portMUX_INITIALIZER_UNLOCKED;
    memset(channels, 0, sizeof channels);
    memset(copies, 0, sizeof copies);
    memset(copiesInUse, 0, sizeof copiesInUse);
    notifyPending = lastTaken = lastWaitTicks = enqueueAtIdleWait = 0;
#if defined(SBB_EXPERIMENT_RMT_CHANNEL_POOL) && SBB_EXPERIMENT_RMT_CHANNEL_POOL
    rx_used = tx_used = 0;
    pulse_tx_staging_storage = NULL;
    stagingFail = stagingReserved = hardwareUnbounded = safetyAtEncoder = reservedTx = failureStep =
        cancelAtEnable = 0;
    TEST_ASSERT_EQUAL(ERR_OK, hal_pulse_storage_init());
#endif
    copy_count = noticeCount = queue_full = deleteBusy = encoderBusy = taskFail = 0;
    rounds = leaseMask = releases = setupFail = 0;
    inhibited = 0;
    now = 0;
    driver = NULL;
    memset(output, 0, sizeof output);

    for (unsigned i = 0; i < ITEMS; ++i)
    {
        uint32_t selectedFlags = (i + 1);
        if (i & 1)
        {
            selectedFlags |= 0x80000000u;
        }
        input[i] = selectedFlags;
    }
}

void tearDown(void)
{
}

uint64_t hal_time_us(void)
{
    return now;
}

ErrorCode hal_safety_output_state(uint8_t *value)
{
    *value = inhibited;
    return ERR_OK;
}

ErrorCode hal_pin_mode(RowId row, PinMode mode)
{
    TEST_ASSERT_LESS_THAN(BOARD_ROW_COUNT, row);
    TEST_ASSERT_EQUAL(PIN_INPUT, mode);
    return ERR_OK;
}

ErrorCode platform_row_digital_claim(uint16_t rows)
{
    if (leaseMask & rows)
    {
        return HAL_BUSY;
    }
    leaseMask |= rows;
    return ERR_OK;
}

void platform_row_digital_release(uint16_t rows)
{
    TEST_ASSERT_EQUAL(rows, leaseMask & rows);
    leaseMask &= ~rows;
    ++releases;
}

BaseType_t xTaskCreatePinnedToCore(TaskFunction_t fn, const char *name, uint32_t stack, void *arg,
                                   UBaseType_t priority, TaskHandle_t *out, BaseType_t core)
{
    TEST_ASSERT_EQUAL_STRING("pulse", name);
    TEST_ASSERT_EQUAL(4096, stack);
    TEST_ASSERT_NULL(arg);
    TEST_ASSERT_EQUAL(4, priority);
    TEST_ASSERT_EQUAL(0, core);
    if (taskFail)
    {
        return 0;
    }
    driver = fn;
    *out = &taskToken;
    return pdPASS;
}

void xTaskNotifyGive(TaskHandle_t handle)
{
    TEST_ASSERT_EQUAL_PTR(&taskToken, handle);
    ++notifyPending;
}

void vTaskNotifyGiveFromISR(TaskHandle_t handle, BaseType_t *woken)
{
    TEST_ASSERT_EQUAL_PTR(&taskToken, handle);
    ++notifyPending;
    *woken = pdFALSE;
}

uint32_t ulTaskNotifyTake(BaseType_t clear, TickType_t ticks)
{
    TEST_ASSERT_EQUAL(pdTRUE, clear);
    lastWaitTicks = ticks;
#if defined(SBB_EXPERIMENT_PULSE_IDLE_NOTIFY_WAIT) && SBB_EXPERIMENT_PULSE_IDLE_NOTIFY_WAIT
    unsigned active = 0;

    for (unsigned r = 0; r < BOARD_ROW_COUNT; ++r)
    {
        if (jobs[r].state != IDLE)
        {
            active = 1;
        }
    }
    UNITY_INT selectedExpected;
    if (active)
    {
        selectedExpected = 1;
    }
    else
    {
        selectedExpected = portMAX_DELAY;
    }
    TEST_ASSERT_EQUAL(selectedExpected, ticks);
    if (!active && enqueueAtIdleWait)
    {
        enqueueAtIdleWait = 0;
        TEST_ASSERT_EQUAL(ERR_OK, hal_pulse_send(1, input, ITEMS, completion(42)));
    }
#else
    TEST_ASSERT_EQUAL(1, ticks);
#endif
    lastTaken = notifyPending;
    notifyPending = 0;
    if ((ticks == portMAX_DELAY && !lastTaken) || !--rounds)
    {
        longjmp(pauseTask, 1);
    }
    return lastTaken;
}

static void run(unsigned count)
{
    TEST_ASSERT_NOT_NULL(driver);
    rounds = count;
    if (!setjmp(pauseTask))
    {
        driver(NULL);
    }
#if defined(SBB_EXPERIMENT_RMT_CHANNEL_POOL) && SBB_EXPERIMENT_RMT_CHANNEL_POOL
    unsigned rx = 0;
    unsigned tx = 0;

    for (unsigned r = 0; r < BOARD_ROW_COUNT; ++r)
    {
        if (jobs[r].channel)
        {
            if (jobs[r].rx)
            {
                ++rx;
            }
            else
            {
                ++tx;
            }
        }
    }
    TEST_ASSERT_EQUAL(rx, __builtin_popcount(rx_used));
    TEST_ASSERT_EQUAL(tx, __builtin_popcount(tx_used));
#endif
}

static esp_err_t newChannel(unsigned rx, rmt_channel_handle_t *out)
{
    if (setupFail)
    {
        return ESP_FAIL;
    }
#if defined(SBB_EXPERIMENT_RMT_CHANNEL_POOL) && SBB_EXPERIMENT_RMT_CHANNEL_POOL
    unsigned n;
    if (rx)
    {
        n = 0;
    }
    else
    {
        n = reservedTx;
    }

    for (unsigned i = 0; i < BOARD_ROW_COUNT; ++i)
    {
        if (channels[i].used && channels[i].rx == rx)
        {
            ++n;
        }
    }
    if (!hardwareUnbounded && n >= 4)
    {
        return ESP_FAIL;
    }
#endif
    for (unsigned i = 0; i < BOARD_ROW_COUNT; ++i)
    {
        if (!channels[i].used)
        {
            channels[i] = (Channel){.used = 1, .rx = rx};
            *out = &channels[i];
            return ESP_OK;
        }
    }
    return ESP_FAIL;
}

esp_err_t rmt_new_tx_channel(const rmt_tx_channel_config_t *c, rmt_channel_handle_t *out)
{
    TEST_ASSERT_EQUAL(10000000, c->resolution_hz);
    TEST_ASSERT_EQUAL(48, c->mem_block_symbols);
    TEST_ASSERT_EQUAL(1, c->trans_queue_depth);
    return newChannel(0, out);
}

esp_err_t rmt_new_rx_channel(const rmt_rx_channel_config_t *c, rmt_channel_handle_t *out)
{
    TEST_ASSERT_EQUAL(10000000, c->resolution_hz);
    TEST_ASSERT_EQUAL(48, c->mem_block_symbols);
    return newChannel(1, out);
}

esp_err_t rmt_enable(rmt_channel_handle_t c)
{
    TEST_ASSERT_NOT_NULL(c);
#if defined(SBB_EXPERIMENT_RMT_CHANNEL_POOL) && SBB_EXPERIMENT_RMT_CHANNEL_POOL
    if (failureStep == 3)
    {
        return ESP_FAIL;
    }
    if (cancelAtEnable && !((Channel *)c)->rx)
    {
        PulseJob *job = ((Channel *)c)->arg;
        TEST_ASSERT_EQUAL(ERR_OK, hal_pulse_cancel((RowId)(job - jobs), job->done.operation_id));
    }
#endif
    return ESP_OK;
}

esp_err_t rmt_disable(rmt_channel_handle_t c)
{
    ((Channel *)c)->active = 0;
    return ESP_OK;
}

esp_err_t rmt_del_channel(rmt_channel_handle_t handle)
{
    Channel *c = handle;
    if (deleteBusy)
    {
        return ESP_FAIL;
    }
    TEST_ASSERT_EQUAL(0, c->active);
    c->used = 0;
    return ESP_OK;
}

esp_err_t rmt_new_copy_encoder(const rmt_copy_encoder_config_t *c, rmt_encoder_handle_t *out)
{
    (void)c;
#if defined(SBB_EXPERIMENT_RMT_CHANNEL_POOL) && SBB_EXPERIMENT_RMT_CHANNEL_POOL
    if (safetyAtEncoder)
    {
        inhibited = 1;
    }
    if (failureStep == 1)
    {
        return ESP_FAIL;
    }
#endif
    for (unsigned i = 0; i < BOARD_ROW_COUNT; ++i)
    {
        if (!copiesInUse[i])
        {
            copiesInUse[i] = 1;
            *out = &copies[i];
            ++copy_count;
            return ESP_OK;
        }
    }
    return ESP_FAIL;
}

esp_err_t rmt_del_encoder(rmt_encoder_handle_t e)
{
    if (encoderBusy)
    {
        return ESP_FAIL;
    }
    if (e->del)
    {
        return e->del(e);
    }

    for (unsigned i = 0; i < BOARD_ROW_COUNT; ++i)
    {
        if (e == &copies[i])
        {
            TEST_ASSERT_TRUE(copiesInUse[i]);
            copiesInUse[i] = 0;
            return ESP_OK;
        }
    }
    return ESP_FAIL;
}

esp_err_t rmt_encoder_reset(rmt_encoder_handle_t e)
{
    (void)e;
    return ESP_OK;
}

esp_err_t rmt_tx_register_event_callbacks(rmt_channel_handle_t handle,
                                          const rmt_tx_event_callbacks_t *cb, void *arg)
{
    Channel *c = handle;
#if defined(SBB_EXPERIMENT_RMT_CHANNEL_POOL) && SBB_EXPERIMENT_RMT_CHANNEL_POOL
    if (failureStep == 2)
    {
        return ESP_FAIL;
    }
#endif
    c->tx_cb = *cb;
    c->arg = arg;
    return ESP_OK;
}

esp_err_t rmt_rx_register_event_callbacks(rmt_channel_handle_t handle,
                                          const rmt_rx_event_callbacks_t *cb, void *arg)
{
    Channel *c = handle;
#if defined(SBB_EXPERIMENT_RMT_CHANNEL_POOL) && SBB_EXPERIMENT_RMT_CHANNEL_POOL
    if (failureStep == 2)
    {
        return ESP_FAIL;
    }
#endif
    c->rx_cb = *cb;
    c->arg = arg;
    return ESP_OK;
}

esp_err_t rmt_transmit(rmt_channel_handle_t handle, rmt_encoder_handle_t e, const void *data,
                       size_t bytes, const rmt_transmit_config_t *cfg)
{
    Channel *c = handle;
#if defined(SBB_EXPERIMENT_RMT_CHANNEL_POOL) && SBB_EXPERIMENT_RMT_CHANNEL_POOL
    if (failureStep == 4)
    {
        return ESP_FAIL;
    }
    unsigned internal = 0;

    for (unsigned i = 0; i < TX_SLOTS; ++i)
    {
        if (data == (const void *)tx_pool[i])
        {
            internal = 1;
        }
    }
    TEST_ASSERT_TRUE(internal);
#endif
    TEST_ASSERT_NOT_NULL(e);
    TEST_ASSERT_EQUAL(0, c->rx);
    TEST_ASSERT_EQUAL(0, cfg->loop_count);
    TEST_ASSERT_LESS_OR_EQUAL(sizeof c->snapshot, bytes);
    c->payload = data;
    c->bytes = bytes;
    c->active = 1;
    memcpy(c->snapshot, data, bytes);
    return ESP_OK;
}

esp_err_t rmt_receive(rmt_channel_handle_t handle, void *data, size_t bytes,
                      const rmt_receive_config_t *cfg)
{
    Channel *c = handle;
#if defined(SBB_EXPERIMENT_RMT_CHANNEL_POOL) && SBB_EXPERIMENT_RMT_CHANNEL_POOL
    if (failureStep == 4)
    {
        return ESP_FAIL;
    }
    unsigned internal = 0;

    for (unsigned i = 0; i < RX_SLOTS; ++i)
    {
        if (data == (void *)rx_pool[i])
        {
            internal = 1;
        }
    }
    TEST_ASSERT_TRUE(internal);
#endif
    TEST_ASSERT_EQUAL(1, c->rx);
    TEST_ASSERT_EQUAL(WORDS * 4, bytes);
    TEST_ASSERT_EQUAL(100, cfg->signal_range_min_ns);
    TEST_ASSERT_EQUAL(100000, cfg->signal_range_max_ns);
    c->payload = data;
    c->bytes = bytes;
    c->active = 1;
    return ESP_OK;
}

ErrorCode hal_queue_send(HalQueue *q, const void *item)
{
    TEST_ASSERT_EQUAL_PTR(&queueToken, q);
    if (queue_full)
    {
        return HAL_BUSY;
    }
    TEST_ASSERT_LESS_THAN(64, noticeCount);
    notices[noticeCount++] = *(const HalCompletion *)item;
    return ERR_OK;
}

static void sent(unsigned row)
{
    Channel *c = jobs[row].channel;
    TEST_ASSERT_NOT_NULL(c);
    TEST_ASSERT_EQUAL_MEMORY(c->snapshot, c->payload, c->bytes);
    c->tx_cb.on_trans_done(c, NULL, c->arg);
}

static void received(unsigned row, unsigned n)
{
    Channel *c = jobs[row].channel;
    rmt_rx_done_event_data_t e = {.num_symbols = n};
    TEST_ASSERT_NOT_NULL(c);
    c->rx_cb.on_recv_done(c, &e, c->arg);
}

static ErrorCode sendRow(unsigned row, unsigned id)
{
    return hal_pulse_send((RowId)row, input, ITEMS, completion(id));
}

static ErrorCode receiveRow(unsigned row, unsigned id)
{
    return hal_pulse_receive((RowId)row, output, ITEMS, 100, 1000, completion(id));
}

static void test_storage_budget_and_all_row_descriptors(void)
{
    TEST_ASSERT_EQUAL(16, BOARD_ROW_COUNT);
    TEST_ASSERT_EQUAL(256, ITEMS);
    TEST_ASSERT_EQUAL(512, WORDS);
#if defined(SBB_EXPERIMENT_RMT_CHANNEL_POOL) && SBB_EXPERIMENT_RMT_CHANNEL_POOL
    TEST_ASSERT_EQUAL(8192, sizeof rx_pool);
    TEST_ASSERT_EQUAL(4096, sizeof tx_pool);
    TEST_ASSERT_EQUAL(16384, sizeof stagingModel);
    TEST_ASSERT_LESS_THAN(32768, sizeof jobs + sizeof rx_pool + sizeof tx_pool);
#else
    TEST_ASSERT_EQUAL_PTR(jobs[0].items, jobs[0].words);
    TEST_ASSERT_EQUAL(1024, sizeof jobs[0].items);
    TEST_ASSERT_EQUAL(2048, sizeof jobs[0].words);
#endif
    TEST_ASSERT_EQUAL(16, sizeof jobs / sizeof jobs[0]);

    for (unsigned r = 0; r < BOARD_ROW_COUNT; ++r)
    {
        TEST_ASSERT_EQUAL(ERR_OK, sendRow(r, r + 1));
    }
    TEST_ASSERT_EQUAL(0xffff, leaseMask);

    for (unsigned r = 0; r < BOARD_ROW_COUNT; ++r)
    {
        TEST_ASSERT_EQUAL(HAL_BUSY, receiveRow(r, 99));
    }
}

static void test_full_tx_snapshot_then_full_rx_same_row(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, sendRow(0, 10));
    memset(input, 0, sizeof input);
    run(1);
    Channel *c = jobs[0].channel;

    for (unsigned i = 0; i < ITEMS; ++i)
    {
        uint32_t selectedFlags2 = (i + 1);
        if (i & 1)
        {
            selectedFlags2 |= 0x80000000u;
        }
        TEST_ASSERT_EQUAL(selectedFlags2, ((const uint32_t *)c->payload)[i]);
    }
    TEST_ASSERT_EQUAL(HAL_BUSY, receiveRow(0, 11));
    sent(0);
    run(1);
    TEST_ASSERT_EQUAL(1, noticeCount);
    TEST_ASSERT_EQUAL(10, notices[0].operation_id);
    TEST_ASSERT_EQUAL(ERR_OK, receiveRow(0, 12));
    run(1);
    c = jobs[0].channel;

    for (unsigned i = 0; i < WORDS; ++i)
    {
        ((uint32_t *)c->payload)[i] = 0x00018001u;
    }
    received(0, WORDS);
    run(1);
    TEST_ASSERT_EQUAL(2, noticeCount);
    TEST_ASSERT_EQUAL(ITEMS, notices[1].length);

    for (unsigned i = 0; i < ITEMS; ++i)
    {
        UNITY_INT selectedExpected2;
        if (i & 1)
        {
            selectedExpected2 = 1u;
        }
        else
        {
            selectedExpected2 = 0x80000001u;
        }
        TEST_ASSERT_EQUAL(selectedExpected2, output[i]);
    }
    input[0] = 0x80000025u;
    TEST_ASSERT_EQUAL(ERR_OK, sendRow(0, 13));
    run(1);
    sent(0);
    run(1);
    TEST_ASSERT_EQUAL(3, noticeCount);
}

static void test_different_rows_never_alias(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, sendRow(0, 20));
    TEST_ASSERT_EQUAL(ERR_OK, receiveRow(1, 21));
    run(1);
    Channel *tx = jobs[0].channel;
    Channel *rx = jobs[1].channel;
    TEST_ASSERT_NOT_EQUAL((uintptr_t)tx->payload, (uintptr_t)rx->payload);
    memset((void *)rx->payload, 0xa5, rx->bytes);
    TEST_ASSERT_EQUAL_MEMORY(tx->snapshot, tx->payload, tx->bytes);
    sent(0);
    received(1, 0);
    run(1);
    TEST_ASSERT_EQUAL(2, noticeCount);
    TEST_ASSERT_EQUAL(0, leaseMask);
}

static void test_notice_backpressure_keeps_both_directions_busy(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, sendRow(0, 30));
    run(1);
    queue_full = 1;
    sent(0);
    run(2);
    TEST_ASSERT_EQUAL(NOTICE, jobs[0].state);
    TEST_ASSERT_EQUAL(0, noticeCount);
    TEST_ASSERT_EQUAL(HAL_BUSY, hal_pulse_quiescent(0));
    TEST_ASSERT_EQUAL(HAL_BUSY, receiveRow(0, 31));
    TEST_ASSERT_EQUAL(HAL_BUSY, sendRow(0, 32));
    queue_full = 0;
    run(1);
    TEST_ASSERT_EQUAL(ERR_OK, hal_pulse_quiescent(0));
    TEST_ASSERT_EQUAL(30, notices[0].operation_id);
    TEST_ASSERT_EQUAL(ERR_OK, receiveRow(0, 33));
}

static void test_cancel_and_incomplete_channel_or_encoder_cleanup(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, sendRow(0, 40));
    run(1);
    deleteBusy = 1;
    TEST_ASSERT_EQUAL(ERR_OK, hal_pulse_cancel(0, 40));
    run(2);
    TEST_ASSERT_EQUAL(FINISHING, jobs[0].state);
    TEST_ASSERT_EQUAL(0, noticeCount);
    TEST_ASSERT_EQUAL(1, leaseMask);
    TEST_ASSERT_EQUAL(HAL_BUSY, receiveRow(0, 41));
    deleteBusy = 0;
    encoderBusy = 1;
    run(1);
    TEST_ASSERT_EQUAL(FINISHING, jobs[0].state);
    TEST_ASSERT_EQUAL(1, leaseMask);
    TEST_ASSERT_EQUAL(HAL_BUSY, receiveRow(0, 42));
    encoderBusy = 0;
    run(1);
    TEST_ASSERT_EQUAL(1, noticeCount);
    TEST_ASSERT_EQUAL(HAL_TIMEOUT, notices[0].status);
    TEST_ASSERT_EQUAL(40, notices[0].operation_id);
    TEST_ASSERT_EQUAL(ERR_OK, receiveRow(0, 43));
    run(1);
    TEST_ASSERT_EQUAL(ERR_OK, hal_pulse_cancel(0, 43));
    run(1);
    TEST_ASSERT_EQUAL(43, notices[1].operation_id);
    TEST_ASSERT_EQUAL(HAL_TIMEOUT, notices[1].status);
}

static void test_timeout_and_late_irq_do_not_release_notice_early(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, receiveRow(0, 50));
    run(1);
    Channel *c = jobs[0].channel;
    deleteBusy = 1;
    now = 1001;
    run(1);
    received(0, WORDS);
    run(1);
    TEST_ASSERT_EQUAL(FINISHING, jobs[0].state);
    TEST_ASSERT_EQUAL(0, noticeCount);
    TEST_ASSERT_EQUAL(HAL_BUSY, sendRow(0, 51));
    deleteBusy = 0;
    queue_full = 1;
    run(1);
    TEST_ASSERT_EQUAL(NOTICE, jobs[0].state);
    TEST_ASSERT_EQUAL(0, noticeCount);
    c->rx_cb.on_recv_done(c, &(rmt_rx_done_event_data_t){WORDS}, c->arg);
    run(1);
    queue_full = 0;
    run(1);
    TEST_ASSERT_EQUAL(1, noticeCount);
    TEST_ASSERT_EQUAL(HAL_TIMEOUT, notices[0].status);
    TEST_ASSERT_EQUAL(0, notices[0].length);
    TEST_ASSERT_EQUAL(ERR_OK, sendRow(0, 52));
}

static void test_setup_failure_cancel_queued_and_safety_keep_existing_statuses(void)
{
    taskFail = 1;
    TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY, sendRow(0, 60));
    taskFail = 0;
    setupFail = 1;
    TEST_ASSERT_EQUAL(ERR_OK, receiveRow(0, 61));
    run(1);
    TEST_ASSERT_EQUAL(HAL_IO, notices[0].status);
    TEST_ASSERT_EQUAL(0, leaseMask);
    setupFail = 0;
    TEST_ASSERT_EQUAL(ERR_OK, sendRow(0, 62));
    TEST_ASSERT_EQUAL(ERR_OK, hal_pulse_cancel(0, 62));
    run(1);
    TEST_ASSERT_EQUAL(HAL_TIMEOUT, notices[1].status);
    inhibited = 1;
    TEST_ASSERT_EQUAL(ERR_OK, sendRow(0, 63));
    run(1);
    TEST_ASSERT_EQUAL(SAF_OVERCURRENT, notices[2].status);
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, hal_pulse_send(0, input, ITEMS + 1, completion(64)));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,
                      hal_pulse_receive(0, output, ITEMS + 1, 100, 1000, completion(65)));
}
#if defined(SBB_EXPERIMENT_RMT_CHANNEL_POOL) && SBB_EXPERIMENT_RMT_CHANNEL_POOL
static void test_sixteen_snapshots_keep_data_and_physical_channel_limit(void)
{
    for (unsigned r = 0; r < 16; ++r)
    {
        input[0] = r + 1;
        TEST_ASSERT_EQUAL(ERR_OK, sendRow(r, r + 1));
    }
    memset(input, 0, sizeof input);
    run(1);
    TEST_ASSERT_EQUAL(15, tx_used);
    TEST_ASSERT_EQUAL(12, noticeCount);

    for (unsigned r = 0; r < 4; ++r)
    {
        Channel *c = jobs[r].channel;
        TEST_ASSERT_EQUAL(r + 1, ((const uint32_t *)c->payload)[0]);
        TEST_ASSERT_TRUE(c->payload == (const void *)tx_pool[jobs[r].slot]);
        sent(r);
    }
    run(1);
    TEST_ASSERT_EQUAL(16, noticeCount);
    TEST_ASSERT_EQUAL(0, tx_used);
    TEST_ASSERT_EQUAL(0, leaseMask);
}

static void test_full_rx_pool_preserves_conversion_and_tx_independence(void)
{
    for (unsigned r = 0; r < 4; ++r)
    {
        TEST_ASSERT_EQUAL(ERR_OK,
                          hal_pulse_receive(r, rxOutputs[r], ITEMS, 100, 1000, completion(r + 1)));
    }
    TEST_ASSERT_EQUAL(ERR_OK, receiveRow(4, 5));

    for (unsigned r = 8; r < 12; ++r)
    {
        TEST_ASSERT_EQUAL(ERR_OK, sendRow(r, r + 1));
    }
    run(1);
    TEST_ASSERT_EQUAL(15, rx_used);
    TEST_ASSERT_EQUAL(15, tx_used);
    TEST_ASSERT_EQUAL(1, noticeCount);
    TEST_ASSERT_EQUAL(HAL_IO, notices[0].status);

    for (unsigned r = 0; r < 4; ++r)
    {
        Channel *c = jobs[r].channel;
        TEST_ASSERT_TRUE(c->payload == (const void *)rx_pool[jobs[r].slot]);

        for (unsigned k = 0; k < WORDS; ++k)
        {
            ((uint32_t *)c->payload)[k] = ((r + 1) << 16) | 0x8000u | (r + 1);
        }
        received(r, WORDS);
    }

    for (unsigned r = 8; r < 12; ++r)
    {
        sent(r);
    }
    run(1);

    for (unsigned r = 0; r < 4; ++r)
    {
        TEST_ASSERT_EQUAL(0x80000000u | (r + 1), rxOutputs[r][0]);
        TEST_ASSERT_EQUAL(r + 1, rxOutputs[r][1]);
    }
    TEST_ASSERT_EQUAL(0, rx_used);
    TEST_ASSERT_EQUAL(0, tx_used);
    TEST_ASSERT_EQUAL(0, leaseMask);
}

static void test_encoder_failure_releases_only_stopped_tx_payload(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, sendRow(0, 1));
    run(1);
    sent(0);
    encoderBusy = 1;
    run(1);
    TEST_ASSERT_EQUAL(FINISHING, jobs[0].state);
    TEST_ASSERT_EQUAL(0, tx_used);
    TEST_ASSERT_EQUAL(0, noticeCount);
    TEST_ASSERT_EQUAL(ERR_OK, sendRow(1, 2));
    run(1);
    TEST_ASSERT_EQUAL(1, tx_used);
    TEST_ASSERT_EQUAL(0, jobs[1].slot);
    encoderBusy = 0;
    sent(1);
    run(1);
    TEST_ASSERT_EQUAL(2, noticeCount);
    TEST_ASSERT_EQUAL(0, tx_used);
}

static void test_failed_channel_delete_retains_rx_buffer(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, receiveRow(0, 1));
    run(1);
    uint8_t first = jobs[0].slot;
    TEST_ASSERT_EQUAL(ERR_OK, hal_pulse_cancel(0, 1));
    deleteBusy = 1;
    run(2);
    TEST_ASSERT_EQUAL(1, rx_used);
    TEST_ASSERT_EQUAL(ERR_OK, receiveRow(1, 2));
    run(1);
    TEST_ASSERT_NOT_EQUAL(first, jobs[1].slot);
    TEST_ASSERT_EQUAL(3, rx_used);
    deleteBusy = 0;
    received(1, 0);
    run(1);
    TEST_ASSERT_EQUAL(0, rx_used);
    TEST_ASSERT_EQUAL(2, noticeCount);
}

static void test_pool_backpressure_and_exhaustion_never_use_psram(void)
{
    for (unsigned r = 0; r < 4; ++r)
    {
        TEST_ASSERT_EQUAL(ERR_OK, sendRow(r, r + 1));
    }
    run(1);
    TEST_ASSERT_EQUAL(15, tx_used);
    hardwareUnbounded = 1;
    TEST_ASSERT_EQUAL(ERR_OK, sendRow(4, 5));
    run(1);
    TEST_ASSERT_EQUAL(HAL_IO, notices[0].status);
    TEST_ASSERT_NULL(jobs[4].channel);
    TEST_ASSERT_EQUAL(15, tx_used);
    queue_full = 1;

    for (unsigned r = 0; r < 4; ++r)
    {
        sent(r);
    }
    run(1);
    TEST_ASSERT_EQUAL(0, tx_used);

    for (unsigned r = 0; r < 4; ++r)
    {
        TEST_ASSERT_EQUAL(NOTICE, jobs[r].state);
    }
    TEST_ASSERT_EQUAL(ERR_OK, sendRow(5, 6));
    run(1);
    TEST_ASSERT_EQUAL(1, tx_used);
    sent(5);
    run(1);
    queue_full = 0;
    run(1);
    TEST_ASSERT_EQUAL(0, tx_used);
}

static void test_partial_setup_errors_and_cancel_after_copy_leave_no_slots(void)
{
    for (unsigned stage = 0; stage < 5; ++stage)
    {
        for (unsigned repeat = 0; repeat < 5; ++repeat)
        {
            copy_count = noticeCount = 0;
            setupFail = stage == 0;
            failureStep = stage;
            TEST_ASSERT_EQUAL(ERR_OK, sendRow(0, 1));
            run(1);
            TEST_ASSERT_EQUAL(HAL_IO, notices[0].status);
            TEST_ASSERT_EQUAL(0, tx_used);
            TEST_ASSERT_EQUAL(0, leaseMask);
            TEST_ASSERT_EQUAL(ERR_OK, hal_pulse_quiescent(0));
            if (stage != 1)
            {
                TEST_ASSERT_EQUAL(ERR_OK, receiveRow(1, 2));
                run(1);
                TEST_ASSERT_EQUAL(HAL_IO, notices[1].status);
                TEST_ASSERT_EQUAL(0, rx_used);
                TEST_ASSERT_EQUAL(0, leaseMask);
            }
        }
    }
    setupFail = failureStep = 0;
    copy_count = noticeCount = 0;
    cancelAtEnable = 1;
    TEST_ASSERT_EQUAL(ERR_OK, sendRow(0, 3));
    run(1);
    TEST_ASSERT_EQUAL(HAL_TIMEOUT, notices[0].status);
    TEST_ASSERT_EQUAL(0, tx_used);
    TEST_ASSERT_EQUAL(0, leaseMask);
}

static void test_startup_error_idempotence_and_safety_after_copy(void)
{
    void *first = pulse_tx_staging_storage;
    TEST_ASSERT_EQUAL(ERR_OK, hal_pulse_storage_init());
    TEST_ASSERT_EQUAL_PTR(first, pulse_tx_staging_storage);
    stagingFail = 1;
    TEST_ASSERT_EQUAL(ERR_OK, hal_pulse_storage_init());
    TEST_ASSERT_EQUAL_PTR(first, pulse_tx_staging_storage);
    stagingReserved = 0;
    pulse_tx_staging_storage = NULL;
    TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY, hal_pulse_storage_init());
    TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY, sendRow(0, 1));
    TEST_ASSERT_EQUAL(0, leaseMask);
    stagingFail = 0;
    TEST_ASSERT_EQUAL(ERR_OK, hal_pulse_storage_init());
    safetyAtEncoder = 1;
    TEST_ASSERT_EQUAL(ERR_OK, sendRow(0, 2));
    run(1);
    TEST_ASSERT_EQUAL(SAF_OVERCURRENT, notices[0].status);
    TEST_ASSERT_EQUAL(0, tx_used);
    TEST_ASSERT_EQUAL(0, leaseMask);
    inhibited = 0;
    safetyAtEncoder = 0;
    reservedTx = 1;

    for (unsigned r = 0; r < 4; ++r)
    {
        TEST_ASSERT_EQUAL(ERR_OK, sendRow(r, r + 3));
    }
    run(1);
    TEST_ASSERT_EQUAL(7, tx_used);
    TEST_ASSERT_EQUAL(HAL_IO, notices[1].status);

    for (unsigned r = 0; r < 3; ++r)
    {
        sent(r);
    }
    run(1);
    TEST_ASSERT_EQUAL(0, tx_used);
}
#endif
#if defined(SBB_EXPERIMENT_PULSE_IDLE_NOTIFY_WAIT) && SBB_EXPERIMENT_PULSE_IDLE_NOTIFY_WAIT
static void test_idle_notification_wakes_and_preparing_keeps_original_tick(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, sendRow(0, 1));
    run(1);
    TEST_ASSERT_EQUAL(1, lastWaitTicks);
    sent(0);
    run(1);
    TEST_ASSERT_EQUAL(portMAX_DELAY, lastWaitTicks);
    jobs[1].state = PREPARING;
    run(2);
    TEST_ASSERT_EQUAL(1, lastWaitTicks);
    jobs[1].state = IDLE;
    run(1);
    TEST_ASSERT_EQUAL(portMAX_DELAY, lastWaitTicks);
    TEST_ASSERT_EQUAL(ERR_OK, sendRow(1, 2));
    TEST_ASSERT_TRUE(notifyPending > 0);
    run(1);
    TEST_ASSERT_EQUAL(RUNNING, jobs[1].state);
    sent(1);
    run(1);
    TEST_ASSERT_EQUAL(portMAX_DELAY, lastWaitTicks);
}

static void test_notification_between_empty_scan_and_wait_is_latched(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, sendRow(0, 1));
    run(1);
    sent(0);
    run(1);
    notifyPending = 0;
    enqueueAtIdleWait = 1;
    run(1);
    TEST_ASSERT_EQUAL(QUEUED, jobs[1].state);
    TEST_ASSERT_TRUE(lastTaken > 0);
    run(1);
    TEST_ASSERT_EQUAL(RUNNING, jobs[1].state);
    sent(1);
    run(1);
    TEST_ASSERT_EQUAL(portMAX_DELAY, lastWaitTicks);
}

static void test_one_hundred_idle_work_cycles_keep_every_completion(void)
{
    for (unsigned n = 0; n < 100; ++n)
    {
        noticeCount = 0;
        unsigned row = n % BOARD_ROW_COUNT;
        TEST_ASSERT_EQUAL(ERR_OK, sendRow(row, n + 1));
        run(1);
        sent(row);
        run(1);
        TEST_ASSERT_EQUAL(1, noticeCount);
        TEST_ASSERT_EQUAL(n + 1, notices[0].operation_id);
        TEST_ASSERT_EQUAL(IDLE, jobs[row].state);
        TEST_ASSERT_EQUAL(portMAX_DELAY, lastWaitTicks);
    }
}
#endif
int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_storage_budget_and_all_row_descriptors);
    RUN_TEST(test_full_tx_snapshot_then_full_rx_same_row);
    RUN_TEST(test_different_rows_never_alias);
    RUN_TEST(test_notice_backpressure_keeps_both_directions_busy);
    RUN_TEST(test_cancel_and_incomplete_channel_or_encoder_cleanup);
    RUN_TEST(test_timeout_and_late_irq_do_not_release_notice_early);
    RUN_TEST(test_setup_failure_cancel_queued_and_safety_keep_existing_statuses);
#if defined(SBB_EXPERIMENT_RMT_CHANNEL_POOL) && SBB_EXPERIMENT_RMT_CHANNEL_POOL
    RUN_TEST(test_sixteen_snapshots_keep_data_and_physical_channel_limit);
    RUN_TEST(test_full_rx_pool_preserves_conversion_and_tx_independence);
    RUN_TEST(test_encoder_failure_releases_only_stopped_tx_payload);
    RUN_TEST(test_failed_channel_delete_retains_rx_buffer);
    RUN_TEST(test_pool_backpressure_and_exhaustion_never_use_psram);
    RUN_TEST(test_startup_error_idempotence_and_safety_after_copy);
    RUN_TEST(test_partial_setup_errors_and_cancel_after_copy_leave_no_slots);
#endif
#if defined(SBB_EXPERIMENT_PULSE_IDLE_NOTIFY_WAIT) && SBB_EXPERIMENT_PULSE_IDLE_NOTIFY_WAIT
    RUN_TEST(test_idle_notification_wakes_and_preparing_keeps_original_tick);
    RUN_TEST(test_notification_between_empty_scan_and_wait_is_latched);
    RUN_TEST(test_one_hundred_idle_work_cycles_keep_every_completion);
#endif
    return UNITY_END();
}
