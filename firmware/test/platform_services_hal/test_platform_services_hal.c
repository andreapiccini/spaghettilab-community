/** Actual target queue/timer code; SDK effects modeled, no RTOS timing proof. */
#include "services_sdk.h"
#include "unity.h"
#include "hal_platform_services.h"
#include "error_codes.h"
static unsigned created;
static unsigned started;
static unsigned deleted;
static unsigned sent;
static int createError;
static int startError;
static TickType_t waited;
static esp_timer_create_args_t args;
static HalCompletion tick;
static uint8_t queued;
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
static TaskHandle_t current_task;
static uint32_t notification;
static uint32_t enterMask;
static uint32_t exitMask;
static unsigned notificationWaits;
static unsigned isrNotifications;
static unsigned inject;
static TickType_t notificationTicks;
static uint8_t deadlinePending;
#endif
void setUp(void)
{
    created = started = deleted = sent = 0;
    createError = startError = ESP_OK;
    waited = 0;
    queued = 0;
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
    current_task = (void *)7;
    notification = enterMask = exitMask = 0;
    notificationWaits = isrNotifications = inject = 0;
    notificationTicks = 0;
    deadlinePending = 0;
#endif
}

void tearDown(void)
{
}

int esp_timer_create(const esp_timer_create_args_t *in, esp_timer_handle_t *out)
{
    ++created;
    if (createError)
    {
        return createError;
    }
    args = *in;
    *out = (void *)5;
    return ESP_OK;
}

int esp_timer_start_periodic(esp_timer_handle_t h, uint64_t period)
{
    TEST_ASSERT_EQUAL_PTR((void *)5, h);
    TEST_ASSERT_EQUAL(1000, period);
    ++started;
    return startError;
}

int esp_timer_delete(esp_timer_handle_t h)
{
    TEST_ASSERT_EQUAL_PTR((void *)5, h);
    ++deleted;
    return ESP_OK;
}

int64_t esp_timer_get_time(void)
{
    return 0;
}

BaseType_t xQueueSend(QueueHandle_t q, const void *p, TickType_t wait)
{
    TEST_ASSERT_EQUAL_PTR((void *)6, q);
    TEST_ASSERT_EQUAL(0, wait);
    tick = *(const HalCompletion *)p;
    ++sent;
    queued = 1;
    return pdTRUE;
}

BaseType_t xQueueReceive(QueueHandle_t q, void *p, TickType_t wait)
{
    (void)q;
    waited = wait;
    if (queued)
    {
        *(HalCompletion *)p = tick;
        queued = 0;
        return pdTRUE;
    }
    return pdFALSE;
}
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
TaskHandle_t xTaskGetCurrentTaskHandle(void)
{
    return current_task;
}

BaseType_t xTaskNotify(TaskHandle_t task, uint32_t bits, eNotifyAction action)
{
    TEST_ASSERT_EQUAL_PTR((void *)7, task);
    TEST_ASSERT_EQUAL(eSetBits, action);
    notification |= bits;
    return pdPASS;
}

BaseType_t xTaskNotifyFromISR(TaskHandle_t task, uint32_t bits, eNotifyAction action,
                              BaseType_t *wake)
{
    ++isrNotifications;
    *wake = pdTRUE;
    return xTaskNotify(task, bits, action);
}

BaseType_t xTaskNotifyWait(uint32_t enter, uint32_t exit, uint32_t *bits, TickType_t ticks)
{
    ++notificationWaits;
    enterMask = enter;
    exitMask = exit;
    notificationTicks = ticks;
    /* Producer in the queue-test/wait gap. Clearing on entry would lose it. */
    if (inject == 1)
    {
        TEST_ASSERT_TRUE(hal_runtime_deadline_signal());
    }
    if (inject == 2)
    {
        const HalCompletion c = {HAL_OPERATION_TIMER, ERR_OK, 17};
        TEST_ASSERT_EQUAL(ERR_OK, hal_queue_send((HalQueue *)6, &c));
    }
    notification &= ~enter;
    *bits = notification;
    if (!notification)
    {
        return pdFALSE;
    }
    notification &= ~exit;
    return pdTRUE;
}

uint8_t hal_deadline_pending(void)
{
    return deadlinePending;
}

/* Deterministic SDK boundary only: these are not MCU memory measurements. */
size_t heap_caps_get_free_size(unsigned caps)
{
    (void)caps;
    return 65536;
}

size_t heap_caps_get_largest_free_block(unsigned caps)
{
    (void)caps;
    return 32768;
}

static void test_runtime_deadline_in_wait_gap_is_not_lost(void)
{
    HalCompletion c;
    TEST_ASSERT_EQUAL(ERR_OK, hal_runtime_bind((HalQueue *)6));
    inject = 1;
    TEST_ASSERT_EQUAL(HAL_EMPTY, hal_runtime_receive((HalQueue *)6, &c, 1000));
    TEST_ASSERT_EQUAL(1, notificationWaits);
    TEST_ASSERT_EQUAL(1, isrNotifications);
    TEST_ASSERT_EQUAL(0, enterMask);
    TEST_ASSERT_EQUAL_UINT32(UINT32_MAX, exitMask);
    TEST_ASSERT_EQUAL(0, notification);
}

static void test_runtime_queue_in_wait_gap_returns_completion(void)
{
    HalCompletion c;
    TEST_ASSERT_EQUAL(ERR_OK, hal_runtime_bind((HalQueue *)6));
    inject = 2;
    TEST_ASSERT_EQUAL(ERR_OK, hal_runtime_receive((HalQueue *)6, &c, 1000));
    TEST_ASSERT_EQUAL(HAL_OPERATION_TIMER, c.operation_id);
    TEST_ASSERT_EQUAL(ERR_OK, c.status);
    TEST_ASSERT_EQUAL(17, c.length);
    TEST_ASSERT_EQUAL(1, notificationWaits);
    TEST_ASSERT_EQUAL(1, sent);
}

static void test_runtime_pending_skips_wait_and_rejects_another_owner(void)
{
    HalCompletion c;
    TEST_ASSERT_EQUAL(ERR_OK, hal_runtime_bind((HalQueue *)6));
    deadlinePending = 1;
    TEST_ASSERT_EQUAL(HAL_EMPTY, hal_runtime_receive((HalQueue *)6, &c, 1000));
    TEST_ASSERT_EQUAL(0, notificationWaits);
    current_task = (void *)8;
    TEST_ASSERT_EQUAL(HAL_BUSY, hal_runtime_receive((HalQueue *)6, &c, 1000));
    TEST_ASSERT_EQUAL(HAL_BUSY, hal_runtime_bind((HalQueue *)9));
}

static void test_runtime_full_timeout_keeps_u32_rounding(void)
{
    HalCompletion c;
    TEST_ASSERT_EQUAL(ERR_OK, hal_runtime_bind((HalQueue *)6));
    TEST_ASSERT_EQUAL(HAL_TIMEOUT, hal_runtime_receive((HalQueue *)6, &c, UINT32_MAX));
    TEST_ASSERT_EQUAL(4294968, notificationTicks);
}
#endif
static void test_create_failure_owns_no_handle(void)
{
    createError = ESP_FAIL;
    TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY, hal_timer_start(1000, (HalQueue *)6));
    TEST_ASSERT_EQUAL(0, started);
    TEST_ASSERT_EQUAL(0, deleted);
}

static void test_failed_start_deletes_only_fresh_handle(void)
{
    startError = ESP_FAIL;
    TEST_ASSERT_EQUAL(HAL_IO, hal_timer_start(1000, (HalQueue *)6));
    TEST_ASSERT_EQUAL(1, created);
    TEST_ASSERT_EQUAL(1, started);
    TEST_ASSERT_EQUAL(1, deleted);
}

static void test_success_keeps_timer_and_publishes_actual_completion(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, hal_timer_start(1000, (HalQueue *)6));
    TEST_ASSERT_EQUAL(0, deleted);
    args.callback(args.arg);
    TEST_ASSERT_EQUAL(1, sent);
    TEST_ASSERT_EQUAL(HAL_OPERATION_TIMER, tick.operation_id);
    TEST_ASSERT_EQUAL(ERR_OK, tick.status);
}

static void test_full_u32_timeout_rounds_up_without_overflow(void)
{
    HalCompletion c;
    TEST_ASSERT_EQUAL(HAL_TIMEOUT, hal_queue_receive((HalQueue *)6, &c, UINT32_MAX));
    TEST_ASSERT_EQUAL(4294968, waited);
    TEST_ASSERT_EQUAL(HAL_TIMEOUT, hal_queue_receive((HalQueue *)6, &c, 1));
    TEST_ASSERT_EQUAL(1, waited);
    TEST_ASSERT_EQUAL(HAL_TIMEOUT, hal_queue_receive((HalQueue *)6, &c, 0));
    TEST_ASSERT_EQUAL(0, waited);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_create_failure_owns_no_handle);
    RUN_TEST(test_failed_start_deletes_only_fresh_handle);
    RUN_TEST(test_success_keeps_timer_and_publishes_actual_completion);
    RUN_TEST(test_full_u32_timeout_rounds_up_without_overflow);
#if defined(SBB_EXPERIMENT_RUNTIME_R2) && SBB_EXPERIMENT_RUNTIME_R2
    RUN_TEST(test_runtime_deadline_in_wait_gap_is_not_lost);
    RUN_TEST(test_runtime_queue_in_wait_gap_returns_completion);
    RUN_TEST(test_runtime_pending_skips_wait_and_rejects_another_owner);
    RUN_TEST(test_runtime_full_timeout_keeps_u32_rounding);
#endif
    return UNITY_END();
}

#if defined(SBB_DIAG_R2_CAUSAL_TIMING) && SBB_DIAG_R2_CAUSAL_TIMING
void hal_causal_receive(uint32_t before, uint32_t after)
{
    (void)before;
    (void)after;
}
#endif
