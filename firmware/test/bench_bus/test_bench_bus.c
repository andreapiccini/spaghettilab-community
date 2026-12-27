/** Actual bench commands, including late writes into borrowed static buffers. */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include "unity.h"
#include "bench.h"
#include "hal_bus.h"
#include "hal_platform_services.h"
#include "error_codes.h"

static struct
{
    const uint8_t *tx;
    uint8_t *rx;
    uint16_t count;
    uint16_t id;
    uint8_t live;
} ops[2];

static unsigned created;
static unsigned admitted;
static unsigned receives;
static uint64_t now;
static ErrorCode queueError;
static ErrorCode admission;
static ErrorCode terminal;
static uint8_t createFail;
static uint8_t delayed;
static uint8_t unrelated;
static uint8_t reverse;
static uint8_t failSecond;
static uint8_t holdSecond;
static uint8_t requireTwo;
static int badLength;
static uint8_t *heldRx;
static const uint8_t *heldTx;
static int token;

void setUp(void)
{
    admitted = receives = 0;
    now = 0;
    queueError = admission = terminal = ERR_OK;
    createFail = delayed = unrelated = reverse = failSecond = holdSecond = requireTwo = 0;
    badLength = 0;
}

void tearDown(void)
{
}

ErrorCode hal_queue_create(uint16_t n, uint16_t size, HalQueue **q)
{
    TEST_ASSERT_EQUAL(4, n);
    TEST_ASSERT_EQUAL(sizeof(HalCompletion), size);
    if (createFail)
    {
        return SYS_OUT_OF_MEMORY;
    }
    ++created;
    *q = (HalQueue *)&token;
    return ERR_OK;
}

uint64_t hal_time_us(void)
{
    return now;
}

ErrorCode hal_bus_transfer(BusId bus, uint16_t address, const uint8_t *tx, uint16_t tx_len,
                           uint8_t *rx, uint16_t rx_len, Completion done)
{
    TEST_ASSERT_TRUE(bus == BUS_I2C_INTERNAL || bus == BUS_I2C_USER);
    TEST_ASSERT_LESS_OR_EQUAL(0x7f, address);
    TEST_ASSERT_EQUAL(1, tx_len);
    TEST_ASSERT_NOT_NULL(tx);
    TEST_ASSERT_NOT_NULL(rx);
    TEST_ASSERT_EQUAL_PTR(&token, done.queue);
    if (admission)
    {
        return admission;
    }
    if (failSecond && admitted == 1)
    {
        return HAL_BUSY;
    }
    unsigned slot = 0;

    while (slot < 2 && ops[slot].live)
    {
        ++slot;
    }
    TEST_ASSERT_LESS_THAN(2, slot);
    ops[slot].tx = tx;
    ops[slot].rx = rx;
    ops[slot].count = rx_len;
    ops[slot].id = done.operation_id;
    ops[slot].live = 1;
    ++admitted;
    now += 7;
    return ERR_OK;
}

ErrorCode hal_queue_receive(HalQueue *q, void *out, uint32_t wait)
{
    TEST_ASSERT_EQUAL_PTR(&token, q);
    ++receives;
    if (queueError && (ops[0].live || ops[1].live))
    {
        return queueError;
    }
    if (unrelated)
    {
        unrelated = 0;
        *(HalCompletion *)out = (HalCompletion){60000, ERR_OK, 0};
        return ERR_OK;
    }
    int slot = -1;

    for (int n = 0; n < 2; ++n)
    {
        if (ops[n].live)
        {
            slot = n;
            if (!reverse)
            {
                break;
            }
        }
    }
    if (slot < 0 || delayed || (holdSecond && slot == 1))
    {
        now += wait;
        return HAL_TIMEOUT;
    }
    if (requireTwo)
    {
        TEST_ASSERT_EQUAL(2, admitted);
        TEST_ASSERT_TRUE(ops[0].live && ops[1].live);
        requireTwo = 0;
    }
    /* TX is borrowed too: consume only now, never at admission. */
    uint8_t reg = *ops[slot].tx;
    if (terminal == ERR_OK)
    {
        for (unsigned n = 0; n < ops[slot].count; ++n)
        {
            ops[slot].rx[n] = (uint8_t)(reg + n);
        }
    }
    *(HalCompletion *)out =
        (HalCompletion){ops[slot].id, terminal, (uint16_t)(ops[slot].count + badLength)};
    ops[slot].live = 0;
    if (wait)
    {
        now += 100;
    }
    else
    {
        now += 0;
    }
    return ERR_OK;
}

static ErrorCode i2c(char *b, char *a, char *reg, char *n)
{
    char *args[] = {
        "i2c",
        b,
        a,
        reg,
        n,
    };
    return bench_i2c(5, args);
}

static ErrorCode timing(void)
{
    char *args[] = {"bus_return_time"};
    return benchBusReturnTime(1, args);
}

static void test_invalid_arguments_and_queue_failure_are_reported(void)
{
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, i2c("2", "0x40", "0", "1"));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, i2c("0", "0x80", "0", "1"));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, i2c("0", "0x40", "256", "1"));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, i2c("0", "0x40", "0", "65537"));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, i2c("0", "0x40", "0", "0"));
    TEST_ASSERT_EQUAL(0, created);
    createFail = 1;
    TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY, timing());
}

static void test_i2c_prints_only_exact_completed_bytes(void)
{
    FILE *capture = tmpfile();
    TEST_ASSERT_NOT_NULL(capture);
    int saved = dup(STDOUT_FILENO);
    TEST_ASSERT_GREATER_OR_EQUAL(0, saved);
    fflush(stdout);
    dup2(fileno(capture), STDOUT_FILENO);
    ErrorCode err = i2c("1", "0x48", "0x12", "2");
    fflush(stdout);
    dup2(saved, STDOUT_FILENO);
    close(saved);
    rewind(capture);
    char text[64] = {0};
    fread(text, 1, sizeof text - 1, capture);
    fclose(capture);
    TEST_ASSERT_EQUAL(ERR_OK, err);
    TEST_ASSERT_EQUAL_STRING("0x12 0x13 \n", text);
    TEST_ASSERT_EQUAL(1, created);
}

static void test_admission_nack_and_short_completion_are_not_success(void)
{
    admission = HAL_BUSY;
    TEST_ASSERT_EQUAL(HAL_BUSY, timing());
    TEST_ASSERT_EQUAL(0, admitted);
    admission = ERR_OK;
    terminal = HAL_NO_ACK;
    TEST_ASSERT_EQUAL(HAL_NO_ACK, timing());
    terminal = ERR_OK;
    badLength = 1;
    TEST_ASSERT_EQUAL(HAL_IO, i2c("0", "0x40", "0", "2"));
    badLength = -1;
    TEST_ASSERT_EQUAL(HAL_IO, i2c("0", "0x40", "0", "2"));
}

static void test_two_timing_requests_exist_before_completion_and_reverse_retirement(void)
{
    reverse = requireTwo = 1;
    TEST_ASSERT_EQUAL(ERR_OK, timing());
    TEST_ASSERT_EQUAL(2, admitted);
    TEST_ASSERT_FALSE(ops[0].live);
    TEST_ASSERT_FALSE(ops[1].live);
    TEST_ASSERT_NOT_EQUAL(ops[0].id, ops[1].id);
    TEST_ASSERT_NOT_EQUAL(ops[0].rx, ops[1].rx);
}

static void test_late_completion_keeps_tx_rx_alive_and_blocks_reuse(void)
{
    delayed = 1;
    TEST_ASSERT_EQUAL(IO_TIMEOUT, i2c("0", "0x40", "17", "2"));
    heldTx = ops[0].tx;
    heldRx = ops[0].rx;
    TEST_ASSERT_EQUAL(17, *heldTx);
    TEST_ASSERT_EQUAL(HAL_BUSY, i2c("1", "0x48", "34", "2"));
    TEST_ASSERT_EQUAL_PTR(heldTx, ops[0].tx);
    TEST_ASSERT_EQUAL_PTR(heldRx, ops[0].rx);
    TEST_ASSERT_EQUAL(17, *heldTx);
    delayed = 0;
    TEST_ASSERT_EQUAL(ERR_OK, i2c("1", "0x48", "34", "2"));
    TEST_ASSERT_EQUAL(2, admitted);
    TEST_ASSERT_EQUAL(34, *ops[0].tx);
}

static void test_second_refusal_still_retires_first_and_queue_error_keeps_ownership(void)
{
    failSecond = 1;
    TEST_ASSERT_EQUAL(HAL_BUSY, timing());
    TEST_ASSERT_FALSE(ops[0].live);
    failSecond = 0;
    queueError = HAL_IO;
    TEST_ASSERT_EQUAL(HAL_IO, i2c("0", "0x40", "0", "2"));
    TEST_ASSERT_EQUAL(2, admitted);
    queueError = ERR_OK;
    delayed = 1;
    TEST_ASSERT_EQUAL(HAL_BUSY, timing());
    TEST_ASSERT_TRUE(ops[0].live);
    delayed = 0;
    TEST_ASSERT_EQUAL(ERR_OK, timing());
}

static void test_unrelated_notice_never_releases_pending_buffer(void)
{
    delayed = 1;
    TEST_ASSERT_EQUAL(IO_TIMEOUT, i2c("0", "0x40", "1", "1"));
    unrelated = 1;
    TEST_ASSERT_EQUAL(HAL_IO, timing());
    TEST_ASSERT_TRUE(ops[0].live);
    TEST_ASSERT_EQUAL(1, admitted);
    delayed = 0;
    TEST_ASSERT_EQUAL(ERR_OK, timing());
}

static void test_two_timed_out_buffers_wait_for_both_terminal_notices(void)
{
    delayed = 1;
    TEST_ASSERT_EQUAL(IO_TIMEOUT, timing());
    TEST_ASSERT_EQUAL(2, admitted);
    const uint8_t *first = ops[0].tx;
    const uint8_t *second = ops[1].tx;
    uint8_t *rx = ops[0].rx;
    delayed = 0;
    holdSecond = 1;
    TEST_ASSERT_EQUAL(HAL_BUSY, timing());
    TEST_ASSERT_EQUAL(2, admitted);
    TEST_ASSERT_FALSE(ops[0].live);
    TEST_ASSERT_TRUE(ops[1].live);
    TEST_ASSERT_EQUAL_PTR(first, ops[0].tx);
    TEST_ASSERT_EQUAL_PTR(second, ops[1].tx);
    TEST_ASSERT_EQUAL(0, *first);
    TEST_ASSERT_EQUAL(0, *second);
    TEST_ASSERT_EQUAL(31, rx[31]);
    holdSecond = 0;
    TEST_ASSERT_EQUAL(ERR_OK, timing());
    TEST_ASSERT_EQUAL(4, admitted);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_invalid_arguments_and_queue_failure_are_reported);
    RUN_TEST(test_i2c_prints_only_exact_completed_bytes);
    RUN_TEST(test_admission_nack_and_short_completion_are_not_success);
    RUN_TEST(test_two_timing_requests_exist_before_completion_and_reverse_retirement);
    RUN_TEST(test_late_completion_keeps_tx_rx_alive_and_blocks_reuse);
    RUN_TEST(test_second_refusal_still_retires_first_and_queue_error_keeps_ownership);
    RUN_TEST(test_unrelated_notice_never_releases_pending_buffer);
    RUN_TEST(test_two_timed_out_buffers_wait_for_both_terminal_notices);
    return UNITY_END();
}
