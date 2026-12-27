/** TOP-02: complete-sized plans, lossless reboot and hostile reference checks. */
#include <string.h>
#include "unity.h"
#include "test_support.h"
#include "topology_plan.h"
#include "topology_store.h"
#include "sim_control.h"
#include "hal_system.h"
#include "internal_bus.h"
#include "error_codes.h"
static TopologyPlan plan;
static TopologyPlan decoded;
static uint8_t bytes[TOPOLOGY_PLAN_MAX_ENCODED];
static uint8_t again[TOPOLOGY_PLAN_MAX_ENCODED];
static sbb_Topology wire;

void setUp(void)
{
    test_reset_all();
    topology_plan_begin(&plan, 257);
}

void tearDown(void)
{
}

static void board(uint64_t uid)
{
    sbb_BoardEntry b = {.unique_id = uid};
    strcpy(b.name, "Spaghetti LAB");
    TEST_ASSERT_EQUAL(ERR_OK, topology_plan_board(&plan, &b));
}

static void fullPlan(void)
{
    for (unsigned i = 1; i <= 32; i++)
    {
        board(i);
    }

    for (unsigned i = 0; i < 32; i++)
    {
        sbb_DeviceEntryMsg d = {.device_id = i,
                                .class_id = 100 + i,
                                .board = i + 1,
                                .driver_chapter = i,
                                .bus = 0xff,
                                .address = 0xffff,
                                .topics_count = 1,
                                .topics = {256 + i}};
        TEST_ASSERT_EQUAL(ERR_OK, topology_plan_device(&plan, &d));
    }

    for (unsigned i = 0; i < 192; i++)
    {
        sbb_SharedTopic s = {.network = 256 + i,
                             .owner_board = (i % 32) + 1,
                             .can_channel = i,
                             .subscribers_count = 8};

        for (unsigned j = 0; j < 8; j++)
        {
            s.subscribers[j] = j + 1;
        }
        TEST_ASSERT_EQUAL(ERR_OK, topology_plan_shared(&plan, &s));

        for (unsigned j = 8; j < 32; j += 8)
        {
            uint64_t subscribers[8];

            for (unsigned k = 0; k < 8; k++)
            {
                subscribers[k] = j + k + 1;
            }
            TEST_ASSERT_EQUAL(ERR_OK, topology_plan_subscribers(&plan, 256 + i, subscribers, 8));
        }
    }
    TEST_ASSERT_EQUAL(ERR_OK, topology_plan_validate(&plan));
}

static void test_full_network_roundtrips_with_all_32_subscribers(void)
{
    fullPlan();
    uint32_t length;
    uint32_t second;
    TEST_ASSERT_LESS_OR_EQUAL(4200, sizeof plan);
    TEST_ASSERT_EQUAL(ERR_OK, topology_plan_encode(&plan, bytes, sizeof bytes, &length));
    TEST_ASSERT_EQUAL(sizeof bytes, length);
    TEST_ASSERT_EQUAL(32, bytes[8]);
    TEST_ASSERT_EQUAL(32, bytes[9]);
    TEST_ASSERT_EQUAL(192, bytes[10]);
    TopologyStoreTicket ticket;
    TEST_ASSERT_EQUAL(ERR_OK, topology_store_prepare(bytes, length, plan.version, &ticket));
    TEST_ASSERT_EQUAL(ERR_OK, topology_store_commit(&ticket));
    simRestart();
    const uint8_t *saved;
    TEST_ASSERT_EQUAL(ERR_OK, topology_store_load(&saved, &ticket));
    TEST_ASSERT_EQUAL(ERR_OK, topology_plan_decode(&decoded, saved, ticket.length));
    TEST_ASSERT_EQUAL(32, decoded.board_count);
    TEST_ASSERT_EQUAL(32, decoded.device_count);
    TEST_ASSERT_EQUAL(192, decoded.shared_count);

    for (unsigned i = 0; i < 192; i++)
    {
        TEST_ASSERT_EQUAL_HEX32(UINT32_MAX, decoded.shared[i].subscribers);
    }
    TEST_ASSERT_EQUAL(ERR_OK, topology_plan_encode(&decoded, again, sizeof again, &second));
    TEST_ASSERT_EQUAL(length, second);
    TEST_ASSERT_EQUAL_MEMORY(bytes, again, length);
}

static void test_same_wire_topology_builds_local_and_remote_registry_by_uid(void)
{
    memset(&wire, 0, sizeof wire);
    wire.version = 65537;
    wire.boards_count = 2;
    wire.boards[0].unique_id = UINT64_C(0xfedcba9876543210);
    strcpy(wire.boards[0].name, "Temperatura è A");
    wire.boards[1].unique_id = UINT64_C(0x123456789abcdef0);
    strcpy(wire.boards[1].name, "LED B");
    wire.devices_count = 2;

    for (unsigned i = 0; i < 2; i++)
    {
        wire.devices[i] = (sbb_DeviceEntryMsg){.device_id = 10 + i,
                                               .class_id = 1 + i,
                                               .board = wire.boards[i].unique_id,
                                               .driver_chapter = 1 + i,
                                               .bus = 0xff,
                                               .address = 0xffff,
                                               .topics_count = 1,
                                               .topics = {512 + i}};
    }
    wire.shared_count = 1;
    wire.shared[0] = (sbb_SharedTopic){.network = 512,
                                       .owner_board = wire.boards[0].unique_id,
                                       .subscribers_count = 1,
                                       .subscribers = {wire.boards[1].unique_id},
                                       .can_channel = 999};
    TEST_ASSERT_EQUAL(ERR_OK, topology_plan_from_flow(&plan, &wire));
    DeviceDescription devices[2];

    for (unsigned i = 0; i < 2; i++)
    {
        TEST_ASSERT_EQUAL(ERR_OK, topology_plan_description(&plan, i, &devices[i]));
    }

    for (unsigned boardId = 0; boardId < 2; boardId++)
    {
        /* Separate virtual boards use the actual boot dependency order. Registry
         * health registers a Bus observer; an uninitialized Bus is not a valid peer. */
        test_reset_all();
        TEST_ASSERT_EQUAL(ERR_OK, internal_bus_init());
        TEST_ASSERT_EQUAL(ERR_OK, simSetUniqueId(wire.boards[boardId].unique_id));
        uint64_t uid;
        hal_unique_id(&uid);
        TEST_ASSERT_EQUAL(ERR_OK, device_registry_init());
        TEST_ASSERT_EQUAL(ERR_OK, device_registry_build(devices, 2, uid));

        for (unsigned i = 0; i < 2; i++)
        {
            DeviceEntry e;
            device_registry_entry(i, &e);
            TEST_ASSERT_EQUAL(boardId == i, e.local);
            TEST_ASSERT_EQUAL_UINT64(wire.boards[i].unique_id, e.board);
        }
    }
    TEST_ASSERT_EQUAL(65537, plan.version);
    TEST_ASSERT_EQUAL(1, plan.shared[0].owner == 0);
    TEST_ASSERT_EQUAL_HEX32(2, plan.shared[0].subscribers);
}

static void test_long_device_topic_range_and_narrowing_are_validated(void)
{
    board(1);
    sbb_DeviceEntryMsg d = {.device_id = 1,
                            .class_id = 65535,
                            .board = 1,
                            .driver_chapter = 65535,
                            .bus = 0xff,
                            .address = 65535};
    TEST_ASSERT_EQUAL(ERR_OK, topology_plan_device_range(&plan, &d, 65535 - 191, 192));
    TEST_ASSERT_EQUAL(ERR_OK, topology_plan_validate(&plan));
    DeviceDescription out;
    TEST_ASSERT_EQUAL(ERR_OK, topology_plan_description(&plan, 0, &out));
    TEST_ASSERT_EQUAL(192, out.topic_count);
    d.device_id = 2;
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, topology_plan_device_range(&plan, &d, 65535, 2));
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, topology_plan_device_range(&plan, &d, 65536, 1));
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, topology_plan_device_range(&plan, &d, 1000, 256));
    d.device_id = 65536;
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, topology_plan_device(&plan, &d));
    d.device_id = 2;
    d.bus = 256;
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, topology_plan_device(&plan, &d));
    d.bus = 0xff;
    d.rows_count = 1;
    d.rows[0] = 256;
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, topology_plan_device(&plan, &d));
    d.rows_count = 0;
    d.topics_count = 2;
    d.topics[0] = 1000;
    d.topics[1] = 1002;
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, topology_plan_device(&plan, &d));
    TEST_ASSERT_EQUAL(1, plan.device_count);
}

static void test_duplicate_unknown_and_reserved_channels_do_not_mutate_candidate(void)
{
    board(1);
    board(2);
    sbb_BoardEntry b = {.unique_id = 1};
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, topology_plan_board(&plan, &b));
    b.unique_id = 0;
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, topology_plan_board(&plan, &b));
    b.unique_id = 3;
    memset(b.name, 'x', sizeof b.name);
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, topology_plan_board(&plan, &b));
    strcpy(b.name, "\xed\xa0\x80");
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, topology_plan_board(&plan, &b));
    sbb_SharedTopic s = {.network = 512, .owner_board = 3, .can_channel = 0};
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, topology_plan_shared(&plan, &s));
    s.owner_board = 1;
    s.can_channel = 990;
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, topology_plan_shared(&plan, &s));
    s.can_channel = 1000;
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, topology_plan_shared(&plan, &s));
    s.can_channel = 0;
    s.subscribers_count = 2;
    s.subscribers[0] = s.subscribers[1] = 2;
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, topology_plan_shared(&plan, &s));
    s.subscribers_count = 1;
    TEST_ASSERT_EQUAL(ERR_OK, topology_plan_shared(&plan, &s));
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, topology_plan_shared(&plan, &s));
    s.network = 513;
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, topology_plan_shared(&plan, &s));
    const uint64_t bad[] = {
        1,
        3,
    };
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, topology_plan_subscribers(&plan, 512, bad, 2));
    TEST_ASSERT_EQUAL_HEX32(2, plan.shared[0].subscribers);
    TEST_ASSERT_EQUAL(1, plan.shared_count);
}

static void test_shared_signal_cannot_claim_another_device_owner(void)
{
    board(1);
    board(2);
    sbb_DeviceEntryMsg d = {
        .device_id = 1, .board = 1, .bus = 0xff, .topics_count = 1, .topics = {512}};
    TEST_ASSERT_EQUAL(ERR_OK, topology_plan_device(&plan, &d));
    d.device_id = 2;
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, topology_plan_device(&plan, &d));
    sbb_SharedTopic s = {.network = 512, .owner_board = 2};
    TEST_ASSERT_EQUAL(ERR_OK, topology_plan_shared(&plan, &s));
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, topology_plan_validate(&plan));
    uint32_t size;
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, topology_plan_encode(&plan, bytes, sizeof bytes, &size));
    TEST_ASSERT_EQUAL(0, size);
}

static void test_decode_rejects_truncation_trailing_bytes_and_invalid_references(void)
{
    fullPlan();
    uint32_t size;
    TEST_ASSERT_EQUAL(ERR_OK, topology_plan_encode(&plan, bytes, sizeof bytes, &size));

    for (unsigned n = 0; n < size; n++)
    {
        TEST_ASSERT_EQUAL(PRG_INTEGRITY, topology_plan_decode(&decoded, bytes, n));
    }
    bytes[8] = 33;
    TEST_ASSERT_EQUAL(PRG_INTEGRITY, topology_plan_decode(&decoded, bytes, size));
    bytes[8] = 32;
    memset(bytes + 12 + 8, 'x', 25);
    TEST_ASSERT_EQUAL(PRG_INTEGRITY, topology_plan_decode(&decoded, bytes, size));
    TEST_ASSERT_EQUAL(ERR_OK, topology_plan_encode(&plan, bytes, sizeof bytes, &size));
    static uint8_t trailing[TOPOLOGY_PLAN_MAX_ENCODED + 1];
    memcpy(trailing, bytes, size);
    trailing[size] = 0;
    TEST_ASSERT_EQUAL(PRG_INTEGRITY, topology_plan_decode(&decoded, trailing, size + 1));
    unsigned deviceOffset = 12 + 33 * 32;
    bytes[deviceOffset + 10] = 32;
    TEST_ASSERT_EQUAL(PRG_INTEGRITY, topology_plan_decode(&decoded, bytes, size));
    bytes[deviceOffset + 10] = 0;
    TEST_ASSERT_EQUAL(ERR_OK, topology_plan_decode(&decoded, bytes, size));
    decoded.board_count = 31;
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, topology_plan_validate(&decoded));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_full_network_roundtrips_with_all_32_subscribers);
    RUN_TEST(test_same_wire_topology_builds_local_and_remote_registry_by_uid);
    RUN_TEST(test_long_device_topic_range_and_narrowing_are_validated);
    RUN_TEST(test_duplicate_unknown_and_reserved_channels_do_not_mutate_candidate);
    RUN_TEST(test_shared_signal_cannot_claim_another_device_owner);
    RUN_TEST(test_decode_rejects_truncation_trailing_bytes_and_invalid_references);
    return UNITY_END();
}
