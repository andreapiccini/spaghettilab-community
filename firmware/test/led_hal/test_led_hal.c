/** Actual target LED state machine; controlled task/SDK effects, not RTOS proof. */
#include <setjmp.h>
#include <string.h>
#include "unity.h"
#include "hal_led_strip.h"
#include "hal_platform_services.h"
#include "error_codes.h"
#ifndef LED_HAL_SOURCE
#define LED_HAL_SOURCE "../../platform/esp32s3/hal_led_strip_esp32s3.c"
#endif
#include LED_HAL_SOURCE
static int channelToken;
static int bytesToken;
static int copyToken;
static int taskToken;
static int queueToken;
static TaskFunction_t task;
static jmp_buf scheduler;
static unsigned budget;
static unsigned wakes;
static unsigned resumeTask;
static unsigned taskCalls;
static unsigned channelCalls;
static unsigned bytesCalls;
static unsigned copyCalls;
static unsigned enableCalls;
static unsigned disableCalls;
static unsigned deleteCalls;
static unsigned encoderDeletes;
static unsigned txCalls;
static unsigned waitCalls;
static unsigned noticeAttempts;
static unsigned notices;
static unsigned inflight;
static uint8_t taskFail;
static uint8_t preempt;
static uint8_t reenter;
static uint8_t queue_full;
static uint8_t disableFail;
static uint8_t deleteFail;
static uint8_t encoderDeleteFail;
static uint8_t sdkReenter;
static unsigned failSetup;
static unsigned failTx;
static unsigned partialWait;
static esp_err_t waitError;
static uint64_t now;
static uint8_t colors[16][3];
static uint8_t snapshot[48];
static const uint8_t *payload;
static HalCompletion observed;
static ErrorCode reentrantResult;
static rmt_tx_event_callbacks_t callbacks;
static void runDriver(unsigned rounds);

void setUp(void)
{
#if LED_HAL_LEGACY
    ledBusy = false;
    pendingTransactions = 0;
#else
    atomic_store(&led_state, LED_IDLE);
    led_worker = NULL;
    enabled = ready = 0;
    drain_deadline = 0;
#endif
    led_channel = bytes_encoder = copy_encoder = NULL;
    led_done = (Completion){0};
    memset(grb, 0, sizeof grb);
    task = NULL;
    budget = wakes = resumeTask = taskCalls = channelCalls = bytesCalls = copyCalls = enableCalls =
        disableCalls = deleteCalls = encoderDeletes = txCalls = waitCalls = noticeAttempts =
            notices = inflight = 0;
    taskFail = preempt = reenter = queue_full = disableFail = deleteFail = encoderDeleteFail =
        sdkReenter = 0;
    failSetup = failTx = partialWait = 0;
    waitError = ESP_OK;
    now = 0;
    payload = NULL;
    memset(&callbacks, 0, sizeof callbacks);

    for (unsigned i = 0; i < 16; ++i)
    {
        colors[i][0] = (uint8_t)(i + 1);
        colors[i][1] = (uint8_t)(i + 33);
        colors[i][2] = (uint8_t)(i + 65);
    }
}

void tearDown(void)
{
}

uint64_t hal_time_us(void)
{
    return now;
}

BaseType_t xTaskCreatePinnedToCore(TaskFunction_t fn, const char *name, uint32_t stack, void *arg,
                                   UBaseType_t priority, TaskHandle_t *out, BaseType_t core)
{
    TEST_ASSERT_EQUAL_STRING("hal_led", name);
    TEST_ASSERT_EQUAL(3072, stack);
    TEST_ASSERT_NULL(arg);
    TEST_ASSERT_EQUAL(3, priority);
    TEST_ASSERT_EQUAL(0, core);
    ++taskCalls;
    if (taskFail)
    {
        return 0;
    }
    task = fn;
    if (reenter)
    {
        reentrantResult = hal_led_strip_write(colors, (Completion){(HalQueue *)&queueToken, 99});
    }
    if (preempt)
    {
        runDriver(1);
    }
    *out = &taskToken;
    return pdPASS;
}

void xTaskNotifyGive(TaskHandle_t handle)
{
    TEST_ASSERT_EQUAL_PTR(&taskToken, handle);
    ++wakes;
}

uint32_t ulTaskNotifyTake(BaseType_t clear, TickType_t timeout)
{
    TEST_ASSERT_EQUAL(pdTRUE, clear);
    TEST_ASSERT_EQUAL(portMAX_DELAY, timeout);
    if (wakes)
    {
        wakes = 0;
        return 1;
    }
    if (resumeTask)
    {
        resumeTask = 0;
        return 1;
    }
    longjmp(scheduler, 1);
}

void vTaskDelay(TickType_t ticks)
{
    TEST_ASSERT_EQUAL(1, ticks);
    now += 1000;
    if (budget && !--budget)
    {
        resumeTask = 1;
        longjmp(scheduler, 1);
    }
}

static void runDriver(unsigned rounds)
{
#if LED_HAL_LEGACY
    (void)rounds;

    while (inflight)
    {
        --inflight;
        if (callbacks.on_trans_done)
        {
            callbacks.on_trans_done(&channelToken, NULL, NULL);
        }
    }
#else
    TEST_ASSERT_NOT_NULL(task);
    budget = rounds;
    if (!setjmp(scheduler))
    {
        task(NULL);
    }
#endif
}

esp_err_t rmt_new_tx_channel(const rmt_tx_channel_config_t *c, rmt_channel_handle_t *out)
{
    ++channelCalls;
    TEST_ASSERT_EQUAL(48, c->gpio_num);
    TEST_ASSERT_EQUAL(10000000, c->resolution_hz);
    TEST_ASSERT_EQUAL(64, c->mem_block_symbols);
    TEST_ASSERT_EQUAL(4, c->trans_queue_depth);
    if (failSetup == 1)
    {
        return ESP_FAIL;
    }
    *out = &channelToken;
    return ESP_OK;
}

esp_err_t rmt_new_bytes_encoder(const rmt_bytes_encoder_config_t *c, rmt_encoder_handle_t *out)
{
    ++bytesCalls;
    TEST_ASSERT_EQUAL(4, c->bit0.duration0);
    TEST_ASSERT_EQUAL(8, c->bit0.duration1);
    TEST_ASSERT_EQUAL(8, c->bit1.duration0);
    TEST_ASSERT_EQUAL(4, c->bit1.duration1);
    TEST_ASSERT_EQUAL(1, c->flags.msb_first);
    if (failSetup == 2)
    {
        return ESP_FAIL;
    }
    *out = &bytesToken;
    return ESP_OK;
}

esp_err_t rmt_new_copy_encoder(const rmt_copy_encoder_config_t *c, rmt_encoder_handle_t *out)
{
    (void)c;
    ++copyCalls;
    if (failSetup == 3)
    {
        return ESP_FAIL;
    }
    *out = &copyToken;
    return ESP_OK;
}

esp_err_t rmt_enable(rmt_channel_handle_t c)
{
    TEST_ASSERT_EQUAL_PTR(&channelToken, c);
    ++enableCalls;
    if (failSetup == 4)
    {
        return ESP_FAIL;
    }
    else
    {
        return ESP_OK;
    }
}

esp_err_t rmt_disable(rmt_channel_handle_t c)
{
    TEST_ASSERT_EQUAL_PTR(&channelToken, c);
    ++disableCalls;
    if (disableFail)
    {
        return ESP_FAIL;
    }
    inflight = 0;
    return ESP_OK;
}

esp_err_t rmt_del_channel(rmt_channel_handle_t c)
{
    TEST_ASSERT_EQUAL_PTR(&channelToken, c);
    ++deleteCalls;
    if (deleteFail)
    {
        return ESP_FAIL;
    }
    TEST_ASSERT_EQUAL(0, inflight);
    return ESP_OK;
}

esp_err_t rmt_del_encoder(rmt_encoder_handle_t e)
{
    TEST_ASSERT_TRUE(e == &bytesToken || e == &copyToken);
    ++encoderDeletes;
    if (encoderDeleteFail)
    {
        return ESP_FAIL;
    }
    else
    {
        return ESP_OK;
    }
}

esp_err_t rmt_tx_register_event_callbacks(rmt_channel_handle_t c,
                                          const rmt_tx_event_callbacks_t *cb, void *arg)
{
    (void)c;
    (void)arg;
    callbacks = *cb;
    return ESP_OK;
}

esp_err_t rmt_transmit(rmt_channel_handle_t c, rmt_encoder_handle_t encoder, const void *data,
                       size_t size, const rmt_transmit_config_t *config)
{
    TEST_ASSERT_EQUAL_PTR(&channelToken, c);
    TEST_ASSERT_EQUAL(0, config->loop_count);
#if !LED_HAL_LEGACY
    TEST_ASSERT_EQUAL(1, config->flags.queue_nonblocking);
#endif
    ++txCalls;
    if (sdkReenter)
    {
        reentrantResult = hal_led_strip_write(colors, (Completion){(HalQueue *)&queueToken, 98});
    }
    if (encoder == &bytesToken)
    {
        TEST_ASSERT_EQUAL(48, size);
        payload = data;
        memcpy(snapshot, data, 48);
    }
    else
    {
        TEST_ASSERT_EQUAL_PTR(&copyToken, encoder);
        TEST_ASSERT_EQUAL(4, size);
        const rmt_symbol_word_t *r = data;
        TEST_ASSERT_EQUAL(0, r->level0 | r->level1);
        TEST_ASSERT_EQUAL(1500, r->duration0);
        TEST_ASSERT_EQUAL(1500, r->duration1);
    }
    if (failTx == txCalls)
    {
        return ESP_FAIL;
    }
    ++inflight;
    return ESP_OK;
}

esp_err_t rmt_tx_wait_all_done(rmt_channel_handle_t c, int ms)
{
    TEST_ASSERT_EQUAL_PTR(&channelToken, c);
    TEST_ASSERT_EQUAL(10, ms);
    ++waitCalls;
    if (payload)
    {
        TEST_ASSERT_EQUAL_MEMORY(snapshot, payload, 48);
    }
    if (partialWait)
    {
        --partialWait;
        if (inflight)
        {
            --inflight;
        }
        now += 10000;
        return ESP_ERR_TIMEOUT;
    }
    if (waitError == ESP_ERR_TIMEOUT)
    {
        now += 10000;
    }
    if (waitError == ESP_OK)
    {
        inflight = 0;
    }
    return waitError;
}

ErrorCode hal_queue_send(HalQueue *q, const void *item)
{
    TEST_ASSERT_EQUAL_PTR(&queueToken, q);
    ++noticeAttempts;
    if (queue_full)
    {
        return HAL_BUSY;
    }
    observed = *(const HalCompletion *)item;
    ++notices;
    return ERR_OK;
}

static ErrorCode submit(uint16_t id)
{
    return hal_led_strip_write(colors, (Completion){(HalQueue *)&queueToken, id});
}

static void test_full_notice_queue_keeps_snapshot_and_refuses_new_work(void)
{
    queue_full = 1;
    TEST_ASSERT_EQUAL(ERR_OK, submit(41));
    runDriver(8);
    TEST_ASSERT_EQUAL(0, notices);
    TEST_ASSERT_GREATER_THAN(0, noticeAttempts);
    TEST_ASSERT_EQUAL(HAL_BUSY, submit(42));
    TEST_ASSERT_EQUAL(2, txCalls);
    queue_full = 0;
    runDriver(8);
    TEST_ASSERT_EQUAL(1, notices);
    TEST_ASSERT_EQUAL(41, observed.operation_id);
    TEST_ASSERT_EQUAL(ERR_OK, observed.status);
    TEST_ASSERT_EQUAL(0, observed.length);
    runDriver(1);
    TEST_ASSERT_EQUAL(1, notices);
}

static void test_task_failure_retry_preemption_and_reentrant_admission(void)
{
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, hal_led_strip_write(NULL, (Completion){0}));
    taskFail = 1;
    TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY, submit(1));
    TEST_ASSERT_EQUAL(0, channelCalls);
    taskFail = 0;
    preempt = reenter = 1;
    TEST_ASSERT_EQUAL(ERR_OK, submit(2));
    TEST_ASSERT_EQUAL(HAL_BUSY, reentrantResult);
    TEST_ASSERT_EQUAL(0, txCalls);
    runDriver(8);
    TEST_ASSERT_EQUAL(1, notices);
    TEST_ASSERT_EQUAL(2, observed.operation_id);
    TEST_ASSERT_EQUAL(2, taskCalls);
}

static void test_private_grb_snapshot_reuse_and_null_notice(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, submit(3));
    sdkReenter = 1;
    memset(colors, 0, sizeof colors);
    runDriver(8);
    TEST_ASSERT_EQUAL(HAL_BUSY, reentrantResult);

    for (unsigned i = 0; i < 16; ++i)
    {
        TEST_ASSERT_EQUAL(i + 33, snapshot[3 * i]);
        TEST_ASSERT_EQUAL(i + 1, snapshot[3 * i + 1]);
        TEST_ASSERT_EQUAL(i + 65, snapshot[3 * i + 2]);
    }
    TEST_ASSERT_EQUAL(ERR_OK, submit(4));
    runDriver(8);
    TEST_ASSERT_EQUAL(1, channelCalls);
    TEST_ASSERT_EQUAL(1, taskCalls);
    TEST_ASSERT_EQUAL(2, notices);
    TEST_ASSERT_EQUAL(ERR_OK, hal_led_strip_write(colors, (Completion){0}));
    runDriver(8);
    TEST_ASSERT_EQUAL(2, notices);
    TEST_ASSERT_EQUAL(6, txCalls);
}

static void test_each_partial_start_failure_cleans_and_retries(void)
{
    for (unsigned stage = 1; stage <= 4; ++stage)
    {
        failSetup = stage;
        TEST_ASSERT_EQUAL(ERR_OK, submit((uint16_t)(10 + stage)));
        runDriver(12);
        TEST_ASSERT_EQUAL(stage, notices);
        TEST_ASSERT_EQUAL(HAL_IO, observed.status);
        TEST_ASSERT_EQUAL(0, inflight);
        TEST_ASSERT_NULL(led_channel);
        TEST_ASSERT_NULL(bytes_encoder);
        TEST_ASSERT_NULL(copy_encoder);
    }
    failSetup = 0;
    TEST_ASSERT_EQUAL(ERR_OK, submit(19));
    runDriver(8);
    TEST_ASSERT_EQUAL(ERR_OK, observed.status);
    TEST_ASSERT_EQUAL(5, notices);
    TEST_ASSERT_EQUAL(1, taskCalls);
}

static void test_failed_data_or_reset_never_replays_prefix_and_drains_before_notice(void)
{
    failTx = 1;
    TEST_ASSERT_EQUAL(ERR_OK, submit(21));
    runDriver(8);
    TEST_ASSERT_EQUAL(HAL_IO, observed.status);
    TEST_ASSERT_EQUAL(1, txCalls);
    TEST_ASSERT_EQUAL(0, waitCalls);
    failTx = 3;
    TEST_ASSERT_EQUAL(ERR_OK, submit(22));
    runDriver(1);
    TEST_ASSERT_EQUAL(1, inflight);
    TEST_ASSERT_EQUAL(1, notices);
    partialWait = 1;
    runDriver(1);
    TEST_ASSERT_EQUAL(1, notices);
    TEST_ASSERT_EQUAL(HAL_BUSY, submit(23));
    runDriver(8);
    TEST_ASSERT_EQUAL(2, notices);
    TEST_ASSERT_EQUAL(22, observed.operation_id);
    TEST_ASSERT_EQUAL(HAL_IO, observed.status);
    TEST_ASSERT_EQUAL(3, txCalls);
    failTx = 0;
    TEST_ASSERT_EQUAL(ERR_OK, submit(24));
    runDriver(8);
    TEST_ASSERT_EQUAL(ERR_OK, observed.status);
}

static void test_wait_timeout_aborts_only_after_guard_and_retains_failed_cleanup(void)
{
    waitError = ESP_ERR_TIMEOUT;
    disableFail = 1;
    TEST_ASSERT_EQUAL(ERR_OK, submit(31));
    runDriver(5);
    TEST_ASSERT_EQUAL(0, disableCalls);
    TEST_ASSERT_EQUAL(0, notices);
    TEST_ASSERT_EQUAL(HAL_BUSY, submit(32));
    runDriver(5);
    TEST_ASSERT_GREATER_THAN(0, disableCalls);
    TEST_ASSERT_EQUAL(0, notices);
    TEST_ASSERT_EQUAL_MEMORY(snapshot, payload, 48);
    disableFail = 0;
    runDriver(8);
    TEST_ASSERT_EQUAL(1, notices);
    TEST_ASSERT_EQUAL(HAL_TIMEOUT, observed.status);
    TEST_ASSERT_EQUAL(2, txCalls);
    TEST_ASSERT_EQUAL(0, inflight);
    waitError = ESP_OK;
    TEST_ASSERT_EQUAL(ERR_OK, submit(33));
    runDriver(8);
    TEST_ASSERT_EQUAL(ERR_OK, observed.status);
}

static void test_non_timeout_wait_error_and_cleanup_failures_keep_resources(void)
{
    waitError = ESP_FAIL;
    deleteFail = 1;
    TEST_ASSERT_EQUAL(ERR_OK, submit(35));
    runDriver(5);
    TEST_ASSERT_EQUAL(0, notices);
    TEST_ASSERT_NOT_NULL(led_channel);
    TEST_ASSERT_EQUAL(1, disableCalls);
    TEST_ASSERT_EQUAL(HAL_BUSY, submit(36));
    deleteFail = 0;
    encoderDeleteFail = 1;
    runDriver(2);
    TEST_ASSERT_NULL(led_channel);
    TEST_ASSERT_NOT_NULL(bytes_encoder);
    TEST_ASSERT_EQUAL(1, disableCalls);
    TEST_ASSERT_EQUAL(0, notices);
    encoderDeleteFail = 0;
    runDriver(8);
    TEST_ASSERT_EQUAL(1, notices);
    TEST_ASSERT_EQUAL(35, observed.operation_id);
    TEST_ASSERT_EQUAL(HAL_IO, observed.status);
    TEST_ASSERT_EQUAL(0, inflight);
}

int main(int argc, char **argv)
{
    (void)argv;
    UNITY_BEGIN();
    if (argc > 1)
    {
        RUN_TEST(test_full_notice_queue_keeps_snapshot_and_refuses_new_work);
        return UNITY_END();
    }
    RUN_TEST(test_full_notice_queue_keeps_snapshot_and_refuses_new_work);
    RUN_TEST(test_task_failure_retry_preemption_and_reentrant_admission);
    RUN_TEST(test_private_grb_snapshot_reuse_and_null_notice);
    RUN_TEST(test_each_partial_start_failure_cleans_and_retries);
    RUN_TEST(test_failed_data_or_reset_never_replays_prefix_and_drains_before_notice);
    RUN_TEST(test_wait_timeout_aborts_only_after_guard_and_retains_failed_cleanup);
    RUN_TEST(test_non_timeout_wait_error_and_cleanup_failures_keep_resources);
    return UNITY_END();
}
