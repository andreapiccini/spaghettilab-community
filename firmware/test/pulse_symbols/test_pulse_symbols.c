/**
 * @file test_pulse_symbols.c
 * @brief PC test of the RMT symbol conversion. Backlog: HAL-06.
 */
#include "unity.h"
#include "test_support.h"

#include "pulse_symbols.h"

void setUp(void)
{
    test_reset_all();
}

void tearDown(void)
{
}

/* HAL-06: a 10 ms element -> 4 half symbols, 100 000 ticks in total. */
static void test_long_item_split(void)
{
    const uint32_t item = 0x80000000u | 100000u;
    uint32_t words[8];
    int halves = 0;
    int n = pulseItemsToWords(&item, 1, words, 8, &halves);
    TEST_ASSERT_EQUAL_INT(4, halves);
    TEST_ASSERT_EQUAL_INT(2, n);
    uint32_t sum = 0;

    for (int w = 0; w < n; w++)
    {
        TEST_ASSERT_EQUAL_HEX32(0x80008000u, words[w] & 0x80008000u); /* level 1 */
        sum += (words[w] & 0x7FFFu) + ((words[w] >> 16) & 0x7FFFu);
    }
    TEST_ASSERT_EQUAL_UINT32(100000u, sum);

    uint32_t back[4];
    TEST_ASSERT_EQUAL_UINT16(1, pulse_words_to_items(words, n, back, 4));
    TEST_ASSERT_EQUAL_HEX32(item, back[0]);
}

/* HAL-06: odd number of halves ends with a zero half; round trip. */
static void test_round_trip(void)
{
    const uint32_t items[3] = {
        0x80000000u | 10u,
        20u,
        0x80000000u | 30u,
    };
    uint32_t words[4];
    int halves = 0;
    int n = pulseItemsToWords(items, 3, words, 4, &halves);
    TEST_ASSERT_EQUAL_INT(3, halves);
    TEST_ASSERT_EQUAL_INT(2, n);
    TEST_ASSERT_EQUAL_HEX32(0, words[1] >> 16);
    uint32_t back[4];
    TEST_ASSERT_EQUAL_UINT16(3, pulse_words_to_items(words, n, back, 4));
    TEST_ASSERT_EQUAL_HEX32_ARRAY(items, back, 3);
}

/* HAL-06: not enough room -> -1. */
static void test_too_long(void)
{
    const uint32_t item = 0x7FFFFFFFu;
    uint32_t words[2];
    TEST_ASSERT_EQUAL_INT(-1, pulseItemsToWords(&item, 1, words, 2, NULL));
}

static void test_stream_matches_bulk_with_zero_items_and_odd_tail(void)
{
    uint32_t items[] = {
        0,
        0x80000064u,
        0,
        100000u,
        0x80000001u,
    };
    uint32_t expected[8];
    uint32_t actual[8];
    int halves;
    int count = pulseItemsToWords(items, 5, expected, 8, &halves);
    PulseWordStream stream;
    pulse_stream_init(&stream, items, 5);
    unsigned n = 0;

    while (n < 8 && pulse_stream_next(&stream, &actual[n]))
    {
        ++n;
    }
    TEST_ASSERT_EQUAL(count, n);
    TEST_ASSERT_EQUAL_HEX32_ARRAY(expected, actual, n);
    pulse_stream_init(&stream, items, 5);
    uint32_t first;
    TEST_ASSERT_EQUAL(1, pulse_stream_next(&stream, &first));
    TEST_ASSERT_EQUAL(expected[0], first);
}

static void test_full_duration_stream_does_not_need_a_large_buffer(void)
{
    const uint32_t items[] = {
        0xffffffffu,
        1,
        0x80000002u,
    };
    PulseWordStream stream;
    pulse_stream_init(&stream, items, 3);
    uint32_t word;
    uint64_t total = 0;
    unsigned words = 0;

    while (pulse_stream_next(&stream, &word))
    {
        total += (word & 0x7fffu) + ((word >> 16) & 0x7fffu);
        ++words;
        if (words > 40000)
        {
            TEST_FAIL_MESSAGE("stream did not terminate");
        }
    }
    TEST_ASSERT_GREATER_THAN(512, words);
    TEST_ASSERT_EQUAL_UINT64(2147483650ull, total);
    TEST_ASSERT_LESS_OR_EQUAL(32, sizeof stream);
}

static void test_stream_all_256_maximum_items_with_bounded_memory(void)
{
    uint32_t items[256];

    for (unsigned i = 0; i < 256; ++i)
    {
        uint32_t selectedFlags = (1000000u);
        if (i & 1)
        {
            selectedFlags |= 0x80000000u;
        }
        items[i] = selectedFlags;
    }
    PulseWordStream stream;
    pulse_stream_init(&stream, items, 256);
    uint32_t word;
    uint64_t total = 0;
    unsigned count = 0;

    while (pulse_stream_next(&stream, &word))
    {
        total += (word & 0x7fffu) + ((word >> 16) & 0x7fffu);
        ++count;
    }
    TEST_ASSERT_EQUAL(3968, count);
    TEST_ASSERT_EQUAL_UINT64(256000000ull, total);
}

typedef struct
{
    uint32_t words[4000];
    unsigned used;
    unsigned budget;
} TestSink;

static uint8_t saveWord(void *arg, const uint32_t *word)
{
    TestSink *sink = arg;
    if (!sink->budget)
    {
        return PULSE_SINK_FULL;
    }
    if (sink->used >= 4000)
    {
        TEST_FAIL_MESSAGE("test sink overflow");
        return PULSE_SINK_FULL;
    }
    sink->words[sink->used++] = *word;
    --sink->budget;
    uint32_t selectedFlags2 = (PULSE_SINK_CONSUMED);
    if (sink->budget)
    {
    }
    else
    {
        selectedFlags2 |= PULSE_SINK_FULL;
    }
    return selectedFlags2;
}

static void test_actual_stream_encoder_survives_empty_and_exact_full_refills(void)
{
    uint32_t items[256];
    uint32_t expected[4000];

    for (unsigned i = 0; i < 256; ++i)
    {
        uint32_t selectedFlags3 = (1000000u);
        if (i & 1)
        {
            selectedFlags3 |= 0x80000000u;
        }
        items[i] = selectedFlags3;
    }
    int count = pulseItemsToWords(items, 256, expected, 4000, NULL);
    TEST_ASSERT_EQUAL(3968, count);
    const unsigned budgets[] = {
        0,
        1,
        7,
        48,
    };

    for (unsigned pass = 0; pass < 4; ++pass)
    {
        PulseStreamEncoder encoder = {0};
        TestSink sink = {0};
        uint8_t complete = 0;
        uint8_t full = 0;

        for (unsigned call = 0; call < 5000 && !complete; ++call)
        {
            sink.budget = budgets[(pass + call) % 4];
            unsigned before = sink.used;
            uint32_t written =
                pulse_stream_encode(&encoder, items, 256, saveWord, &sink, &complete, &full);
            TEST_ASSERT_EQUAL(sink.used - before, written);
            TEST_ASSERT_TRUE(complete || full);
        }
        TEST_ASSERT_TRUE(complete);
        TEST_ASSERT_EQUAL(count, sink.used);
        TEST_ASSERT_EQUAL_HEX32_ARRAY(expected, sink.words, sink.used);
    }
    /* Exactly one symbol of space: both FULL and COMPLETE must be reported. */
    const uint32_t shortItems[2] = {
        100,
        0x80000064,
    };
    PulseStreamEncoder encoder = {0};
    TestSink sink = {.budget = 1};
    uint8_t complete;
    uint8_t full;
    TEST_ASSERT_EQUAL(
        1, pulse_stream_encode(&encoder, shortItems, 2, saveWord, &sink, &complete, &full));
    TEST_ASSERT_EQUAL(1, complete);
    TEST_ASSERT_EQUAL(1, full);
    encoder = (PulseStreamEncoder){0};
    sink = (TestSink){.budget = 1};
    TEST_ASSERT_EQUAL(
        1, pulse_stream_encode(&encoder, shortItems, 2, saveWord, &sink, &complete, &full));
    TEST_ASSERT_EQUAL(1, complete);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_actual_stream_encoder_survives_empty_and_exact_full_refills);
    RUN_TEST(test_stream_matches_bulk_with_zero_items_and_odd_tail);
    RUN_TEST(test_full_duration_stream_does_not_need_a_large_buffer);
    RUN_TEST(test_stream_all_256_maximum_items_with_bounded_memory);
    RUN_TEST(test_long_item_split);
    RUN_TEST(test_round_trip);
    RUN_TEST(test_too_long);
    return UNITY_END();
}
