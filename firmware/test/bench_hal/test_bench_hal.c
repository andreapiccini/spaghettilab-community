/** Exercise actual bench allocation/completion ownership before physical tests. */
#include <stdlib.h>
#include "unity.h"
#include "bench.h"
#include "hal_analog.h"
#include "hal_pin.h"
#include "hal_pulse.h"
#include "hal_platform_services.h"
#include "error_codes.h"
static unsigned allocations;
static unsigned frees;
static unsigned live;
static unsigned queueCreates;
static unsigned receives;
static unsigned rxCalls;
static ErrorCode admission;
static ErrorCode terminal;
static ErrorCode rxAdmission;
static ErrorCode rxTerminal;
static uint8_t allocationFail;
static uint8_t queueFail;
static uint8_t receiving;
static uint16_t *stream_buffer;
static uint32_t streamCount;
static uint32_t reported;
static uint8_t pending;
static uint8_t oversized;
static uint16_t pulseLength;
static int queueToken;

void setUp(void)
{
    allocations = frees = live = receives = rxCalls = 0;
    admission = terminal = rxAdmission = rxTerminal = ERR_OK;
    allocationFail = queueFail = receiving = 0;
    stream_buffer = NULL;
    pending = oversized = 0;
    reported = 0;
    pulseLength = 1;
}

void tearDown(void)
{
    TEST_ASSERT_EQUAL(0, live);
}

ErrorCode hal_big_alloc(uint32_t size, void **out)
{
    if (allocationFail)
    {
        return SYS_OUT_OF_MEMORY;
    }
    *out = calloc(1, size);
    if (!*out)
    {
        return SYS_OUT_OF_MEMORY;
    }
    ++allocations;
    ++live;
    return ERR_OK;
}

ErrorCode hal_big_free(void *p)
{
    TEST_ASSERT_NOT_NULL(p);
    TEST_ASSERT_FALSE(pending);
    free(p);
    ++frees;
    --live;
    return ERR_OK;
}

ErrorCode hal_queue_create(uint16_t n, uint16_t size, HalQueue **q)
{
    (void)n;
    TEST_ASSERT_EQUAL(sizeof(HalCompletion), size);
    ++queueCreates;
    if (queueFail)
    {
        return SYS_OUT_OF_MEMORY;
    }
    *q = (HalQueue *)&queueToken;
    return ERR_OK;
}

ErrorCode hal_queue_receive(HalQueue *q, void *out, uint32_t wait)
{
    TEST_ASSERT_EQUAL_PTR(&queueToken, q);
    (void)wait;
    ++receives;
    TEST_ASSERT_TRUE(pending);
    pending = 0;
    if (stream_buffer)
    {
        if (terminal == ERR_OK)
        {
            for (uint32_t i = 0; i < streamCount; ++i)
            {
                stream_buffer[i] = 1650;
            }
        }
        uint16_t selectedLength;
        if (oversized)
        {
            selectedLength = streamCount + 1;
        }
        else
        {
            selectedLength = streamCount;
        }
        *(HalCompletion *)out = (HalCompletion){1, terminal, selectedLength};
    }
    else
    {
        uint16_t selectedOperationId;
        if (receiving)
        {
            selectedOperationId = 2;
        }
        else
        {
            selectedOperationId = 1;
        }
        ErrorCode selectedStatus;
        if (receiving)
        {
            selectedStatus = rxTerminal;
        }
        else
        {
            selectedStatus = terminal;
        }
        *(HalCompletion *)out = (HalCompletion){selectedOperationId, selectedStatus, pulseLength};
    }
    return ERR_OK;
}

ErrorCode hal_analog_stream(RowId row, uint32_t hz, uint16_t *buffer, uint32_t n, Completion done)
{
    TEST_ASSERT_EQUAL(1, row);
    TEST_ASSERT_EQUAL(10000, hz);
    TEST_ASSERT_NOT_NULL(done.queue);
    stream_buffer = buffer;
    streamCount = n;
    reported = n;
    if (admission == ERR_OK)
    {
        pending = 1;
    }
    return admission;
}

ErrorCode hal_analog_read(RowId row, uint16_t *mv)
{
    (void)row;
    *mv = 1650;
    return ERR_OK;
}

ErrorCode hal_analog_write(SignalId s, uint16_t mv)
{
    (void)s;
    (void)mv;
    return ERR_OK;
}

ErrorCode hal_pin_mode(RowId row, PinMode mode)
{
    (void)row;
    (void)mode;
    return ERR_OK;
}

ErrorCode hal_pin_read(RowId row, uint8_t *level)
{
    (void)row;
    *level = 0;
    return ERR_OK;
}

ErrorCode hal_pin_write(RowId row, uint8_t level)
{
    (void)row;
    (void)level;
    return ERR_OK;
}

ErrorCode hal_pulse_send(RowId row, const uint32_t *items, uint16_t n, Completion done)
{
    (void)row;
    (void)items;
    (void)n;
    (void)done;
    if (admission == ERR_OK)
    {
        pending = 1;
    }
    return admission;
}

ErrorCode hal_pulse_receive(RowId row, uint32_t *items, uint16_t n, uint32_t idle, uint32_t timeout,
                            Completion done)
{
    (void)row;
    (void)items;
    (void)n;
    (void)idle;
    (void)timeout;
    (void)done;
    ++rxCalls;
    receiving = 1;
    if (rxAdmission == ERR_OK)
    {
        pending = 1;
    }
    return rxAdmission;
}

static ErrorCode stream(void)
{
    char *args[] = {
        "stream",
        "1",
        "10000",
        "10000",
    };
    return benchStream(4, args);
}

static void test_stream_setup_failure_does_not_acquire_buffer(void)
{
    queueFail = 1;
    TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY, stream());
    TEST_ASSERT_EQUAL(0, allocations);
    queueFail = 0;
    allocationFail = 1;
    TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY, stream());
    TEST_ASSERT_EQUAL(0, allocations);
    TEST_ASSERT_EQUAL(0, receives);
}

static void test_repeated_stream_releases_only_after_completion(void)
{
    unsigned queuesBefore = queueCreates;

    for (unsigned i = 0; i < 3; ++i)
    {
        TEST_ASSERT_EQUAL(ERR_OK, stream());
        TEST_ASSERT_EQUAL(10000, reported);
        TEST_ASSERT_EQUAL(i + 1, allocations);
        TEST_ASSERT_EQUAL(allocations, frees);
        TEST_ASSERT_EQUAL(0, live);
    }
    TEST_ASSERT_LESS_OR_EQUAL(1, queueCreates - queuesBefore);
}

static void test_stream_start_failure_and_terminal_failure_release_buffer(void)
{
    admission = HAL_BUSY;
    TEST_ASSERT_EQUAL(HAL_BUSY, stream());
    TEST_ASSERT_EQUAL(0, receives);
    TEST_ASSERT_EQUAL(1, frees);
    admission = ERR_OK;
    terminal = HAL_IO;
    TEST_ASSERT_EQUAL(HAL_IO, stream());
    TEST_ASSERT_EQUAL(2, frees);
}

static void test_stream_rejects_impossible_completion_length(void)
{
    oversized = 1;
    TEST_ASSERT_EQUAL(HAL_IO, stream());
    TEST_ASSERT_EQUAL(1, frees);
}

static void test_onewire_does_not_read_failed_or_oversized_completion(void)
{
    char *args[] = {
        "onewire_reset",
        "0",
    };
    admission = HAL_BUSY;
    TEST_ASSERT_EQUAL(HAL_BUSY, benchOnewireReset(2, args));
    TEST_ASSERT_EQUAL(0, receives);
    TEST_ASSERT_EQUAL(0, rxCalls);
    admission = ERR_OK;
    terminal = HAL_IO;
    TEST_ASSERT_EQUAL(HAL_IO, benchOnewireReset(2, args));
    TEST_ASSERT_EQUAL(0, rxCalls);
    terminal = ERR_OK;
    pulseLength = 65;
    TEST_ASSERT_EQUAL(HAL_IO, benchOnewireReset(2, args));
    TEST_ASSERT_EQUAL(1, rxCalls);
}

static void test_onewire_receive_failures_and_exact_capacity(void)
{
    char *args[] = {
        "onewire_reset",
        "0",
    };
    rxAdmission = HAL_BUSY;
    TEST_ASSERT_EQUAL(HAL_BUSY, benchOnewireReset(2, args));
    TEST_ASSERT_EQUAL(1, rxCalls);
    receiving = 0;
    rxAdmission = ERR_OK;
    rxTerminal = HAL_TIMEOUT;
    TEST_ASSERT_EQUAL(HAL_TIMEOUT, benchOnewireReset(2, args));
    receiving = 0;
    rxTerminal = ERR_OK;
    pulseLength = 64;
    TEST_ASSERT_EQUAL(ERR_OK, benchOnewireReset(2, args));
    TEST_ASSERT_EQUAL(3, rxCalls);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_stream_setup_failure_does_not_acquire_buffer);
    RUN_TEST(test_repeated_stream_releases_only_after_completion);
    RUN_TEST(test_stream_start_failure_and_terminal_failure_release_buffer);
    RUN_TEST(test_stream_rejects_impossible_completion_length);
    RUN_TEST(test_onewire_does_not_read_failed_or_oversized_completion);
    RUN_TEST(test_onewire_receive_failures_and_exact_capacity);
    return UNITY_END();
}
