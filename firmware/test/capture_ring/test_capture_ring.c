/** MEAS-03: exact ring ordering and trigger placement without platform timing. */
#include "unity.h"
#include <stdlib.h>
#include "decisions.h"
#include "capture_ring.h"
#include "error_codes.h"
static CaptureRing ring;
static uint16_t storage[16];

void setUp(void)
{
}

void tearDown(void)
{
}

static void test_rising_trigger_at_twenty_percent_after_wrap(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, capture_ring_init(&ring, storage, 16, 10, 20, 0, 1, 4, 0));

    for (unsigned i = 0; i < 37; ++i)
    {
        TEST_ASSERT_FALSE(capture_ring_push(&ring, 0));
    }

    for (unsigned i = 0; i < 8; ++i)
    {
        TEST_ASSERT_EQUAL(i == 7, capture_ring_push(&ring, 4));
    }
    TEST_ASSERT_EQUAL(2, ring.pre);
    uint16_t sample;

    for (unsigned i = 0; i < 10; ++i)
    {
        TEST_ASSERT_EQUAL(ERR_OK, capture_ring_get(&ring, i, &sample));
        UNITY_INT selectedExpected;
        if (i < 2)
        {
            selectedExpected = 0;
        }
        else
        {
            selectedExpected = 4;
        }
        TEST_ASSERT_EQUAL(selectedExpected, sample);
    }
}

static void test_analog_falling_and_level_triggers(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, capture_ring_init(&ring, storage, 16, 4, 50, 1, 2, 0, 2000));
    capture_ring_push(&ring, 2500);
    capture_ring_push(&ring, 2400);
    capture_ring_push(&ring, 1999);
    TEST_ASSERT_TRUE(capture_ring_push(&ring, 1000));
    uint16_t sample;
    const uint16_t expected[] = {
        2500,
        2400,
        1999,
        1000,
    };

    for (unsigned i = 0; i < 4; ++i)
    {
        capture_ring_get(&ring, i, &sample);
        TEST_ASSERT_EQUAL(expected[i], sample);
    }

    for (unsigned kind = 3; kind <= 4; ++kind)
    {
        capture_ring_init(&ring, storage, 16, 1, 0, 1, (uint8_t)kind, 0, 2000);
        uint16_t selectedSample;
        if (kind == 3)
        {
            selectedSample = 2000;
        }
        else
        {
            selectedSample = 1999;
        }
        TEST_ASSERT_TRUE(capture_ring_push(&ring, selectedSample));
    }
}

static void test_immediate_forced_and_full_prehistory(void)
{
    capture_ring_init(&ring, storage, 16, 4, 90, 0, 0, 0, 0);

    for (unsigned i = 0; i < 4; ++i)
    {
        TEST_ASSERT_EQUAL(i == 3, capture_ring_push(&ring, (uint16_t)i));
    }
    TEST_ASSERT_EQUAL(0, ring.pre);
    uint16_t sample;

    for (unsigned i = 0; i < 4; ++i)
    {
        capture_ring_get(&ring, i, &sample);
        TEST_ASSERT_EQUAL(i, sample);
    }
    capture_ring_init(&ring, storage, 16, 4, 100, 0, 1, 1, 0);
    capture_ring_trigger(&ring);

    for (unsigned i = 0; i < 4; ++i)
    {
        TEST_ASSERT_FALSE(capture_ring_push(&ring, 0));
    }
    TEST_ASSERT_TRUE(capture_ring_push(&ring, 1));

    for (unsigned i = 0; i < 4; ++i)
    {
        capture_ring_get(&ring, i, &sample);
        TEST_ASSERT_EQUAL(0, sample);
    }
}

static void test_reject_invalid_bounds_and_immutable_complete_window(void)
{
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, capture_ring_init(&ring, storage, 4, 5, 20, 0, 1, 1, 0));
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, capture_ring_init(&ring, storage, 16, 4, 101, 0, 1, 1, 0));
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, capture_ring_init(&ring, storage, 16, 4, 20, 0, 1, 3, 0));
    capture_ring_init(&ring, storage, 16, 1, 0, 0, 0, 0, 0);
    capture_ring_push(&ring, 42);
    capture_ring_push(&ring, 99);
    uint16_t sample;
    capture_ring_get(&ring, 0, &sample);
    TEST_ASSERT_EQUAL(42, sample);
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, capture_ring_get(&ring, 1, &sample));
}

static void test_full_512kb_window_keeps_guards_and_order_after_wrap(void)
{
    const uint32_t capacity = D53_CAPTURE_BUFFER_BYTES / 2u;
    uint16_t *memory = malloc((capacity + 2u) * sizeof *memory);
    TEST_ASSERT_NOT_NULL(memory);
    memory[0] = 0x1234;
    memory[capacity + 1] = 0xabcd;
    CaptureRing full;
    TEST_ASSERT_EQUAL(ERR_OK,
                      capture_ring_init(&full, memory + 1, capacity, capacity, 50, 0, 1, 4, 0));

    for (uint32_t i = 0; i < capacity + 37; ++i)
    {
        TEST_ASSERT_FALSE(capture_ring_push(&full, 0));
    }

    for (uint32_t i = 0; i < capacity / 2; ++i)
    {
        TEST_ASSERT_EQUAL(i + 1 == capacity / 2, capture_ring_push(&full, 4));
    }
    uint16_t value;
    TEST_ASSERT_EQUAL(capacity / 2, full.pre);

    for (uint32_t i = 0; i < capacity; ++i)
    {
        capture_ring_get(&full, i, &value);
        UNITY_INT selectedExpected2;
        if (i < capacity / 2)
        {
            selectedExpected2 = 0;
        }
        else
        {
            selectedExpected2 = 4;
        }
        TEST_ASSERT_EQUAL(selectedExpected2, value);
    }
    TEST_ASSERT_EQUAL_HEX16(0x1234, memory[0]);
    TEST_ASSERT_EQUAL_HEX16(0xabcd, memory[capacity + 1]);
    free(memory);
}
#if defined(SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE) && SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE
#include "hal_sampler.h"

static void test_partitioned_ring_wrap_preserves_entire_dma_loan_tail(void)
{
    const uint32_t capacity = (D53_CAPTURE_BUFFER_BYTES - HAL_SAMPLER_DIGITAL_WORKSPACE_BYTES) / 2u;
    uint16_t *arena = malloc(D53_CAPTURE_BUFFER_BYTES);
    TEST_ASSERT_NOT_NULL(arena);

    for (uint32_t i = capacity; i < D53_CAPTURE_BUFFER_BYTES / 2u; i++)
    {
        arena[i] = 0xa55a;
    }
    CaptureRing part;
    TEST_ASSERT_EQUAL(ERR_OK, capture_ring_init(&part, arena, capacity, 15000, 50, 0, 1, 4, 0));

    for (uint32_t i = 0; i < capacity + 37; i++)
    {
        TEST_ASSERT_FALSE(capture_ring_push(&part, 0));
    }

    for (uint32_t i = 0; i < 7500; i++)
    {
        TEST_ASSERT_EQUAL(i == 7499, capture_ring_push(&part, 4));
    }

    for (uint32_t i = capacity; i < D53_CAPTURE_BUFFER_BYTES / 2u; i++)
    {
        TEST_ASSERT_EQUAL_HEX16(0xa55a, arena[i]);
    }
    uint16_t sample;

    for (uint32_t i = 0; i < 15000; i++)
    {
        TEST_ASSERT_EQUAL(ERR_OK, capture_ring_get(&part, i, &sample));
        UNITY_INT selectedExpected3;
        if (i < 7500)
        {
            selectedExpected3 = 0;
        }
        else
        {
            selectedExpected3 = 4;
        }
        TEST_ASSERT_EQUAL(selectedExpected3, sample);
    }
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE,
                      capture_ring_init(&part, arena, capacity, capacity + 1, 0, 0, 0, 0, 0));
    free(arena);
}
#endif
int main(void)
{
    UNITY_BEGIN();
#if defined(SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE) && SBB_EXPERIMENT_DIGITAL_PSRAM_WORKSPACE
    RUN_TEST(test_partitioned_ring_wrap_preserves_entire_dma_loan_tail);
#endif
    RUN_TEST(test_full_512kb_window_keeps_guards_and_order_after_wrap);
    RUN_TEST(test_rising_trigger_at_twenty_percent_after_wrap);
    RUN_TEST(test_analog_falling_and_level_triggers);
    RUN_TEST(test_immediate_forced_and_full_prehistory);
    RUN_TEST(test_reject_invalid_bounds_and_immutable_complete_window);
    return UNITY_END();
}
