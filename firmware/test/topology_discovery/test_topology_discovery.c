/** TOP-01: independent peer framing, identity, leases and real Flow paging. */
#include <string.h>
#include "unity.h"
#include "test_support.h"
#include "topology_discovery.h"
#include "../../middleware/topology_discovery/topology_apply.h"
#include "../../middleware/topology_discovery/topology_store.h"
#include "device_registry.h"
#include "diagnostics.h"
#include "internal_bus.h"
#include "flow_channel.h"
#include "message_codec.h"
#include "can_bridge.h"
#include "settings.h"
#include "sim_control.h"
#include "hal_platform_services.h"
#include "error_codes.h"
#include "system_tables.h"
#include "uavcan/node/GetInfo_1_0.h"
static sbb_TopologyDiff diffPages[64];
static unsigned diffCount;
static uint8_t peerFirmware = 2;
static uint8_t peerIsa = 1;
static HalQueue *usb;
static HalQueue *can;
static sbb_Frame tx;
static sbb_Frame rx;
static sbb_Frame decoded;
static uint32_t ids;
static uint32_t wanted;
static uint8_t answered;
static uint8_t wire[16384];
static uint8_t local;
static unsigned used;
static RemoteBoard roster[32];

static void pump(void)
{
    UsbEvent event;

    while (hal_queue_receive(usb, &event, 0) == ERR_OK)
    {
        flow_channel_on_usb(&event);
    }
    topology_discovery_comm_round();
    flow_channel_round();
    used += simUsbTake(wire + used, sizeof wire - used);
    unsigned at = 0;

    while (at < used)
    {
        unsigned end = at;

        while (end < used && wire[end])
        {
            end++;
        }
        if (end == used)
        {
            break;
        }
        uint8_t raw[600];
        uint16_t size;
        TEST_ASSERT_LESS_OR_EQUAL(600, end - at + 1);
        TEST_ASSERT_EQUAL(ERR_OK,
                          message_codec_unframe(wire + at, end - at, raw, sizeof raw, &size));
        TEST_ASSERT_EQUAL(ERR_OK, message_codec_decode(raw, size, &decoded));
        at = end + 1;
        if (decoded.which_body == sbb_Frame_topology_diff_tag && !decoded.request_id)
        {
            TEST_ASSERT_LESS_THAN(64, diffCount);
            diffPages[diffCount++] = decoded.body.topology_diff;
        }
        if (wanted && decoded.request_id == wanted)
        {
            rx = decoded;
            answered = 1;
        }
    }
    memmove(wire, wire + at, used - at);
    used -= at;
}

static void sendOnly(void)
{
    uint8_t raw[600];
    uint8_t bytes[600];
    uint16_t n;
    uint16_t size;
    tx.request_id = wanted = ++ids;
    answered = 0;
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_encode(&tx, raw, sizeof raw, &size));
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_frame(raw, size, bytes, sizeof bytes, &n));
    simUsbInject(bytes, n);
}

static void request(void)
{
    sendOnly();

    for (unsigned i = 0; i < 200 && !answered; i++)
    {
        pump();
    }
    TEST_ASSERT_TRUE(answered);
}

static void hello(void)
{
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_hello_tag;
    tx.body.hello.protocol_version = 1;
    request();
}

static void boot(uint8_t online)
{
    test_reset_all();
    can_bridge_startup_reset();
    diagnostics_init(0);
    internal_bus_init();
    settings_init();
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_create(16, sizeof(UsbEvent), &usb));
    TEST_ASSERT_EQUAL(ERR_OK, flow_channel_init(usb));
    TEST_ASSERT_EQUAL(ERR_OK, topology_discovery_init());
    if (online)
    {
        TEST_ASSERT_EQUAL(ERR_OK, hal_queue_create(32, sizeof(CanFrame), &can));
        TEST_ASSERT_EQUAL(ERR_OK, can_bridge_init(can));
        TEST_ASSERT_EQUAL(ERR_OK, topology_discovery_can_init());
        can_bridge_node_id(&local);
    }
    used = ids = wanted = answered = 0;
    hello();
}

void setUp(void)
{
    peerFirmware = 2;
    peerIsa = 1;
    diffCount = 0;
    boot(1);
}

void tearDown(void)
{
}

static uint16_t crc16(const uint8_t *data, unsigned length)
{
    uint16_t crc = 0xffff;

    for (unsigned i = 0; i < length; i++)
    {
        crc ^= (uint16_t)data[i] << 8;

        for (unsigned b = 0; b < 8; b++)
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
    return crc;
}

static void inject(uint32_t id, const uint8_t *data, unsigned length, uint8_t tid)
{
    uint8_t bytes[604];
    if (length)
    {
        memcpy(bytes, data, length);
    }
    unsigned total = length;
    if (length > 7)
    {
        uint16_t crc = crc16(data, length);
        bytes[total++] = (uint8_t)(crc >> 8);
        bytes[total++] = (uint8_t)crc;
    }
    unsigned at = 0;
    unsigned frame_index = 0;

    do
    {
        CanFrame frame = {.id = id, .timestamp_us = hal_time_us()};
        unsigned n = total - at;
        if (n > 7)
        {
            n = 7;
        }
        if (n)
        {
            memcpy(frame.data, bytes + at, n);
        }
        at += n;
        frame.len = n + 1;
        uint32_t selectedFlags = (tid);
        if (!frame_index)
        {
            selectedFlags |= 0x80;
        }
        if (at == total)
        {
            selectedFlags |= 0x40;
        }
        if (!(frame_index & 1))
        {
            selectedFlags |= 0x20;
        }
        frame.data[n] = (uint8_t)(selectedFlags);
        simCanInject(&frame);
        CanFrame input;

        while (hal_queue_receive(can, &input, 0) == ERR_OK)
        {
            TEST_ASSERT_EQUAL(ERR_OK, can_bridge_on_frame(&input));
        }
        frame_index++;
    } while (at < total);
}

static void heartbeat(uint8_t node, uint32_t uptime, uint8_t tid, uint8_t version)
{
    uint8_t data[7] = {0};

    for (unsigned i = 0; i < 4; i++)
    {
        data[i] = (uint8_t)(uptime >> (8 * i));
    }
    data[6] = version;
    inject((4u << 26) | (3u << 21) | (7509u << 8) | node, data, 7, tid);
}

static uint8_t takeQuery(uint8_t destination, uint8_t *tid)
{
    CanFrame frame;
    uint8_t found = 0;

    while (simCanTake(&frame))
    {
        if ((frame.id & (1u << 25)) && (frame.id & (1u << 24)) && ((frame.id >> 14) & 511) == 430 &&
            ((frame.id >> 7) & 127) == destination)
        {
            *tid = frame.data[frame.len - 1] & 31;
            found = 1;
        }
    }
    return found;
}

static void infoReply(uint8_t node, uint64_t uid, const char *name, uint8_t worst)
{
    uint8_t tid = 0;
    uint8_t found = 0;

    for (unsigned rounds = 0; rounds < 64 && !found; rounds++)
    {
        topology_discovery_round();
        can_bridge_round();
        found = takeQuery(node, &tid);
    }
    TEST_ASSERT_TRUE(found);
    uavcan_node_GetInfo_Response_1_0 info = {0};

    for (unsigned i = 0; i < 8; i++)
    {
        info.unique_id[i] = (uint8_t)(uid >> (8 * i));
    }
    info.protocol_version.major = 1;
    if (worst)
    {
        info.software_version.major = 255;
    }
    else
    {
        info.software_version.major = peerFirmware;
    }
    if (worst)
    {
        info.software_version.minor = 255;
    }
    else
    {
        info.software_version.minor = 3;
    }
    uint64_t isaRevision = peerIsa;
    uint64_t apiRevision = 0;
    uint64_t limitsRevision = 1;
    if (worst)
    {
        isaRevision = 255;
        apiRevision = 255;
        limitsRevision = 65535;
    }
    info.software_vcs_revision_id = (isaRevision << 32) | (apiRevision << 16) | limitsRevision;
    info.name.count = strlen(name);
    memcpy(info.name.elements, name, info.name.count);
    uint8_t data[448];
    size_t size = sizeof data;
    TEST_ASSERT_EQUAL(0, uavcan_node_GetInfo_Response_1_0_serialize_(&info, data, &size));
    inject((5u << 26) | (1u << 25) | (430u << 14) | ((uint32_t)local << 7) | node,
           data,
           (unsigned)size,
           tid);
}

static unsigned snapshot(void)
{
    uint8_t count;
    uint32_t generation;
    TEST_ASSERT_EQUAL(ERR_OK, topology_discovery_snapshot(roster, 32, &count, &generation));
    TEST_ASSERT_NOT_EQUAL(0, generation);
    return count;
}

static void boards(uint32_t id, uint32_t offset, uint32_t count)
{
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_boards_tag;
    tx.body.boards = (sbb_Boards){.snapshot = id, .offset = offset, .count = count};
    request();
}

static void test_three_boards_have_confirmed_versions_and_frozen_flow_rows(void)
{
    heartbeat(1, 1, 0, 9);
    infoReply(1, 0x111111, "board.one", 0);
    heartbeat(2, 1, 0, 10);
    infoReply(2, 0x222222, "board.two", 0);
    TEST_ASSERT_EQUAL(3, snapshot());
    RemoteBoard board;
    TEST_ASSERT_EQUAL(ERR_OK, topology_discovery_find(0x111111, &board));
    TEST_ASSERT_EQUAL_STRING("2.3", board.firmware);
    TEST_ASSERT_EQUAL(1, board.isa_major);
    TEST_ASSERT_EQUAL(1, board.api_level);
    TEST_ASSERT_EQUAL(9, board.topology_version);
    boards(0, 0, 8);
    TEST_ASSERT_EQUAL(sbb_Frame_board_list_tag, rx.which_body);
    TEST_ASSERT_EQUAL(3, rx.body.board_list.boards_count);
    TEST_ASSERT_EQUAL(3, rx.body.board_list.total);
    TEST_ASSERT_TRUE(rx.body.board_list.last);
    TEST_ASSERT_EQUAL(0x111111, rx.body.board_list.boards[1].unique_id);
    TEST_ASSERT_EQUAL(1, rx.body.board_list.boards[1].source_index);
}

static void test_silent_lost_and_recovery_emit_canonical_presence_events(void)
{
    uint8_t subscriber;
    internal_bus_add_subscriber(OWNER_PROTOTHREAD(1), SUBSCRIBER_PROTOTHREAD, NULL, &subscriber);
    internal_bus_subscribe(TOPIC_BOARD_PRESENCE, subscriber, NULL);
    heartbeat(1, 1, 0, 0);
    infoReply(1, 0x112233445566, "board.one", 0);
    Event event;

    while (internal_bus_next_event(subscriber, &event) == ERR_OK)
    {
    }
    simAdvanceUs(1000001);
    topology_discovery_round();
    snapshot();
    TEST_ASSERT_EQUAL(REMOTE_BOARD_SILENT, roster[1].state);
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_next_event(subscriber, &event));
    TEST_ASSERT_EQUAL(1, event.data[0]);
    TEST_ASSERT_EQUAL(REMOTE_BOARD_SILENT, event.data[1]);
    simAdvanceUs(1999999);
    topology_discovery_round();
    snapshot();
    TEST_ASSERT_EQUAL(REMOTE_BOARD_LOST, roster[1].state);
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_next_event(subscriber, &event));
    TEST_ASSERT_EQUAL(8, event.len);
    TEST_ASSERT_EQUAL(REMOTE_BOARD_LOST, event.data[1]);
    const uint8_t uid[] = {
        0x66,
        0x55,
        0x44,
        0x33,
        0x22,
        0x11,
    };
    TEST_ASSERT_EQUAL_MEMORY(uid, event.data + 2, 6);
    heartbeat(1, 4, 1, 0);
    infoReply(1, 0x112233445566, "board.one", 0);
    snapshot();
    TEST_ASSERT_EQUAL(REMOTE_BOARD_PRESENT, roster[1].state);
}

static uint8_t domainTid;

static void proveClockSource(uint8_t source)
{
    uint64_t common;
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_common_time(hal_time_us(), &common));
    uint8_t bytes[8] = {0};

    for (unsigned i = 0; i < 7; i++)
    {
        bytes[i] = (uint8_t)(common >> (8 * i));
    }
    bytes[7] = 1;
    inject((1u << 26) | (3u << 21) | (2000u << 8) | source, bytes, 8, domainTid++ & 31);
}

static uint8_t clockTid;

static void clockReference(void)
{
    if (hal_time_us() < 500001)
    {
        simAdvanceUs(500001 - hal_time_us());
    }
    uint64_t now = hal_time_us();
    uint8_t source;
    if (local == 1)
    {
        source = 2;
    }
    else
    {
        source = 1;
    }
    CanFrame frame = {.id = (3u << 26) | (3u << 21) | (7168u << 8) | source,
                      .len = 8,
                      .timestamp_us = now - 500000};
    frame.data[7] = (uint8_t)(0xe0 | (clockTid++ & 31));
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_on_frame(&frame));
    uint64_t previous = frame.timestamp_us;
    frame.timestamp_us = now;

    for (unsigned i = 0; i < 7; i++)
    {
        frame.data[i] = (uint8_t)(previous >> (8 * i));
    }
    frame.data[7] = (uint8_t)(0xe0 | (clockTid++ & 31));
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_on_frame(&frame));
}

static void test_same_uid_new_node_retains_source_index_and_changes_route_owner(void)
{
    clockTid = 0;
    clockReference();
    heartbeat(1, 1, 0, 0);
    infoReply(1, 0x111111, "board.one", 0);
    RemoteBoard before;
    RemoteBoard after;
    topology_discovery_find(0x111111, &before);
    internal_bus_declare(0x200, TOPIC_KIND_VALUE, TOPIC_FORMAT_INT, 0, OWNER_CAN, 100, 0, NULL);
    internal_bus_set_sharing(0x200, TOPIC_ROLE_RECEIVED, 7);
    internal_bus_set_received(0x200, before.source_index);
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_listen(7, 0x200));
    proveClockSource(1);
    heartbeat(2, 2, 0, 0);
    infoReply(2, 0x111111, "board.one", 0);
    TEST_ASSERT_EQUAL(ERR_OK, topology_discovery_find(0x111111, &after));
    TEST_ASSERT_EQUAL(before.source_index, after.source_index);
    TEST_ASSERT_EQUAL(2, after.node);
    TEST_ASSERT_EQUAL(2, snapshot());
    uint8_t data[7] = {31};
    inject((3u << 26) | (3u << 21) | (1007u << 8) | 1, data, 7, 0);
    uint8_t bytes[8];
    uint8_t length;
    uint64_t time;
    Quality quality;
    internal_bus_read(0x200, bytes, &length, &time, &quality);
    TEST_ASSERT_EQUAL(0, length);
    proveClockSource(2);
    inject((3u << 26) | (3u << 21) | (1007u << 8) | 2, data, 7, 0);
    internal_bus_read(0x200, bytes, &length, &time, &quality);
    TEST_ASSERT_EQUAL(4, length);
    TEST_ASSERT_EQUAL(31, bytes[0]);
}

static void test_node_reuse_with_different_uid_never_rebinds_old_signal(void)
{
    heartbeat(1, 5, 0, 0);
    infoReply(1, 0x111111, "board.one", 0);
    RemoteBoard old;
    topology_discovery_find(0x111111, &old);
    internal_bus_declare(0x200, TOPIC_KIND_VALUE, TOPIC_FORMAT_INT, 0, OWNER_CAN, 100, 0, NULL);
    internal_bus_set_sharing(0x200, TOPIC_ROLE_RECEIVED, 7);
    internal_bus_set_received(0x200, old.source_index);
    can_bridge_listen(7, 0x200);
    simAdvanceUs(3000000);
    topology_discovery_round();
    heartbeat(1, 0, 1, 0);
    infoReply(1, 0x222222, "board.two", 0);
    RemoteBoard replacement;
    TEST_ASSERT_EQUAL(ERR_OK, topology_discovery_find(0x222222, &replacement));
    TEST_ASSERT_NOT_EQUAL(old.source_index, replacement.source_index);
    TEST_ASSERT_EQUAL(DEV_UNKNOWN, topology_discovery_find(0x111111, &replacement));
    uint8_t data[7] = {99};
    inject((3u << 26) | (3u << 21) | (1007u << 8) | 1, data, 7, 0);
    uint8_t bytes[8];
    uint8_t length;
    uint64_t time;
    Quality quality;
    internal_bus_read(0x200, bytes, &length, &time, &quality);
    TEST_ASSERT_EQUAL(0, length);
    TEST_ASSERT_EQUAL(QUALITY_UNREACHABLE, quality);
    TEST_ASSERT_EQUAL(3, snapshot());
}

static void test_worst_roster_pages_fit_and_keep_frozen_generation_during_live_changes(void)
{
    simAdvanceUs(0x7000000000000000ULL);
    const char *name = "abcdefghijklmnopqrstuvwx";
    unsigned populated = 0;

    for (uint8_t node = 1; populated < 31; node++)
    {
        if (node == local)
        {
            continue;
        }
        heartbeat(node, 10, 0, 255);
        infoReply(node, UINT64_MAX - node, name, 1);
        populated++;
    }
    boards(0, 0, 8);
    TEST_ASSERT_EQUAL(sbb_Frame_board_list_tag, rx.which_body);
    TEST_ASSERT_EQUAL(32, rx.body.board_list.total);
    TEST_ASSERT_GREATER_THAN(0, rx.body.board_list.boards_count);
    uint32_t id = rx.body.board_list.snapshot;
    uint32_t generation = rx.body.board_list.generation;
    uint32_t next = rx.body.board_list.next_offset;
    unsigned count = rx.body.board_list.boards_count;
    boards(id, 1, 8);
    TEST_ASSERT_LESS_THAN(
        8, rx.body.board_list.boards_count); /* eight full peer rows exceed one packet */
    simAdvanceUs(1100000);
    topology_discovery_round();

    while (next < 32)
    {
        boards(id, next, 8);
        TEST_ASSERT_EQUAL(sbb_Frame_board_list_tag, rx.which_body);
        TEST_ASSERT_EQUAL(id, rx.body.board_list.snapshot);
        TEST_ASSERT_EQUAL(generation, rx.body.board_list.generation);

        for (unsigned i = 0; i < rx.body.board_list.boards_count; i++)
        {
            TEST_ASSERT_EQUAL(REMOTE_BOARD_PRESENT, rx.body.board_list.boards[i].state);
        }
        count += rx.body.board_list.boards_count;
        TEST_ASSERT_GREATER_THAN(next, rx.body.board_list.next_offset);
        next = rx.body.board_list.next_offset;
    }
    TEST_ASSERT_EQUAL(32, count);
    TEST_ASSERT_TRUE(rx.body.board_list.last);
    boards(id, 32, 8);
    TEST_ASSERT_EQUAL(0, rx.body.board_list.boards_count);
    TEST_ASSERT_TRUE(rx.body.board_list.last);
}

static void test_capacity_and_missing_identity_do_not_claim_signal_ownership(void)
{
    for (uint8_t node = 1; node <= 33; node++)
    {
        if (node != local)
        {
            heartbeat(node, 1, 0, 0);
        }
    }
    TEST_ASSERT_EQUAL(32, snapshot());
    RemoteBoard one;
    uint8_t count = 99;
    uint32_t generation;
    TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY, topology_discovery_snapshot(&one, 1, &count, &generation));
    TEST_ASSERT_EQUAL(99, count);
    TEST_ASSERT_EQUAL(DEV_UNKNOWN, topology_discovery_find(0x111111, &one));
    boards(0, 0, 9);
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, rx.body.result.error);
}

static void test_snapshot_disconnect_and_invalid_offsets_are_rejected(void)
{
    boards(0, 0, 4);
    uint32_t id = rx.body.board_list.snapshot;
    boards(id, 2, 4);
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, rx.body.result.error);
    simUsbConnect(0);
    pump();
    simUsbConnect(1);
    pump();
    hello();
    boards(id, 0, 4);
    TEST_ASSERT_EQUAL(PRG_STATE_NOT_ALLOWED, rx.body.result.error);
    boards(0, 1, 4);
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, rx.body.result.error);
}

static void test_local_inventory_is_available_without_can(void)
{
    boot(0);
    boards(0, 0, 4);
    TEST_ASSERT_EQUAL(sbb_Frame_board_list_tag, rx.which_body);
    TEST_ASSERT_EQUAL(1, rx.body.board_list.boards_count);
    TEST_ASSERT_EQUAL(255, rx.body.board_list.boards[0].node);
    TEST_ASSERT_EQUAL(0, rx.body.board_list.boards[0].source_index);
}

static void test_three_query_attempts_then_cooldown_and_new_presence_retry(void)
{
    heartbeat(1, 1, 0, 0);
    uint8_t tid;
    unsigned requests = 0;

    for (unsigned attempt = 0; attempt < 3; attempt++)
    {
        topology_discovery_round();
        can_bridge_round();
        TEST_ASSERT_TRUE(takeQuery(1, &tid));
        requests++;
        simAdvanceUs(500000);
        can_bridge_round();
        topology_discovery_round();
        if (attempt < 2)
        {
            simAdvanceUs(100000);
        }
    }
    simAdvanceUs(100000);
    topology_discovery_round();
    can_bridge_round();
    TEST_ASSERT_FALSE(takeQuery(1, &tid));
    TEST_ASSERT_EQUAL(3, requests);
    simAdvanceUs(3000000);
    topology_discovery_round();
    heartbeat(1, 5, 1, 0);
    infoReply(1, 0x111111, "board.one", 0);
    RemoteBoard board;
    TEST_ASSERT_EQUAL(ERR_OK, topology_discovery_find(0x111111, &board));
}

static void test_deferred_page_stays_frozen_and_stale_session_page_is_discarded(void)
{
    heartbeat(1, 1, 0, 0);
    infoReply(1, 0x111111, "board.one", 0);
    simUsbSetSendLimit(0);
    sbb_Frame filler = sbb_Frame_init_zero;
    filler.which_body = sbb_Frame_result_tag;

    while (flow_channel_send(CHANNEL_USB, &filler, PRIORITY_REPLY) == ERR_OK)
    {
    }
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_boards_tag;
    sendOnly();

    for (unsigned i = 0; i < 5; i++)
    {
        pump();
    }
    TEST_ASSERT_FALSE(answered);
    simAdvanceUs(1100000);
    topology_discovery_round();

    simUsbSetSendLimit(UINT16_MAX); /* live SILENT, USB lease still valid */
    for (unsigned i = 0; i < 200 && !answered; i++)
    {
        pump();
    }
    TEST_ASSERT_TRUE(answered);
    TEST_ASSERT_EQUAL(sbb_Frame_board_list_tag, rx.which_body);
    TEST_ASSERT_EQUAL(REMOTE_BOARD_PRESENT, rx.body.board_list.boards[1].state);
    uint32_t snapshot = rx.body.board_list.snapshot;
    simUsbConnect(0);
    pump();
    simUsbConnect(1);
    pump();
    hello();
    boards(snapshot, 0, 4);
    TEST_ASSERT_EQUAL(PRG_STATE_NOT_ALLOWED, rx.body.result.error);
}

static void test_reboot_and_return_require_identity_confirmation_then_restore_existing_route(void)
{
    clockTid = 0;
    clockReference();
    heartbeat(1, 10, 0, 0);
    infoReply(1, 0x111111, "board.one", 0);
    RemoteBoard board;
    topology_discovery_find(0x111111, &board);
    internal_bus_declare(0x200, TOPIC_KIND_VALUE, TOPIC_FORMAT_INT, 0, OWNER_CAN, 100, 0, NULL);
    internal_bus_set_sharing(0x200, TOPIC_ROLE_RECEIVED, 7);
    internal_bus_set_received(0x200, board.source_index);
    can_bridge_listen(7, 0x200);
    proveClockSource(1);
    uint8_t data[7] = {31};
    inject((3u << 26) | (3u << 21) | (1007u << 8) | 1, data, 7, 0);
    heartbeat(1, 0, 1, 0);
    can_bridge_round();
    data[0] = 99;
    inject((3u << 26) | (3u << 21) | (1007u << 8) | 1, data, 7, 1);
    uint8_t value[8];
    uint8_t length;
    uint64_t time;
    Quality quality;
    internal_bus_read(0x200, value, &length, &time, &quality);
    TEST_ASSERT_EQUAL(31, value[0]);
    TEST_ASSERT_EQUAL(QUALITY_UNREACHABLE, quality);
    infoReply(1, 0x111111, "board.one", 0);
    proveClockSource(1);
    data[0] = 32;
    inject((3u << 26) | (3u << 21) | (1007u << 8) | 1, data, 7, 2);
    internal_bus_read(0x200, value, &length, &time, &quality);
    TEST_ASSERT_EQUAL(32, value[0]);
    TEST_ASSERT_EQUAL(QUALITY_GOOD, quality);
    simAdvanceUs(3000000);
    topology_discovery_round();
    can_bridge_round();
    heartbeat(1, 4, 2, 0);
    infoReply(1, 0x111111, "board.one", 0);
    clockReference();
    proveClockSource(1);
    data[0] = 33;
    data[5] = 0xb8;
    data[6] = 0x0b;
    inject((3u << 26) | (3u << 21) | (1007u << 8) | 1, data, 7, 3);
    internal_bus_read(0x200, value, &length, &time, &quality);
    TEST_ASSERT_EQUAL(33, value[0]);
    TEST_ASSERT_EQUAL(QUALITY_GOOD, quality);
    RemoteBoard returned;
    TEST_ASSERT_EQUAL(ERR_OK, topology_discovery_find(0x111111, &returned));
    TEST_ASSERT_EQUAL(board.source_index, returned.source_index);
}

static void test_invalid_standard_node_name_never_claims_identity_or_breaks_roster(void)
{
    const char invalid[] = {
        (char)0xff,
        'b',
        'a',
        'd',
        0,
    };
    heartbeat(1, 1, 0, 0);
    infoReply(1, 0x111111, invalid, 0);
    RemoteBoard board;
    TEST_ASSERT_EQUAL(DEV_UNKNOWN, topology_discovery_find(0x111111, &board));
    boards(0, 0, 4);
    TEST_ASSERT_EQUAL(sbb_Frame_board_list_tag, rx.which_body);
    TEST_ASSERT_EQUAL(0, rx.body.board_list.boards[1].unique_id);
    TEST_ASSERT_EQUAL_STRING("", rx.body.board_list.boards[1].name);
}

static void test_replacement_topology_can_retire_only_an_unreferenced_lost_identity(void)
{
    uint64_t uids[31];
    unsigned count = 0;
    uint8_t last_node = 0;

    for (uint8_t node = 1; count < 31; node++)
    {
        if (node == local)
        {
            continue;
        }
        uids[count++] = 0x100000 + node;
        last_node = node;
        heartbeat(node, 10, 0, 1);
        infoReply(node, 0x100000 + node, "old.peer", 0);
    }
    TEST_ASSERT_EQUAL(32, snapshot());
    RemoteBoard retired;
    TEST_ASSERT_EQUAL(ERR_OK, topology_discovery_find(uids[30], &retired));
    uint8_t n;
    TEST_ASSERT_EQUAL(
        ERR_OK,
        internal_bus_declare(0x700, TOPIC_KIND_VALUE, TOPIC_FORMAT_INT, 0, OWNER_CAN, 100, 0, &n));
    internal_bus_set_received(0x700, retired.source_index);
    internal_bus_set_sharing(0x700, TOPIC_ROLE_RECEIVED, 77);
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_listen(77, 0x700));
    Topic old;
    uint32_t epoch;
    uint32_t version;
    internal_bus_sharing_state(0x700, &old, &epoch, &version);
    ReceivedTopic stale = {.program_epoch = epoch,
                           .sharing_version = version,
                           .can_channel = 77,
                           .source_board = retired.source_index};
    simAdvanceUs(3100000);
    topology_discovery_round();
    /* The lifecycle invalidates old routes before publishing expected UIDs. */
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_forget_all());
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_remove_user_topics());
    static TopologyPlan replacement;
    topology_plan_begin(&replacement, 2);
    sbb_BoardEntry board = {.unique_id = roster[0].unique_id};
    TEST_ASSERT_EQUAL(ERR_OK, topology_plan_board(&replacement, &board));

    for (unsigned i = 0; i < 30; i++)
    {
        board.unique_id = uids[i];
        TEST_ASSERT_EQUAL(ERR_OK, topology_plan_board(&replacement, &board));
    }
    board.unique_id = 0x999999;
    TEST_ASSERT_EQUAL(ERR_OK, topology_plan_board(&replacement, &board));
    discovery_publish_topology(&replacement);
    heartbeat(100, 1, 0, 2);
    infoReply(100, 0x999999, "new.peer", 0);
    RemoteBoard fresh;
    TEST_ASSERT_EQUAL(ERR_OK, topology_discovery_find(0x999999, &fresh));
    TEST_ASSERT_EQUAL(retired.source_index, fresh.source_index);
    TEST_ASSERT_EQUAL(DEV_UNKNOWN, topology_discovery_find(uids[30], &retired));
    TEST_ASSERT_EQUAL(32, snapshot());

    for (unsigned i = 0; i < 30; i++)
    {
        uint8_t found = 0;

        for (unsigned r = 0; r < 32; r++)
        {
            if (roster[r].unique_id == uids[i])
            {
                found = 1;
            }
        }
        TEST_ASSERT_TRUE(found);
    }
    TEST_ASSERT_EQUAL(
        ERR_OK,
        internal_bus_declare(0x700, TOPIC_KIND_VALUE, TOPIC_FORMAT_INT, 0, OWNER_CAN, 100, 0, &n));
    internal_bus_set_received(0x700, 0xff);
    internal_bus_set_sharing(0x700, TOPIC_ROLE_RECEIVED, 77);
    uint32_t value = 123;
    TEST_ASSERT_EQUAL(
        PRG_STATE_NOT_ALLOWED,
        internal_bus_publish_received(0x700, &stale, (uint8_t *)&value, 4, 0, QUALITY_GOOD));
    TEST_ASSERT_NOT_EQUAL(last_node, fresh.node);
}

static void saveExpected(const uint64_t *uids, unsigned count, uint32_t version, uint8_t device)
{
    static TopologyPlan plan;
    static uint8_t bytes[TOPOLOGY_PLAN_MAX_ENCODED];
    topology_plan_begin(&plan, version);

    for (unsigned i = 0; i < count; i++)
    {
        sbb_BoardEntry b = {.unique_id = uids[i]};
        TEST_ASSERT_EQUAL(ERR_OK, topology_plan_board(&plan, &b));
    }
    if (device)
    {
        sbb_DeviceEntryMsg d = {.device_id = 12,
                                .class_id = 5,
                                .board = uids[count - 1],
                                .driver_chapter = 0xffff,
                                .bus = 0xff,
                                .address = 0xffff};
        TEST_ASSERT_EQUAL(ERR_OK, topology_plan_device(&plan, &d));
    }
    uint32_t size;
    TEST_ASSERT_EQUAL(ERR_OK, topology_plan_encode(&plan, bytes, sizeof bytes, &size));
    TopologyStoreTicket ticket;
    TEST_ASSERT_EQUAL(ERR_OK, topology_store_prepare(bytes, size, version, &ticket));
    TEST_ASSERT_EQUAL(ERR_OK, topology_store_commit(&ticket));
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_init());
    TEST_ASSERT_EQUAL(ERR_OK, topology_discovery_load_saved());
}

static void drainDiff(void)
{
    for (unsigned i = 0; i < 32; i++)
    {
        pump();
    }
}

static void test_missing_expected_board_is_reported_and_its_device_is_unreachable(void)
{
    snapshot();
    uint64_t expected[] = {
        roster[0].unique_id,
        0x444444,
    };
    saveExpected(expected, 2, 257, 1);
    DeviceState state;
    TEST_ASSERT_EQUAL(ERR_OK, device_registry_status(12, &state));
    TEST_ASSERT_EQUAL(DEVICE_UNREACHABLE, state);
    drainDiff();
    TEST_ASSERT_GREATER_THAN(0, diffCount);
    TEST_ASSERT_TRUE(diffPages[diffCount - 1].last);
    TEST_ASSERT_EQUAL(1, diffPages[0].missing_total);
    TEST_ASSERT_EQUAL_UINT64(0x444444, diffPages[0].missing[0]);
    TEST_ASSERT_EQUAL(257, diffPages[0].version);
    TEST_ASSERT_FALSE(diffPages[0].versions_verified);
    unsigned before = diffCount;
    drainDiff();
    TEST_ASSERT_EQUAL(before, diffCount);
}

/* Independent service framing: reconstruct the 8-byte challenge from CAN frames. */
static uint64_t summaryQuery(uint8_t node, uint8_t *tid)
{
    uint8_t bytes[16] = {0};
    unsigned count = 0;

    for (unsigned round = 0; round < 64 && count < 10; round++)
    {
        topology_discovery_round();
        can_bridge_round();
        CanFrame f;

        while (simCanTake(&f))
        {
            if ((f.id & (1u << 25)) && (f.id & (1u << 24)) && ((f.id >> 14) & 511) == 202 &&
                ((f.id >> 7) & 127) == node)
            {
                if (f.data[f.len - 1] & 0x80)
                {
                    count = 0;
                }
                *tid = f.data[f.len - 1] & 31;
                unsigned n = f.len - 1;
                TEST_ASSERT_LESS_OR_EQUAL(sizeof bytes, count + n);
                memcpy(bytes + count, f.data, n);
                count += n;
            }
        }
    }
    TEST_ASSERT_EQUAL(10, count);
    uint64_t challenge = 0;

    for (unsigned i = 0; i < 8; i++)
    {
        challenge |= (uint64_t)bytes[i] << (8 * i);
    }
    return challenge;
}

static void summaryAnswer(uint8_t node, uint8_t tid, uint64_t challenge, uint64_t uid,
                          uint32_t version, uint8_t valid)
{
    uint8_t bytes[21] = {0};

    for (unsigned i = 0; i < 8; i++)
    {
        bytes[i] = (uint8_t)(challenge >> (8 * i));
        bytes[8 + i] = (uint8_t)(uid >> (8 * i));
    }

    for (unsigned i = 0; i < 4; i++)
    {
        bytes[16 + i] = (uint8_t)(version >> (8 * i));
    }
    bytes[20] = valid;
    inject((5u << 26) | (1u << 25) | (202u << 14) | ((uint32_t)local << 7) | node,
           bytes,
           sizeof bytes,
           tid);
}

static void test_compatibility_and_extra_inventory_are_classified_then_loss_updates_registry(void)
{
    snapshot();
    uint8_t matchingMajor = roster[0].firmware_major;
    uint64_t expected[] = {
        roster[0].unique_id,
        0x111111,
        0x222222,
        0x333333,
    };
    saveExpected(expected, 4, 0x12345678, 1);
    /* Compatibility follows the build tag; the contrasting peer stays distinct. */
    peerFirmware = matchingMajor;
    heartbeat(1, 10, 0, 0x78);
    infoReply(1, 0x111111, "matching.peer", 0);
    uint8_t tid;
    uint64_t challenge = summaryQuery(1, &tid);
    summaryAnswer(1, tid, challenge, 0x111111, 0x12345678, 1);
    if (matchingMajor == 255)
    {
        peerFirmware = 254;
    }
    else
    {
        peerFirmware = (uint8_t)(matchingMajor + 1u);
    }
    heartbeat(2, 10, 0, 0x78);
    infoReply(2, 0x222222, "new.major", 0);
    peerFirmware = matchingMajor;
    peerIsa = 2;
    heartbeat(3, 10, 0, 0x78);
    infoReply(3, 0x333333, "wrong.isa", 0);
    peerIsa = 1;
    heartbeat(4, 10, 0, 0x78);
    infoReply(4, 0x999999, "extra.peer", 0);
    TopologyDifference d;
    TEST_ASSERT_EQUAL(ERR_OK, topology_discovery_compare(&d));
    TEST_ASSERT_EQUAL(0, d.missing_count);
    TEST_ASSERT_EQUAL(2, d.incompatible_count);
    TEST_ASSERT_EQUAL_UINT64(0x222222, d.incompatible[0]);
    TEST_ASSERT_EQUAL_UINT64(0x333333, d.incompatible[1]);
    TEST_ASSERT_EQUAL(1, d.extra_count);
    TEST_ASSERT_EQUAL_UINT64(0x999999, d.extra[0]);
    TEST_ASSERT_FALSE(d.versions_verified); /* equal Heartbeat byte is not full proof */
    drainDiff();
    device_registry_round();
    DeviceState state;
    device_registry_status(12, &state);
    TEST_ASSERT_EQUAL(DEVICE_UNREACHABLE, state);
    simAdvanceUs(3100000);
    topology_discovery_round();
    drainDiff();
    TEST_ASSERT_EQUAL(ERR_OK, topology_discovery_compare(&d));
    TEST_ASSERT_EQUAL(3, d.missing_count);
    TEST_ASSERT_EQUAL(0, d.incompatible_count);
    TEST_ASSERT_EQUAL(0, d.extra_count);
}

static void test_all_missing_and_extra_uids_are_paged_with_frozen_metadata(void)
{
    snapshot();
    uint64_t expected[32];

    for (unsigned i = 0; i < 32; i++)
    {
        expected[i] = UINT64_MAX - i;
    }
    saveExpected(expected, 32, 100, 0);
    peerFirmware = 0;
    unsigned count = 0;

    for (uint8_t node = 1; count < 31; node++)
    {
        if (node == local)
        {
            continue;
        }
        heartbeat(node, 10, 0, 100);
        infoReply(node, UINT64_C(0xe000000000000000) + node, "extra.peer", 0);
        count++;
    }
    drainDiff(); /* first frozen report may precede the last discovery */
    unsigned last = diffCount - 1;
    TEST_ASSERT_TRUE(diffPages[last].last);
    uint32_t id = diffPages[last].snapshot;
    unsigned first = last;

    while (first && diffPages[first - 1].snapshot == id)
    {
        first--;
    }
    unsigned totalUids = 0;
    unsigned next = 0;

    for (unsigned p = first; p <= last; p++)
    {
        const sbb_TopologyDiff *page = &diffPages[p];
        TEST_ASSERT_EQUAL(64, page->total);
        TEST_ASSERT_EQUAL(32, page->missing_total);
        TEST_ASSERT_EQUAL(32, page->extra_total);
        TEST_ASSERT_EQUAL(next, page->offset);
        TEST_ASSERT_EQUAL(diffPages[first].generation, page->generation);
        unsigned n = page->missing_count + page->incompatible_count + page->extra_count;
        TEST_ASSERT_GREATER_THAN(0, n);
        totalUids += n;
        next = page->next_offset;
    }
    TEST_ASSERT_EQUAL(64, totalUids);
    TEST_ASSERT_EQUAL(64, next);
    /* Explicit read requests freeze a separate complete view. */
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_topology_diff_tag;
    request();
    TEST_ASSERT_EQUAL(sbb_Frame_topology_diff_tag, rx.which_body);
    uint32_t frozen = rx.body.topology_diff.snapshot;
    uint32_t generation = rx.body.topology_diff.generation;
    next = rx.body.topology_diff.next_offset;
    simAdvanceUs(3100000);
    topology_discovery_round();

    while (next < 64)
    {
        memset(&tx, 0, sizeof tx);
        tx.which_body = sbb_Frame_topology_diff_tag;
        tx.body.topology_diff.snapshot = frozen;
        tx.body.topology_diff.offset = next;
        request();
        TEST_ASSERT_EQUAL(sbb_Frame_topology_diff_tag, rx.which_body);
        TEST_ASSERT_EQUAL(generation, rx.body.topology_diff.generation);
        TEST_ASSERT_EQUAL(64, rx.body.topology_diff.total);
        TEST_ASSERT_GREATER_THAN(next, rx.body.topology_diff.next_offset);
        next = rx.body.topology_diff.next_offset;
    }
    TEST_ASSERT_TRUE(rx.body.topology_diff.last);
}

static void test_full_version_detects_256_alias_and_challenge_rejects_stale_identity(void)
{
    snapshot();
    uint64_t expected[] = {
        roster[0].unique_id,
        0x111111,
    };
    saveExpected(expected, 2, 257, 0);
    peerFirmware = roster[0].firmware_major;
    heartbeat(1, 10, 0, 1);
    infoReply(1, 0x111111, "matching.peer", 0);
    uint8_t tid;
    uint64_t challenge = summaryQuery(1, &tid);
    summaryAnswer(1, tid, challenge, 0x111111, 1, 1);
    TopologyDifference d;
    TEST_ASSERT_EQUAL(ERR_OK, topology_discovery_compare(&d));
    TEST_ASSERT_EQUAL(1, d.incompatible_count);
    TEST_ASSERT_TRUE(d.versions_verified);
    simAdvanceUs(1000000);
    heartbeat(1, 11, 1, 1);
    challenge = summaryQuery(1, &tid);
    summaryAnswer(1, tid, challenge, 0x111111, 257, 1);
    TEST_ASSERT_EQUAL(ERR_OK, topology_discovery_compare(&d));
    TEST_ASSERT_EQUAL(0, d.incompatible_count);
    TEST_ASSERT_TRUE(d.versions_verified);
    uint64_t resolvedUid = 0;
    uint8_t resolvedNode = 0;
    uint32_t incarnation = 0;
    TEST_ASSERT_EQUAL(
        ERR_OK, topology_discovery_peer(0x111111, 255, &resolvedUid, &resolvedNode, &incarnation));
    TEST_ASSERT_EQUAL_UINT64(0x111111, resolvedUid);
    TEST_ASSERT_EQUAL(1, resolvedNode);
    TEST_ASSERT_NOT_EQUAL(0, incarnation);
    heartbeat(1, 12, 2, 1);
    uint32_t unchanged = 0;
    TEST_ASSERT_EQUAL(ERR_OK,
                      topology_discovery_peer(0, 1, &resolvedUid, &resolvedNode, &unchanged));
    TEST_ASSERT_EQUAL(incarnation, unchanged);
    TEST_ASSERT_EQUAL(
        DEV_UNREACHABLE,
        topology_discovery_peer(0x111111, 2, &resolvedUid, &resolvedNode, &unchanged));
    /* Same UID reboot: old proof cannot authorize its new incarnation. */
    heartbeat(1, 0, 3, 1);
    uint32_t full;
    uint8_t valid;
    TEST_ASSERT_NOT_EQUAL(ERR_OK, topology_discovery_version_proof(0x111111, &full, &valid));
    infoReply(1, 0x111111, "matching.peer", 0);
    uint64_t fresh = summaryQuery(1, &tid);
    TEST_ASSERT_NOT_EQUAL(challenge, fresh);
    summaryAnswer(1, tid, challenge, 0x111111, 257, 1);
    TEST_ASSERT_NOT_EQUAL(ERR_OK, topology_discovery_version_proof(0x111111, &full, &valid));
    TEST_ASSERT_EQUAL(ERR_OK, topology_discovery_compare(&d));
    TEST_ASSERT_EQUAL(1, d.incompatible_count);
    TEST_ASSERT_FALSE(d.versions_verified);
    TEST_ASSERT_EQUAL(
        DEV_UNREACHABLE,
        topology_discovery_peer(0x111111, 255, &resolvedUid, &resolvedNode, &unchanged));
    simAdvanceUs(1000000);
    heartbeat(1, 1, 4, 1);
    fresh = summaryQuery(1, &tid);
    summaryAnswer(1, tid, fresh, 0x111111, 257, 1);
    TEST_ASSERT_EQUAL(
        ERR_OK, topology_discovery_peer(0x111111, 255, &resolvedUid, &resolvedNode, &unchanged));
    TEST_ASSERT_NOT_EQUAL(incarnation, unchanged);
}

static void test_diff_retries_evicted_page_and_partial_output_then_restarts_after_disconnect(void)
{
    snapshot();
    uint64_t expected[32];

    for (unsigned i = 0; i < 32; i++)
    {
        expected[i] = 0x100000 + i;
    }
    saveExpected(expected, 32, 55, 0);
    simUsbSetSendLimit(0);
    pump();
    TEST_ASSERT_EQUAL(0, diffCount);
    sbb_Frame filler = sbb_Frame_init_zero;
    filler.which_body = sbb_Frame_result_tag;
    filler.request_id = 1234;

    while (flow_channel_send(CHANNEL_USB, &filler, PRIORITY_REPLY) == ERR_OK)
    {
    }
    uint32_t dropped;
    flow_channel_dropped(&dropped);
    TEST_ASSERT_GREATER_THAN(0, dropped);

    for (unsigned i = 0; i < 8; i++)
    {
        pump();
    }
    TEST_ASSERT_EQUAL(0, diffCount);
    simUsbSetSendLimit(3);

    for (unsigned i = 0; i < 1000; i++)
    {
        pump();
    }
    TEST_ASSERT_EQUAL(4, diffCount);
    unsigned offset = 0;

    for (unsigned i = 0; i < 4; i++)
    {
        TEST_ASSERT_EQUAL(offset, diffPages[i].offset);
        TEST_ASSERT_EQUAL(33, diffPages[i].total);
        offset = diffPages[i].next_offset;
    }
    TEST_ASSERT_EQUAL(33, offset);
    TEST_ASSERT_TRUE(diffPages[3].last);
    uint32_t old = diffPages[0].snapshot;
    /* New connection must receive a fresh complete comparison, not old cursors. */
    simUsbConnect(0);
    pump();
    simUsbConnect(1);
    pump();
    hello();

    for (unsigned i = 0; i < 1000; i++)
    {
        pump();
    }
    TEST_ASSERT_EQUAL(8, diffCount);
    TEST_ASSERT_NOT_EQUAL(old, diffPages[4].snapshot);
    TEST_ASSERT_EQUAL(0, diffPages[4].offset);
    TEST_ASSERT_TRUE(diffPages[7].last);
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_topology_diff_tag;
    tx.body.topology_diff.snapshot = old;
    request();
    TEST_ASSERT_EQUAL(sbb_Frame_result_tag, rx.which_body);
    TEST_ASSERT_EQUAL(PRG_STATE_NOT_ALLOWED, rx.body.result.error);
}

static void test_summary_responder_uses_committed_full_version_and_echoes_challenge(void)
{
    snapshot();
    uint64_t own = roster[0].unique_id;
    CanFrame stale;

    while (simCanTake(&stale))
    {
    }
    uint8_t peer;
    if (local == 1)
    {
        peer = 2;
    }
    else
    {
        peer = 1;
    }
    uint8_t request[8] = {
        0x12,
        0x34,
        0x56,
        0x78,
        0x91,
        0xab,
        0xcd,
        0xef,
    };

    for (unsigned pass = 0; pass < 2; pass++)
    {
        if (pass)
        {
            saveExpected(&own, 1, 0x12345678, 0);
        }
        inject((5u << 26) | (1u << 25) | (1u << 24) | (202u << 14) | ((uint32_t)local << 7) | peer,
               request,
               8,
               (uint8_t)pass);
        can_bridge_round();
        uint8_t reply[32] = {0};
        unsigned received = 0;
        CanFrame f;

        while (simCanTake(&f))
        {
            if ((f.id & (1u << 25)) && !(f.id & (1u << 24)) && ((f.id >> 14) & 511) == 202)
            {
                TEST_ASSERT_EQUAL(peer, (f.id >> 7) & 127);
                unsigned n = f.len - 1;
                TEST_ASSERT_LESS_OR_EQUAL(sizeof reply, received + n);
                memcpy(reply + received, f.data, n);
                received += n;
            }
        }
        TEST_ASSERT_EQUAL(23, received);
        TEST_ASSERT_EQUAL_MEMORY(request, reply, 8);
        uint64_t uid = 0;
        uint32_t version = 0;

        for (unsigned i = 0; i < 8; i++)
        {
            uid |= (uint64_t)reply[8 + i] << (8 * i);
        }

        for (unsigned i = 0; i < 4; i++)
        {
            version |= (uint32_t)reply[16 + i] << (8 * i);
        }
        TEST_ASSERT_EQUAL_UINT64(own, uid);
        UNITY_INT selectedExpected;
        if (pass)
        {
            selectedExpected = 0x12345678;
        }
        else
        {
            selectedExpected = 0;
        }
        TEST_ASSERT_EQUAL(selectedExpected, version);
        TEST_ASSERT_EQUAL(pass, reply[20]);
        uint16_t crc = crc16(reply, 21);
        TEST_ASSERT_EQUAL(crc >> 8, reply[21]);
        TEST_ASSERT_EQUAL(crc & 255, reply[22]);
    }
}

static void test_management_identity_survives_topology_mismatch_but_not_reboot_or_loss(void)
{
    CanManagementPeer first;
    CanManagementPeer peer;
    heartbeat(1, 10, 0, 0);
    TEST_ASSERT_EQUAL(COM_UNKNOWN_BOARD, can_bridge_management_source(1, &peer));
    infoReply(1, 0x112233, "board.one", 0);
    /* No expected topology at all: management must still configure the board. */
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_management_peer(0x112233, &first));
    simAdvanceUs(1000000);
    heartbeat(1, 11, 1, 123);
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_management_peer(0x112233, &peer));
    TEST_ASSERT_EQUAL(first.lifetime, peer.lifetime);
    heartbeat(1, 0, 2, 123);
    TEST_ASSERT_EQUAL(COM_UNKNOWN_BOARD, can_bridge_management_peer(0x112233, &peer));
    infoReply(1, 0x112233, "board.one", 0);
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_management_peer(0x112233, &peer));
    TEST_ASSERT_NOT_EQUAL(first.lifetime, peer.lifetime);
    first = peer;
    /* No periodic discovery round in between: a late heartbeat cannot resurrect
     * the identity lease. It must cause a new standard GetInfo query. */
    simAdvanceUs(3000000);
    heartbeat(1, 3, 3, 123);
    TEST_ASSERT_EQUAL(COM_UNKNOWN_BOARD, can_bridge_management_peer(0x112233, &peer));
    infoReply(1, 0x112233, "board.one", 0);
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_management_peer(0x112233, &peer));
    TEST_ASSERT_NOT_EQUAL(first.lifetime, peer.lifetime);
    simAdvanceUs(3000000);
    topology_discovery_round();
    TEST_ASSERT_EQUAL(COM_UNKNOWN_BOARD, can_bridge_management_peer(0x112233, &peer));
}

static void test_management_route_allocation_retries_on_confirmed_heartbeat(void)
{
    uint32_t used;
    uint32_t peak;
    simBigMemoryUsage(&used, &peak);
    simSetBigMemoryLimit(used);
    heartbeat(1, 1, 0, 0);
    infoReply(1, 0x112233, "board.one", 0);
    CanManagementPeer peer;
    TEST_ASSERT_EQUAL(COM_UNKNOWN_BOARD, can_bridge_management_peer(0x112233, &peer));
    simSetBigMemoryLimit(0);
    simAdvanceUs(1000000);
    heartbeat(1, 2, 1, 0);
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_management_peer(0x112233, &peer));
}

static void test_quota_callback_updates_confirmed_inventory_without_repeating_generation(void)
{
    heartbeat(1, 1, 0, 9);
    infoReply(1, 0x111111, "board.one", 0);
    topology_discovery_note_quota(0x111111, 300);
    TEST_ASSERT_EQUAL(2, snapshot());
    TEST_ASSERT_EQUAL(300, roster[1].quota_ma);
    uint8_t count;
    uint32_t before;
    uint32_t after;
    TEST_ASSERT_EQUAL(ERR_OK, topology_discovery_snapshot(roster, 32, &count, &before));
    topology_discovery_note_quota(0x111111, 300);
    topology_discovery_note_quota(0x999999, 900);
    TEST_ASSERT_EQUAL(ERR_OK, topology_discovery_snapshot(roster, 32, &count, &after));
    TEST_ASSERT_EQUAL(before, after);
    boards(0, 0, 8);
    TEST_ASSERT_EQUAL(300, rx.body.board_list.boards[1].quota_ma);
    simAdvanceUs(3000000);
    topology_discovery_round();
    topology_discovery_note_quota(0x111111, 900);
    snapshot();
    TEST_ASSERT_EQUAL(REMOTE_BOARD_LOST, roster[1].state);
    TEST_ASSERT_EQUAL(300, roster[1].quota_ma);
}
#if defined(SBB_EXPERIMENT_DISCOVERY_TABLES_PSRAM) && SBB_EXPERIMENT_DISCOVERY_TABLES_PSRAM
#include "../../middleware/topology_discovery/discovery_private.h"

static void test_psram_tables_failed_startup_is_unpublished_and_released(void)
{
    for (unsigned stage = 0; stage < 2; ++stage)
    {
        test_reset_all();
        can_bridge_startup_reset();
        diagnostics_init(0);
        internal_bus_init();
        settings_init();
        TEST_ASSERT_EQUAL(ERR_OK, hal_queue_create(16, sizeof(UsbEvent), &usb));
        TEST_ASSERT_EQUAL(ERR_OK, flow_channel_init(usb));
        uint32_t before;
        uint32_t after;
        simBigMemoryUsage(&before, NULL);
        size_t extraTableBytes = 0;
        if (stage)
        {
            extraTableBytes = sizeof(DiscoveryTables);
        }
        simSetBigMemoryLimit(before + extraTableBytes);
        TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY, topology_discovery_init());
        TEST_ASSERT_NULL(discovery.lock);
        TEST_ASSERT_NULL(discovery.slots);
        TEST_ASSERT_NULL(discovery.view);
        TEST_ASSERT_NULL(discovery.expected);
        uint8_t count = 0;
        uint32_t generation = 0;
        const RemoteBoard *view = NULL;
        TEST_ASSERT_EQUAL(SYS_INVALID_VALUE,
                          topology_discovery_snapshot(roster, 32, &count, &generation));
        TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, topology_discovery_list(&view, &count));
        simBigMemoryUsage(&after, NULL);
        TEST_ASSERT_EQUAL(before, after);
        simSetBigMemoryLimit(0);
        TEST_ASSERT_EQUAL(ERR_OK, topology_discovery_init());
        TEST_ASSERT_EQUAL(ERR_OK, topology_discovery_snapshot(roster, 32, &count, &generation));
        TEST_ASSERT_EQUAL(1, count);
    }
}
#endif
int main(void)
{
    UNITY_BEGIN();
#if defined(SBB_EXPERIMENT_DISCOVERY_TABLES_PSRAM) && SBB_EXPERIMENT_DISCOVERY_TABLES_PSRAM
    RUN_TEST(test_psram_tables_failed_startup_is_unpublished_and_released);
#endif
    RUN_TEST(test_quota_callback_updates_confirmed_inventory_without_repeating_generation);
    RUN_TEST(test_management_route_allocation_retries_on_confirmed_heartbeat);
    RUN_TEST(test_management_identity_survives_topology_mismatch_but_not_reboot_or_loss);
    RUN_TEST(test_summary_responder_uses_committed_full_version_and_echoes_challenge);
    RUN_TEST(test_diff_retries_evicted_page_and_partial_output_then_restarts_after_disconnect);
    RUN_TEST(test_full_version_detects_256_alias_and_challenge_rejects_stale_identity);
    RUN_TEST(test_missing_expected_board_is_reported_and_its_device_is_unreachable);
    RUN_TEST(test_compatibility_and_extra_inventory_are_classified_then_loss_updates_registry);
    RUN_TEST(test_all_missing_and_extra_uids_are_paged_with_frozen_metadata);
    RUN_TEST(test_replacement_topology_can_retire_only_an_unreferenced_lost_identity);
    RUN_TEST(test_invalid_standard_node_name_never_claims_identity_or_breaks_roster);
    RUN_TEST(test_reboot_and_return_require_identity_confirmation_then_restore_existing_route);
    RUN_TEST(test_three_query_attempts_then_cooldown_and_new_presence_retry);
    RUN_TEST(test_deferred_page_stays_frozen_and_stale_session_page_is_discarded);
    RUN_TEST(test_three_boards_have_confirmed_versions_and_frozen_flow_rows);
    RUN_TEST(test_silent_lost_and_recovery_emit_canonical_presence_events);
    RUN_TEST(test_same_uid_new_node_retains_source_index_and_changes_route_owner);
    RUN_TEST(test_node_reuse_with_different_uid_never_rebinds_old_signal);
    RUN_TEST(test_worst_roster_pages_fit_and_keep_frozen_generation_during_live_changes);
    RUN_TEST(test_capacity_and_missing_identity_do_not_claim_signal_ownership);
    RUN_TEST(test_snapshot_disconnect_and_invalid_offsets_are_rejected);
    RUN_TEST(test_local_inventory_is_available_without_can);
    return UNITY_END();
}
