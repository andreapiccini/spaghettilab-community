/** Actual bench timer with deterministic queue/time boundary; no physical timing claim. */
#include "unity.h"
#include "bench.h"
#include "hal_platform_services.h"
#include "hal_system.h"
#include "error_codes.h"
static unsigned created;
static unsigned starts;
static unsigned stale;
static unsigned fresh;
static uint64_t now;
static ErrorCode createError;
static ErrorCode startError;
static ErrorCode receiveError;
static int token;

void setUp(void)
{
    createError = startError = receiveError = ERR_OK;
    now = 0;
    stale = fresh = 0;
}

void tearDown(void)
{
}

ErrorCode hal_queue_create(uint16_t count, uint16_t size, HalQueue **q)
{
    TEST_ASSERT_EQUAL(64, count);
    TEST_ASSERT_EQUAL(sizeof(HalCompletion), size);
    if (createError)
    {
        return createError;
    }
    ++created;
    *q = (HalQueue *)&token;
    return ERR_OK;
}

ErrorCode hal_timer_start(uint32_t period, HalQueue *q)
{
    TEST_ASSERT_EQUAL(1000, period);
    TEST_ASSERT_EQUAL_PTR(&token, q);
    ++starts;
    return startError;
}

ErrorCode hal_queue_receive(HalQueue *q, void *out, uint32_t wait)
{
    TEST_ASSERT_EQUAL_PTR(&token, q);
    if (receiveError)
    {
        return receiveError;
    }
    if (!wait && !stale)
    {
        return HAL_TIMEOUT;
    }
    if (stale)
    {
        --stale;
    }
    else
    {
        now += 1000;
        ++fresh;
    }
    *(HalCompletion *)out = (HalCompletion){HAL_OPERATION_TIMER, ERR_OK, 0};
    return ERR_OK;
}

uint64_t hal_time_us(void)
{
    return now;
}

void vTaskDelay(uint32_t ticks)
{
    now += (uint64_t)ticks * 1000;
}

ErrorCode hal_watchdog_start(uint32_t ms)
{
    (void)ms;
    return ERR_OK;
}

ErrorCode hal_restart(void)
{
    return ERR_OK;
}

ErrorCode hal_reset_reason(ResetReason *reason)
{
    *reason = RESET_POWER_ON;
    return ERR_OK;
}

static ErrorCode run(char *value)
{
    char *args[] = {
        "timer",
        value,
    };
    return benchTimer(2, args);
}

static void test_invalid_durations_do_not_allocate(void)
{
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, run("0"));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, run("-1"));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, run("1bad"));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, run("4294968"));
    TEST_ASSERT_EQUAL(0, created);
}

static void test_setup_errors_can_be_retried_without_another_queue(void)
{
    createError = SYS_OUT_OF_MEMORY;
    TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY, run("1"));
    createError = ERR_OK;
    startError = HAL_IO;
    TEST_ASSERT_EQUAL(HAL_IO, run("1"));
    TEST_ASSERT_EQUAL(1, created);
    TEST_ASSERT_EQUAL(1, starts);
}

static void test_repeated_measurement_reuses_timer_and_drains_old_ticks(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, run("1"));
    TEST_ASSERT_EQUAL(1000, fresh);
    stale = 64;
    fresh = 0;
    TEST_ASSERT_EQUAL(ERR_OK, run("1"));
    TEST_ASSERT_EQUAL(1000, fresh);
    TEST_ASSERT_EQUAL(0, stale);
    TEST_ASSERT_EQUAL(1, created);
    TEST_ASSERT_EQUAL(2, starts);
}

static void test_queue_error_is_reported_without_spinning(void)
{
    receiveError = HAL_IO;
    TEST_ASSERT_EQUAL(HAL_IO, run("1"));
    TEST_ASSERT_EQUAL(0, fresh);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_invalid_durations_do_not_allocate);
    RUN_TEST(test_setup_errors_can_be_retried_without_another_queue);
    RUN_TEST(test_repeated_measurement_reuses_timer_and_drains_old_ticks);
    RUN_TEST(test_queue_error_is_reported_without_spinning);
    return UNITY_END();
}
