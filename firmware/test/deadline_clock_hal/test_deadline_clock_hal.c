/** Actual deadline backend, deliberately skewed capture/read/program times.
 * Functional regression only: physical jitter is measured on the board. */
#include "unity.h"
#undef SBB_DIAG_DEADLINE_TRACE
#undef SBB_DIAG_R2_SYSCALL_CONTEXT_TRACE
#undef SBB_DIAG_R2_CRITICAL_WINDOW_TRACE
#undef SBB_DIAG_R2_PUBLISH_COST_TRACE
#undef SBB_DIAG_R2_ROW_LOCK_TRACE
#undef SBB_EXPERIMENT_DEADLINE_TIMER
#define SBB_EXPERIMENT_DEADLINE_TIMER 1
#undef SBB_EXPERIMENT_RUNTIME_R2
#define SBB_EXPERIMENT_RUNTIME_R2 1
#undef SBB_EXPERIMENT_DEADLINE_CLOCK_BRACKET
#ifndef SBB_TEST_LEGACY_CLOCK
#define SBB_EXPERIMENT_DEADLINE_CLOCK_BRACKET 1
#endif
#include "../../platform/esp32s3/hal_deadline_esp32s3.c"
static uint64_t fakeUs;
static uint64_t rawOffset;
static uint64_t physicalAlarm;
static unsigned beforeCapture;
static unsigned afterCapture;
static unsigned programCost;
static unsigned reads;
static unsigned programs;
static int rawError;
static int programError;
static int alarmEnabled;

uint64_t hal_time_us(void)
{
    return fakeUs;
}

int64_t esp_timer_get_time(void)
{
    return (int64_t)fakeUs;
}

uint8_t hal_runtime_deadline_signal(void)
{
    return 1;
}

int esp_cpu_get_core_id(void)
{
    return 1;
}

size_t heap_caps_get_free_size(unsigned caps)
{
    (void)caps;
    return 100000;
}

esp_err_t esp_ipc_call_blocking(unsigned core, void (*call)(void *), void *arg)
{
    TEST_ASSERT_EQUAL(1, core);
    call(arg);
    return ESP_OK;
}

esp_err_t gptimer_new_timer(const gptimer_config_t *c, gptimer_handle_t *out)
{
    TEST_ASSERT_EQUAL(1000000, c->resolution_hz);
    TEST_ASSERT_EQUAL(1, c->intr_priority);
    *out = (void *)5;
    return ESP_OK;
}

esp_err_t gptimer_register_event_callbacks(gptimer_handle_t h, const gptimer_event_callbacks_t *c,
                                           void *arg)
{
    (void)arg;
    TEST_ASSERT_EQUAL_PTR((void *)5, h);
    TEST_ASSERT_NOT_NULL(c->on_alarm);
    return ESP_OK;
}

esp_err_t gptimer_enable(gptimer_handle_t h)
{
    (void)h;
    return ESP_OK;
}

esp_err_t gptimer_start(gptimer_handle_t h)
{
    (void)h;
    return ESP_OK;
}

esp_err_t gptimer_get_raw_count(gptimer_handle_t h, uint64_t *value)
{
    (void)h;
    ++reads;
    fakeUs += beforeCapture;
    *value = rawOffset + fakeUs;
    fakeUs += afterCapture;
    return rawError;
}

esp_err_t gptimer_set_alarm_action(gptimer_handle_t h, const gptimer_alarm_config_t *c)
{
    (void)h;
    if (!c)
    {
        alarmEnabled = 0;
        return ESP_OK;
    }
    ++programs;
    physicalAlarm = c->alarm_count - rawOffset;
    fakeUs += programCost;
    alarmEnabled = programError == ESP_OK;
    return programError;
}

void setUp(void)
{
    deadline_timer = NULL;
    deadline_queue = NULL;
    target = 0;
    initialized = ESP_OK;
    atomic_store(&pending, 0);
    atomic_store(&active, 0);
    fakeUs = 1000;
    rawOffset = 500000;
    physicalAlarm = 0;
    beforeCapture = 3;
    afterCapture = 5;
    programCost = 2;
    reads = programs = 0;
    rawError = programError = ESP_OK;
    alarmEnabled = 0;
    TEST_ASSERT_EQUAL(ERR_OK, hal_deadline_init((HalQueue *)6));
}

void tearDown(void)
{
}

static void test_counter_translation_never_schedules_before_absolute_deadline(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, hal_deadline_arm(2000));
    TEST_ASSERT_TRUE(alarmEnabled);
    TEST_ASSERT_GREATER_OR_EQUAL_UINT64(2000, physicalAlarm);
    TEST_ASSERT_LESS_OR_EQUAL_UINT64(2010, physicalAlarm);
    TEST_ASSERT_FALSE(hal_deadline_pending());
}

static void test_due_wait_needs_no_counter_read_or_spurious_driver_failure(void)
{
    rawError = ESP_FAIL;
    TEST_ASSERT_EQUAL(ERR_OK, hal_deadline_arm(1000));
    TEST_ASSERT_TRUE(hal_deadline_pending());
    TEST_ASSERT_EQUAL(0, reads);
    TEST_ASSERT_EQUAL(0, programs);
}

static void test_deadline_crossed_while_sampling_is_pending_without_programming(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, hal_deadline_arm(1006));
    TEST_ASSERT_TRUE(hal_deadline_pending());
    TEST_ASSERT_EQUAL(0, programs);
}

static void test_deadline_crossed_while_programming_cannot_lose_wakeup(void)
{
    programCost = 10;
    TEST_ASSERT_EQUAL(ERR_OK, hal_deadline_arm(1012));
    TEST_ASSERT_TRUE(hal_deadline_pending());
    TEST_ASSERT_EQUAL(1, programs);
}

static void test_cancel_and_idempotent_arm_retain_existing_contract(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, hal_deadline_arm(2000));
    unsigned n = programs;
    TEST_ASSERT_EQUAL(ERR_OK, hal_deadline_arm(2000));
    TEST_ASSERT_EQUAL(n, programs);
    hal_deadline_cancel();
    TEST_ASSERT_FALSE(hal_deadline_active());
    TEST_ASSERT_FALSE(hal_deadline_pending());
    TEST_ASSERT_FALSE(alarmEnabled);
    TEST_ASSERT_EQUAL(ERR_OK, hal_deadline_arm(2000));
    TEST_ASSERT_EQUAL(n + 1, programs);
}

static void test_real_sdk_errors_remain_failures_and_cancel_failed_programming(void)
{
    rawError = ESP_FAIL;
    TEST_ASSERT_EQUAL(HAL_IO, hal_deadline_arm(2000));
    rawError = ESP_OK;
    programError = ESP_FAIL;
    TEST_ASSERT_EQUAL(HAL_IO, hal_deadline_arm(2000));
    TEST_ASSERT_FALSE(hal_deadline_active());
    TEST_ASSERT_FALSE(hal_deadline_pending());
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_counter_translation_never_schedules_before_absolute_deadline);
    RUN_TEST(test_due_wait_needs_no_counter_read_or_spurious_driver_failure);
    RUN_TEST(test_deadline_crossed_while_sampling_is_pending_without_programming);
    RUN_TEST(test_deadline_crossed_while_programming_cannot_lose_wakeup);
    RUN_TEST(test_cancel_and_idempotent_arm_retain_existing_contract);
    RUN_TEST(test_real_sdk_errors_remain_failures_and_cancel_failed_programming);
    return UNITY_END();
}
