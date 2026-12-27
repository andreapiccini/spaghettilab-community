/** Actual LED diagnostics with an admission-copying HAL and delayed notices. */
#include <string.h>
#include "unity.h"
#include "bench.h"
#include "hal_led_strip.h"
#include "hal_system.h"
#include "hal_platform_services.h"
#include "error_codes.h"
static int token;
static uint64_t now;
static unsigned created;
static unsigned writes;
static unsigned loads;
static uint8_t owned;
static uint8_t deliver;
static uint8_t wrong;
static uint8_t oversized;
static uint8_t holdAfterOne;
static ErrorCode createError;
static ErrorCode admission;
static ErrorCode terminal;
static ErrorCode receiveError;
static ErrorCode loadError;
static Completion completion;
static uint8_t copied[16][3];

void setUp(void)
{
    TEST_ASSERT_FALSE(owned);
    now = 0;
    writes = loads = 0;
    deliver = 1;
    wrong = oversized = holdAfterOne = 0;
    createError = admission = terminal = receiveError = loadError = ERR_OK;
}

void tearDown(void)
{
    TEST_ASSERT_FALSE(owned);
}

uint64_t hal_time_us(void)
{
    return now;
}

ErrorCode hal_queue_create(uint16_t count, uint16_t size, HalQueue **q)
{
    TEST_ASSERT_EQUAL(2, count);
    TEST_ASSERT_EQUAL(sizeof(HalCompletion), size);
    if (createError)
    {
        return createError;
    }
    ++created;
    *q = (HalQueue *)&token;
    return ERR_OK;
}

ErrorCode hal_queue_receive(HalQueue *q, void *out, uint32_t wait)
{
    TEST_ASSERT_EQUAL_PTR(&token, q);
    if (receiveError)
    {
        return receiveError;
    }
    if (owned && deliver)
    {
        *(HalCompletion *)out = (HalCompletion){
            (uint16_t)(completion.operation_id + ((wrong != 0))), terminal, (oversized != 0)};
        if (!wrong)
        {
            owned = 0;
        }
        if (wait)
        {
            now += 100;
        }
        return ERR_OK;
    }
    now += wait;
    return HAL_TIMEOUT;
}

ErrorCode hal_led_strip_write(const uint8_t colors[16][3], Completion done)
{
    TEST_ASSERT_FALSE(owned);
    ++writes;
    if (admission)
    {
        return admission;
    }
    owned = 1;
    completion = done;
    memcpy(copied, colors, sizeof copied);
    if (holdAfterOne)
    {
        deliver = 0;
    }
    return ERR_OK;
}

ErrorCode hal_cpu_load(uint8_t *load)
{
    ++loads;
    if (loadError)
    {
        return loadError;
    }
    *load = 3;
    return ERR_OK;
}

ErrorCode hal_irq_set_notify(HalQueue *q)
{
    (void)q;
    return HAL_IO;
}

ErrorCode hal_interrupt_register(PinRef p, EdgeKind e, uint16_t n)
{
    (void)p;
    (void)e;
    (void)n;
    return HAL_IO;
}

ErrorCode hal_irq_take(IrqEvent *e)
{
    (void)e;
    return HAL_IO;
}

ErrorCode hal_irq_lost(uint32_t *n)
{
    (void)n;
    return HAL_IO;
}

void esp32s3IrqStats(uint32_t *n, uint32_t *m)
{
    (void)n;
    (void)m;
}

static ErrorCode rgb(char *r, char *g, char *b)
{
    char *a[] = {
        "leds",
        r,
        g,
        b,
    };
    return benchLeds(4, a);
}

static ErrorCode rainbow(char *s)
{
    char *a[] = {
        "leds_rainbow",
        s,
    };
    return benchLedsRainbow(2, a);
}

static void test_invalid_colors_and_duration_never_allocate_or_write(void)
{
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, rgb("256", "0", "0"));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, rgb("65536", "0", "0"));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, rgb("-1", "0", "0"));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, rgb("0", "1x", "0"));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, rainbow("0"));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, rainbow("85899346"));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, rainbow("-1"));
    TEST_ASSERT_EQUAL(0, created);
    TEST_ASSERT_EQUAL(0, writes);
}

static void test_creation_admission_and_exact_all16_rgb(void)
{
    createError = HAL_IO;
    TEST_ASSERT_EQUAL(HAL_IO, rgb("255", "0", "17"));
    createError = ERR_OK;
    admission = HAL_BUSY;
    TEST_ASSERT_EQUAL(HAL_BUSY, rgb("255", "0", "17"));
    admission = ERR_OK;
    TEST_ASSERT_EQUAL(ERR_OK, rgb("255", "0", "17"));

    for (unsigned i = 0; i < 16; ++i)
    {
        TEST_ASSERT_EQUAL(255, copied[i][0]);
        TEST_ASSERT_EQUAL(0, copied[i][1]);
        TEST_ASSERT_EQUAL(17, copied[i][2]);
    }
    TEST_ASSERT_EQUAL(1, created);
}

static void test_terminal_error_and_invalid_notice_length(void)
{
    terminal = HAL_IO;
    TEST_ASSERT_EQUAL(HAL_IO, rgb("1", "2", "3"));
    terminal = ERR_OK;
    oversized = 1;
    TEST_ASSERT_EQUAL(HAL_IO, rgb("1", "2", "3"));
    oversized = 0;
    TEST_ASSERT_EQUAL(ERR_OK, rgb("1", "2", "3"));
}

static void test_timeout_keeps_operation_until_late_notice(void)
{
    deliver = 0;
    TEST_ASSERT_EQUAL(IO_TIMEOUT, rgb("1", "2", "3"));
    TEST_ASSERT_EQUAL(1000000, now);
    uint16_t previous = completion.operation_id;
    TEST_ASSERT_EQUAL(HAL_BUSY, rgb("4", "5", "6"));
    TEST_ASSERT_EQUAL(1, writes);
    TEST_ASSERT_EQUAL(1, copied[0][0]);
    deliver = 1;
    TEST_ASSERT_EQUAL(ERR_OK, rgb("4", "5", "6"));
    TEST_ASSERT_NOT_EQUAL(previous, completion.operation_id);
    TEST_ASSERT_EQUAL(2, writes);
    TEST_ASSERT_EQUAL(4, copied[0][0]);
}

static void test_queue_error_and_wrong_id_never_release_current_operation(void)
{
    receiveError = HAL_IO;
    TEST_ASSERT_EQUAL(HAL_IO, rgb("1", "2", "3"));
    TEST_ASSERT_TRUE(owned);
    receiveError = ERR_OK;
    wrong = 1;
    TEST_ASSERT_EQUAL(HAL_IO, rgb("4", "5", "6"));
    TEST_ASSERT_EQUAL(1, writes);
    wrong = 0;
    TEST_ASSERT_EQUAL(ERR_OK, rgb("4", "5", "6"));
    TEST_ASSERT_EQUAL(2, writes);
}

static void test_rainbow_exact_fifty_frames_and_one_second(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, rainbow("1"));
    TEST_ASSERT_EQUAL(50, writes);
    TEST_ASSERT_EQUAL(1000000, now);
    TEST_ASSERT_EQUAL(2, loads);
    TEST_ASSERT_EQUAL(1, created);
    writes = loads = 0;
    now = 0;
    TEST_ASSERT_EQUAL(ERR_OK, rainbow("10"));
    TEST_ASSERT_EQUAL(500, writes);
    TEST_ASSERT_EQUAL(10000000, now);
    TEST_ASSERT_EQUAL(2, loads);
}

static void test_rainbow_errors_and_absolute_duration_bound(void)
{
    loadError = HAL_IO;
    TEST_ASSERT_EQUAL(HAL_IO, rainbow("1"));
    TEST_ASSERT_EQUAL(0, writes);
    loadError = ERR_OK;
    admission = HAL_IO;
    TEST_ASSERT_EQUAL(HAL_IO, rainbow("1"));
    admission = ERR_OK;
    writes = 0;
    now = 0;
    holdAfterOne = 1;
    TEST_ASSERT_EQUAL(IO_TIMEOUT, rainbow("1"));
    TEST_ASSERT_EQUAL(1000000, now);
    TEST_ASSERT_EQUAL(1, writes);
    TEST_ASSERT_EQUAL(HAL_BUSY, rainbow("1"));
    holdAfterOne = 0;
    deliver = 1;
    TEST_ASSERT_EQUAL(ERR_OK, rgb("0", "0", "0"));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_invalid_colors_and_duration_never_allocate_or_write);
    RUN_TEST(test_creation_admission_and_exact_all16_rgb);
    RUN_TEST(test_terminal_error_and_invalid_notice_length);
    RUN_TEST(test_timeout_keeps_operation_until_late_notice);
    RUN_TEST(test_queue_error_and_wrong_id_never_release_current_operation);
    RUN_TEST(test_rainbow_exact_fifty_frames_and_one_second);
    RUN_TEST(test_rainbow_errors_and_absolute_duration_bound);
    return UNITY_END();
}
