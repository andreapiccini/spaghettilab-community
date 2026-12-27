#include "unity.h"
#define assert(x) TEST_ASSERT_TRUE(x)
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "capture_ring.h"
extern ErrorCode referenceCaptureRingInit(CaptureRing *, uint16_t *, uint32_t, uint32_t, uint8_t,
                                          uint8_t, uint8_t, uint16_t, uint16_t);
extern uint8_t referenceCaptureRingPush(CaptureRing *, uint16_t);
extern void referenceCaptureRingTrigger(CaptureRing *);
static uint32_t seed = 0x5bb2026;

static uint32_t rnd(void)
{
    seed ^= seed << 13;
    seed ^= seed >> 17;
    seed ^= seed << 5;
    return seed;
}

static void test_random_blocks_match_frozen_scalar(void)
{
    unsigned cases = 0;
    unsigned blocks = 0;

    for (unsigned iter = 0; iter < 12000; ++iter)
    {
        uint16_t a[1024];
        uint16_t b[1024];
        uint16_t input[512];
        memset(a, 0x33, sizeof a);
        memset(b, 0x33, sizeof b);
        uint32_t capacity = 1 + rnd() % 1024;
        uint32_t window = 1 + rnd() % capacity;
        unsigned percentages[] = {
            0,
            1,
            20,
            50,
            99,
            100,
        };
        uint8_t pre = percentages[iter % 6];
        uint8_t kind = iter % 5;
        uint8_t analog = (iter / 5) % 2;
        CaptureRing x;
        CaptureRing y;
        assert(referenceCaptureRingInit(&x, a, capacity, window, pre, analog, kind, 4, 1500) == 0);
        assert(capture_ring_init(&y, b, capacity, window, pre, analog, kind, 4, 1500) == 0);

        for (unsigned turn = 0; turn < 40; ++turn)
        {
            uint16_t count = (uint16_t)(rnd() % 513);

            for (unsigned i = 0; i < count; ++i)
            {
                input[i] = (uint16_t)rnd();
            }
            if (turn == iter % 20)
            {
                referenceCaptureRingTrigger(&x);
                capture_ring_trigger(&y);
            }

            for (unsigned i = 0; i < count && !x.complete; ++i)
            {
                referenceCaptureRingPush(&x, input[i]);
            }
            capture_ring_push_block(&y, input, count);
            CaptureRing p = x;
            CaptureRing q = y;
            p.data = q.data = NULL;
            assert(memcmp(&p, &q, sizeof p) == 0);
            assert(memcmp(a, b, sizeof a) == 0);
            ++blocks;
        }
        ++cases;
    }
    printf("cases=%u blocks=%u all_fields_and_storage_equal=1\n", cases, blocks);
    return;
}

static void test_long_absent_prefix_wrap_and_boundary_trigger(void)
{
    unsigned tests = 0;
    unsigned blocks = 0;
    const unsigned caps[] = {
        1,
        2,
        257,
        1024,
    };
    const unsigned percent[] = {
        0,
        1,
        20,
        50,
        99,
        100,
    };

    for (unsigned analog = 0; analog < 2; ++analog)
    {
        for (unsigned kind = 1; kind <= 4; ++kind)
        {
            for (unsigned ci = 0; ci < 4; ++ci)
            {
                for (unsigned pi = 0; pi < 6; ++pi)
                {
                    for (unsigned forced = 0; forced < 2; ++forced)
                    {
                        uint16_t a[1024];
                        uint16_t b[1024];
                        uint16_t input[512];
                        memset(a, 0x33, sizeof a);
                        memset(b, 0x33, sizeof b);
                        CaptureRing x;
                        CaptureRing y;
                        unsigned cap = caps[ci];
                        unsigned window = (cap + 1) / 2;
                        assert(!referenceCaptureRingInit(
                            &x, a, cap, window, percent[pi], analog, kind, 4, 1500));
                        assert(!capture_ring_init(
                            &y, b, cap, window, percent[pi], analog, kind, 4, 1500));
                        unsigned high = (kind == 2 || kind == 4);
                        uint16_t base;
                        if (analog)
                        {
                            if (high)
                            {
                                base = 2000;
                            }
                            else
                            {
                                base = 100;
                            }
                        }
                        else
                        {
                            if (high)
                            {
                                base = 4;
                            }
                            else
                            {
                                base = 0;
                            }
                        }
                        uint16_t other;
                        if (analog)
                        {
                            if (high)
                            {
                                other = 100;
                            }
                            else
                            {
                                other = 2000;
                            }
                        }
                        else
                        {
                            if (high)
                            {
                                other = 0;
                            }
                            else
                            {
                                other = 4;
                            }
                        }

                        for (unsigned turn = 0; turn < 50; ++turn)
                        {
                            for (unsigned i = 0; i < 512; ++i)
                            {
                                input[i] = base;
                            }
                            if (turn == 30)
                            {
                                if (forced)
                                {
                                    referenceCaptureRingTrigger(&x);
                                    capture_ring_trigger(&y);
                                }
                                else
                                {
                                    input[511] = other;
                                }
                            }

                            for (unsigned i = 0; i < 512 && !x.complete; ++i)
                            {
                                referenceCaptureRingPush(&x, input[i]);
                            }
                            capture_ring_push_block(&y, input, 512);
                            CaptureRing p = x;
                            CaptureRing q = y;
                            p.data = q.data = 0;
                            assert(!memcmp(&p, &q, sizeof p));
                            assert(!memcmp(a, b, sizeof a));
                            ++blocks;
                        }
                        ++tests;
                    }
                }
            }
        }
    }
    printf("long_prefix_cases=%u blocks=%u all_fields_and_storage_equal=1\n", tests, blocks);
}

void setUp(void)
{
}

void tearDown(void)
{
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_random_blocks_match_frozen_scalar);
    RUN_TEST(test_long_absent_prefix_wrap_and_boundary_trigger);
    return UNITY_END();
}
