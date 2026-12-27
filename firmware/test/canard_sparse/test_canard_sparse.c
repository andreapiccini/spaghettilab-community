/** Local libcanard sparse adaptation: independent wire, real 16KiB O1Heap. */
#include <string.h>
#include <stdint.h>
#include "unity.h"
#include "canard.h"
#include "o1heap.h"
static _Alignas(64) uint8_t arena[16384];
static O1HeapInstance *heap;
static struct CanardInstance instance;
static struct CanardRxSubscription subscription;
static uint8_t failNext;

static void *allocate(void *ctx, size_t n)
{
    if (failNext)
    {
        failNext = 0;
        return NULL;
    }
    return o1heapAllocate(ctx, n);
}

static void release(void *ctx, size_t size, void *data)
{
    (void)size;
    o1heapFree(ctx, data);
}

void setUp(void)
{
    memset(arena, 0, sizeof arena);
    heap = o1heapInit(arena, sizeof arena);
    TEST_ASSERT_NOT_NULL(heap);
    instance = canardInit((struct CanardMemoryResource){
        .user_reference = heap, .allocate = allocate, .deallocate = release});
    instance.node_id = 42;
    memset(&subscription, 0, sizeof subscription);
    failNext = 0;
    TEST_ASSERT_EQUAL(
        1,
        canardRxSubscribe(&instance, CanardTransferKindMessage, 1200, 12, 1000000, &subscription));
}

void tearDown(void)
{
    canardRxUnsubscribe(&instance, CanardTransferKindMessage, 1200);
    TEST_ASSERT_EQUAL(0, o1heapGetDiagnostics(heap).allocated);
    TEST_ASSERT_TRUE(o1heapDoInvariantsHold(heap));
}

static int8_t feed(uint8_t node, uint8_t tid, uint8_t tail, uint64_t time, const uint8_t *data,
                   size_t size)
{
    uint8_t wire[8];
    TEST_ASSERT_LESS_OR_EQUAL(7, size);
    if (size)
    {
        memcpy(wire, data, size);
    }
    wire[size] = (uint8_t)(tail | tid);
    struct CanardFrame frame = {.extended_can_id = (3u << 26) | (3u << 21) | (1200u << 8) | node,
                                .payload = {.data = wire, .size = size + 1}};
    struct CanardRxTransfer transfer;
    struct CanardRxSubscription *out = NULL;
    int8_t result = canardRxAccept(&instance, time, &frame, 0, &transfer, &out);
    if (result == 1)
    {
        TEST_ASSERT_EQUAL(node, transfer.metadata.remote_node_id);
        TEST_ASSERT_EQUAL(tid, transfer.metadata.transfer_id);
        TEST_ASSERT_EQUAL_PTR(&subscription, out);
        release(heap, transfer.payload.allocated_size, transfer.payload.data);
    }
    return result;
}

static void test_all_128_source_ids_reverse_insertion_and_replay_survive_growth(void)
{
    uint8_t byte = 7;

    for (int node = 127; node >= 0; node--)
    {
        TEST_ASSERT_EQUAL(1, feed((uint8_t)node, 0, 0xe0, 100, &byte, 1));
    }
    TEST_ASSERT_EQUAL(128, subscription.session_count);
    TEST_ASSERT_EQUAL(8, subscription.session_capacity);

    for (unsigned node = 0; node < 128; node++)
    {
        TEST_ASSERT_EQUAL(0, feed(node, 0, 0xe0, 200, &byte, 1));
        TEST_ASSERT_EQUAL(1, feed(node, 1, 0xe0, 300, &byte, 1));
    }
    TEST_ASSERT_EQUAL(0, o1heapGetDiagnostics(heap).oom_count);
}

static void test_failed_growth_keeps_existing_replay_state_and_can_retry(void)
{
    uint8_t byte = 2;
    TEST_ASSERT_EQUAL(1, feed(127, 0, 0xe0, 100, &byte, 1));
    size_t used = o1heapGetDiagnostics(heap).allocated;
    failNext = 1;
    TEST_ASSERT_EQUAL(-CANARD_ERROR_OUT_OF_MEMORY, feed(0, 0, 0xe0, 200, &byte, 1));
    TEST_ASSERT_EQUAL(1, subscription.session_count);
    TEST_ASSERT_EQUAL(used, o1heapGetDiagnostics(heap).allocated);
    TEST_ASSERT_EQUAL(0, feed(127, 0, 0xe0, 201, &byte, 1));
    TEST_ASSERT_EQUAL(1, feed(127, 1, 0xe0, 202, &byte, 1));
    TEST_ASSERT_EQUAL(1, feed(0, 0, 0xe0, 203, &byte, 1));
    TEST_ASSERT_EQUAL(2, subscription.session_count);
}

static void test_missing_non_sot_does_not_allocate_and_timeout_restarts_session(void)
{
    uint8_t byte = 2;
    failNext = 1;
    TEST_ASSERT_EQUAL(0, feed(0, 0, 0x40, 100, &byte, 1));
    TEST_ASSERT_EQUAL(1, failNext);
    failNext = 0;
    TEST_ASSERT_EQUAL(0, subscription.session_count);
    TEST_ASSERT_EQUAL(0, o1heapGetDiagnostics(heap).allocated);
    TEST_ASSERT_EQUAL(1, feed(0, 31, 0xe0, 101, &byte, 1));
    TEST_ASSERT_EQUAL(1, feed(0, 0, 0xe0, 102, &byte, 1));
    TEST_ASSERT_EQUAL(0, feed(0, 0, 0xe0, 103, &byte, 1));
    TEST_ASSERT_EQUAL(1, feed(0, 0, 0xe0, 2000103, &byte, 1));
}

static void partialPayloadRelocation(uint8_t chunk)
{
    /* Independent CRC-16/CCITT for 8-byte payload. First session keeps a pending
     * payload pointer while lower/higher source IDs force insertions/reallocations. */
    uint8_t bytes[10] = {
        0,
        1,
        2,
        3,
        4,
        5,
        6,
        7,
    };
    uint16_t crc = 0xffff;

    for (unsigned i = 0; i < 8; i++)
    {
        crc ^= (uint16_t)bytes[i] << 8;

        for (unsigned bit = 0; bit < 8; bit++)
        {
            if (crc & 0x8000)
            {
                crc = (uint16_t)((crc << 1) ^ 0x1021);
            }
            else
            {
                crc = (uint16_t)(crc << 1);
            }
        }
    }
    bytes[8] = (uint8_t)(crc >> 8);
    bytes[9] = (uint8_t)crc;
    if (chunk)
    {
        for (unsigned i = 0; i < 8; i++)
        {
            TEST_ASSERT_EQUAL(1, feed(i, 0, 0xe0, 90, bytes, 1));
        }
    }
    TEST_ASSERT_EQUAL(0, feed(60, 4, 0xa0, 100, bytes, 7));
    unsigned firstFrame = 0;
    if (chunk)
    {
        firstFrame = 8;
    }

    for (unsigned i = firstFrame; i < 100; i++)
    {
        if (i != 60)
        {
            TEST_ASSERT_EQUAL(1, feed(i, 0, 0xe0, 110, bytes, 1));
        }
    }
    TEST_ASSERT_EQUAL(1, feed(60, 4, 0x40, 120, bytes + 7, 3));
    TEST_ASSERT_EQUAL(1, canardRxUnsubscribe(&instance, CanardTransferKindMessage, 1200));
    TEST_ASSERT_EQUAL(0, o1heapGetDiagnostics(heap).allocated);
    TEST_ASSERT_NULL(subscription.sessions);
    TEST_ASSERT_EQUAL(
        1,
        canardRxSubscribe(&instance, CanardTransferKindMessage, 1200, 4, 1000000, &subscription));
    TEST_ASSERT_EQUAL(1, feed(60, 4, 0xe0, 121, bytes, 1));
    TEST_ASSERT_EQUAL(1, canardRxUnsubscribe(&instance, CanardTransferKindMessage, 1200));
    TEST_ASSERT_EQUAL(
        1,
        canardRxSubscribe(&instance, CanardTransferKindMessage, 1200, 12, 1000000, &subscription));
}

static void test_partial_payload_survives_vector_relocation_and_unsubscribe_frees_all(void)
{
    partialPayloadRelocation(0);
    partialPayloadRelocation(1);
}

static void test_failed_chunk_allocation_preserves_full_first_group(void)
{
    uint8_t byte = 2;

    for (unsigned i = 0; i < 8; i++)
    {
        TEST_ASSERT_EQUAL(1, feed(i, 0, 0xe0, 100, &byte, 1));
    }
    size_t used = o1heapGetDiagnostics(heap).allocated;
    failNext = 1;
    TEST_ASSERT_EQUAL(-CANARD_ERROR_OUT_OF_MEMORY, feed(127, 0, 0xe0, 200, &byte, 1));
    TEST_ASSERT_EQUAL(8, subscription.session_count);
    TEST_ASSERT_EQUAL(used, o1heapGetDiagnostics(heap).allocated);

    for (unsigned i = 0; i < 8; i++)
    {
        TEST_ASSERT_EQUAL(0, feed(i, 0, 0xe0, 201, &byte, 1));
        TEST_ASSERT_EQUAL(1, feed(i, 1, 0xe0, 202, &byte, 1));
    }
    TEST_ASSERT_EQUAL(1, feed(127, 0, 0xe0, 203, &byte, 1));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_all_128_source_ids_reverse_insertion_and_replay_survive_growth);
    RUN_TEST(test_failed_growth_keeps_existing_replay_state_and_can_retry);
    RUN_TEST(test_missing_non_sot_does_not_allocate_and_timeout_restarts_session);
    RUN_TEST(test_partial_payload_survives_vector_relocation_and_unsubscribe_frees_all);
    RUN_TEST(test_failed_chunk_allocation_preserves_full_first_group);
    return UNITY_END();
}
