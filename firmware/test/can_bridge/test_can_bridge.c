/** CAN-01: independent peer framing, CRC, persistence, backpressure and identity. */
#include <string.h>
#include "unity.h"
#include "test_support.h"
#include "can_bridge.h"
#include "diagnostics.h"
#include "internal_bus.h"
#include "settings.h"
#include "hal_platform_services.h"
#include "hal_system.h"
#include "hal_storage.h"
#include "sim_control.h"
#include "system_tables.h"
#include "error_codes.h"
#include "crc32.h"
#include "uavcan/node/Heartbeat_1_0.h"
#include "uavcan/node/GetInfo_1_0.h"
#include "spaghetti/Value_1_0.h"
#include "spaghetti/Event_1_0.h"
#include "spaghetti/Tunnel_1_0.h"
static HalQueue *queue;
static uint8_t node;
static unsigned calls;
static uint8_t received[602];
static uint8_t receivedNode;
static uint8_t receivedTid;
static uint16_t receivedLen;

static void callback(uint8_t source, const uint8_t *data, uint16_t size, uint8_t tid)
{
    calls++;
    receivedNode = source;
    receivedTid = tid;
    receivedLen = size;
    if (data && size)
    {
        memcpy(received, data, size);
    }
}

static void drain(void)
{
    CanFrame frame;

    while (simCanTake(&frame))
    {
    }
}

static void roundRx(void)
{
    CanFrame frame;

    while (hal_queue_receive(queue, &frame, 0) == ERR_OK)
    {
        TEST_ASSERT_EQUAL(ERR_OK, can_bridge_on_frame(&frame));
    }
}

static uint16_t crc16(const uint8_t *data, unsigned size)
{
    uint16_t crc = 0xffff;

    for (unsigned i = 0; i < size; i++)
    {
        crc ^= (uint16_t)data[i] << 8;

        for (unsigned n = 0; n < 8; n++)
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

static uint32_t message_id(unsigned source, unsigned subject, unsigned priority)
{
    return (priority << 26) | (3u << 21) | (subject << 8) | source;
}

static uint32_t service_id(unsigned source, unsigned destination, unsigned service,
                           unsigned request)
{
    return (5u << 26) | (1u << 25) | (request << 24) | (service << 14) | (destination << 7) |
           source;
}

/* Wire peer encoder is independent of libcanard. Initial toggle is one. */
static void inject(uint32_t id, const uint8_t *data, unsigned size, unsigned tid, uint8_t corrupt)
{
    uint8_t bytes[604];
    unsigned length = size;
    if (size)
    {
        memcpy(bytes, data, size);
    }
    if (size > 7)
    {
        uint16_t crc = crc16(data, size);
        bytes[length++] = (uint8_t)(crc >> 8);
        bytes[length++] = (uint8_t)crc;
        if (corrupt)
        {
            bytes[length - 1] ^= 1;
        }
    }
    unsigned at = 0;
    unsigned index = 0;

    do
    {
        CanFrame frame = {.id = id, .timestamp_us = hal_time_us()};
        unsigned n = length - at;
        if (n > 7)
        {
            n = 7;
        }
        if (n)
        {
            memcpy(frame.data, bytes + at, n);
        }
        at += n;
        uint32_t selectedFlags = (tid);
        if (!index)
        {
            selectedFlags |= 0x80;
        }
        if (at == length)
        {
            selectedFlags |= 0x40;
        }
        if (!(index & 1))
        {
            selectedFlags |= 0x20;
        }
        frame.data[n] = (uint8_t)(selectedFlags);
        frame.len = n + 1;
        simCanInject(&frame);
        roundRx();
        index++;
    } while (at < length);
}

/* These signal/transport cases assume a common time base. Establish it by
 * actual independently encoded standard7168 packets, not by poking clock state. */
static uint8_t clockTid;

static void syncClock(void)
{
    if (!hal_time_us())
    {
        simAdvanceUs(1);
    }
    uint64_t previous = hal_time_us();
    uint8_t bytes[7] = {0};
    uint8_t source;
    if (node == 1)
    {
        source = 2;
    }
    else
    {
        source = 1;
    }
    inject(message_id(source, 7168, 3), bytes, 7, clockTid++ & 31, 0);
    simAdvanceUs(500000);

    for (unsigned i = 0; i < 7; i++)
    {
        bytes[i] = (uint8_t)(previous >> (8 * i));
    }
    inject(message_id(source, 7168, 3), bytes, 7, clockTid++ & 31, 0);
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
    inject(message_id(source, 2000, 1), bytes, 8, domainTid++ & 31, 0);
}

static void warmSender(void)
{
    if (hal_time_us() < 3200000)
    {
        simAdvanceUs(3200000 - hal_time_us());
    }
    syncClock();
    can_bridge_round();
    CanFrame frame;

    while (simCanTake(&frame))
    {
    }
}

static unsigned takeTransfer(uint32_t mask, uint32_t expected, uint8_t *data, unsigned capacity,
                             unsigned *tid)
{
    CanFrame frame;
    unsigned count = 0;
    unsigned index = 0;
    uint8_t firstTid = 0;
    uint8_t wire[604];

    for (unsigned rounds = 0; rounds < 32; rounds++)
    {
        can_bridge_round();

        while (simCanTake(&frame))
        {
            if ((frame.id & mask) != expected)
            {
                continue;
            }
            TEST_ASSERT_GREATER_THAN(0, frame.len);
            uint8_t tail = frame.data[frame.len - 1];
            if (!index)
            {
                TEST_ASSERT_TRUE(tail & 0x80);
                firstTid = tail & 31;
            }
            else
            {
                TEST_ASSERT_FALSE(tail & 0x80);
                TEST_ASSERT_EQUAL(firstTid, tail & 31);
            }
            TEST_ASSERT_EQUAL(!(index & 1), (tail >> 5) & 1);
            TEST_ASSERT_LESS_OR_EQUAL(sizeof wire, count + frame.len - 1);
            memcpy(wire + count, frame.data, frame.len - 1);
            count += frame.len - 1;
            index++;
            if (tail & 0x40)
            {
                if (index > 1)
                {
                    TEST_ASSERT_EQUAL(0, crc16(wire, count));
                    count -= 2;
                }
                TEST_ASSERT_LESS_OR_EQUAL(capacity, count);
                if (count)
                {
                    memcpy(data, wire, count);
                }
                *tid = firstTid;
                return count;
            }
        }
    }
    TEST_FAIL_MESSAGE("No complete matching transfer");
    return 0;
}

void setUp(void)
{
    test_reset_all();
    diagnostics_init(0);
    internal_bus_init();
    settings_init();
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_create(32, sizeof(CanFrame), &queue));
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_init(queue));
    can_bridge_node_id(&node);
    domainTid = 0;
    clockTid = 0;
    syncClock();
    calls = receivedLen = 0;
    memset(received, 0, sizeof received);
}

void tearDown(void)
{
}

static void test_crc_identity_is_saved_and_reused(void)
{
    uint64_t unique;
    hal_unique_id(&unique);
    uint8_t bytes[8];

    for (unsigned i = 0; i < 8; i++)
    {
        bytes[i] = (uint8_t)(unique >> (8 * i));
    }
    TEST_ASSERT_EQUAL(1 + crc32_update(0, bytes, 8) % 120, node);
    uint16_t size;
    uint8_t saved;
    TEST_ASSERT_EQUAL(ERR_OK, hal_kv_get(SETTING_CAN_NODE_ID, &saved, 1, &size));
    TEST_ASSERT_EQUAL(node, saved);
    saved = 125;
    TEST_ASSERT_EQUAL(ERR_OK, settings_write(SETTING_CAN_NODE_ID, &saved, 1, LOG_SOURCE_SYSTEM));
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_init(queue));
    can_bridge_node_id(&node);
    TEST_ASSERT_EQUAL(125, node);
}

static void test_standard_heartbeat_each_second_with_status_snapshot(void)
{
    uint8_t data[600];
    unsigned tid;
    can_bridge_status(1, 2, 0x1234);
    unsigned size = takeTransfer(0x1fffffff, message_id(node, 7509, 4), data, sizeof data, &tid);
    TEST_ASSERT_EQUAL(7, size);
    TEST_ASSERT_EQUAL(0, tid);
    uavcan_node_Heartbeat_1_0 heartbeat;
    size_t n = size;
    TEST_ASSERT_EQUAL(0, uavcan_node_Heartbeat_1_0_deserialize_(&heartbeat, data, &n));
    TEST_ASSERT_EQUAL(1, heartbeat.health.value);
    TEST_ASSERT_EQUAL(2, heartbeat.mode.value);
    TEST_ASSERT_EQUAL(0x34, heartbeat.vendor_specific_status_code);
    uint64_t previous = hal_time_us();
    uint64_t sent = 0;
    CanFrame frame;

    for (unsigned elapsed = 0; elapsed < 1000000 && !sent; elapsed += 1000)
    {
        simAdvanceUs(1000);
        can_bridge_round();

        while (simCanTake(&frame))
        {
            if (frame.id == message_id(node, 7509, 4))
            {
                TEST_ASSERT_EQUAL(8, frame.len);
                memcpy(data, frame.data, 7);
                tid = frame.data[7] & 31;
                sent = hal_time_us();
            }
        }
    }
    TEST_ASSERT_GREATER_OR_EQUAL_UINT64(901000, sent - previous);
    TEST_ASSERT_LESS_OR_EQUAL_UINT64(1000000, sent - previous);
    TEST_ASSERT_EQUAL(1, tid);
    n = size;
    uavcan_node_Heartbeat_1_0_deserialize_(&heartbeat, data, &n);
    TEST_ASSERT_EQUAL(1, heartbeat.uptime);
}

static void test_getinfo_is_standard_multiframe_and_unique_id_stable(void)
{
    uint8_t selectedRemote;
    if (node == 1)
    {
        selectedRemote = 2;
    }
    else
    {
        selectedRemote = 1;
    }
    const uint8_t remote = selectedRemote;
    inject(service_id(remote, node, 430, 1), NULL, 0, 9, 0);
    uint8_t data[600];
    unsigned tid;
    unsigned size =
        takeTransfer(0x1fffffff, service_id(node, remote, 430, 0), data, sizeof data, &tid);
    TEST_ASSERT_EQUAL(9, tid);
    uavcan_node_GetInfo_Response_1_0 info;
    size_t n = size;
    TEST_ASSERT_EQUAL(0, uavcan_node_GetInfo_Response_1_0_deserialize_(&info, data, &n));
    uint64_t unique;
    hal_unique_id(&unique);

    for (unsigned i = 0; i < 8; i++)
    {
        TEST_ASSERT_EQUAL((uint8_t)(unique >> (8 * i)), info.unique_id[i]);
    }
    TEST_ASSERT_EQUAL(1, info.protocol_version.major);
    TEST_ASSERT_GREATER_THAN(0, info.name.count);
    TEST_ASSERT_EQUAL_STRING_LEN("it.spaghettilab.backbone", info.name.elements, info.name.count);
}

static void test_receive_reassembles_and_rejects_bad_crc_duplicates_and_other_node(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_subscribe(1234, 100, callback));
    uint8_t data[100];

    for (unsigned i = 0; i < 100; i++)
    {
        data[i] = i;
    }
    uint8_t selectedRemote2;
    if (node == 1)
    {
        selectedRemote2 = 2;
    }
    else
    {
        selectedRemote2 = 1;
    }
    const uint8_t remote = selectedRemote2;
    inject(message_id(remote, 1234, 4), data, 100, 0, 1);
    TEST_ASSERT_EQUAL(0, calls);
    inject(message_id(remote, 1234, 4), data, 100, 1, 0);
    TEST_ASSERT_EQUAL(1, calls);
    TEST_ASSERT_EQUAL(100, receivedLen);
    TEST_ASSERT_EQUAL_MEMORY(data, received, 100);
    inject(message_id(remote, 1234, 4), data, 100, 1, 0);
    TEST_ASSERT_EQUAL(1, calls);
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_serve(201, 100, callback));
    unsigned selectedDestination;
    if (node == 125)
    {
        selectedDestination = 124;
    }
    else
    {
        selectedDestination = node + 1;
    }
    inject(service_id(remote, selectedDestination, 201, 1), data, 8, 2, 0);
    TEST_ASSERT_EQUAL(1, calls);
    inject(service_id(remote, node, 201, 1), data, 8, 2, 0);
    TEST_ASSERT_EQUAL(2, calls);
    TEST_ASSERT_EQUAL(2, receivedTid);
}

static void test_request_reply_timeout_and_callback_can_publish(void)
{
    simAdvanceUs(2101000);
    uint8_t selectedRemote3;
    if (node == 1)
    {
        selectedRemote3 = 2;
    }
    else
    {
        selectedRemote3 = 1;
    }
    const uint8_t remote = selectedRemote3;
    uint8_t data[] = {
        1,
        2,
        3,
    };
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_request(remote, 201, 2, data, 3, 100, callback));
    TEST_ASSERT_EQUAL(HAL_BUSY, can_bridge_request(remote, 201, 2, data, 3, 100, callback));
    uint8_t wire[600];
    unsigned tid;
    TEST_ASSERT_EQUAL(3,
                      takeTransfer((1u << 25) | (1u << 24) | (511u << 14) | (127u << 7) | 127u,
                                   service_id(node, remote, 201, 1) & 0x03ffffff,
                                   wire,
                                   sizeof wire,
                                   &tid));
    inject(service_id(remote, node, 201, 0), data, 3, (tid + 1) & 31, 0);
    TEST_ASSERT_EQUAL(0, calls);
    inject(service_id(remote, node, 201, 0), data, 3, tid, 0);
    TEST_ASSERT_EQUAL(1, calls);
    TEST_ASSERT_EQUAL_MEMORY(data, received, 3);
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_request(remote, 201, 2, data, 3, 100, callback));
    simAdvanceUs(100000);
    can_bridge_round();
    TEST_ASSERT_EQUAL(2, calls);
    TEST_ASSERT_EQUAL(0, receivedLen);
    inject(service_id(remote, node, 201, 0), data, 3, (tid + 1) & 31, 0);
    TEST_ASSERT_EQUAL(2, calls);
}

static uint8_t timeoutScanNodes[8];

static void timeoutScanReentrant(uint8_t source, const uint8_t *data, uint16_t size, uint8_t tid)
{
    (void)tid;
    TEST_ASSERT_EQUAL(timeoutScanNodes[0], source);
    TEST_ASSERT_NULL(data);
    TEST_ASSERT_EQUAL(0, size);
    calls++;
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_cancel_request(timeoutScanNodes[1], 301));
    /* Fill the just-freed slot, then reuse the cancelled later slot. Neither
     * new request may inherit the old timeout or be called under BridgeLock. */
    TEST_ASSERT_EQUAL(ERR_OK,
                      can_bridge_request(timeoutScanNodes[0], 320, 2, NULL, 0, 100, callback));
    TEST_ASSERT_EQUAL(ERR_OK,
                      can_bridge_request(timeoutScanNodes[1], 321, 2, NULL, 0, 100, callback));
}

static void test_timeout_scan_revalidates_later_slot_after_reentrant_cancel_and_reuse(void)
{
    for (unsigned i = 0; i < 8; i++)
    {
        timeoutScanNodes[i] = (uint8_t)(1 + (node + i) % 125);
        CanHandler selectedHandler;
        if (i == 0)
        {
            selectedHandler = timeoutScanReentrant;
        }
        else
        {
            selectedHandler = callback;
        }
        TEST_ASSERT_EQUAL(
            ERR_OK,
            can_bridge_request(
                timeoutScanNodes[i], (uint16_t)(300 + i), 2, NULL, 0, 100, selectedHandler));
    }
    simAdvanceUs(100000);
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_round());
    TEST_ASSERT_EQUAL(7, calls); /* Cancelled old slot is not delivered as a timeout. */
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_cancel_request(timeoutScanNodes[0], 320));
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_cancel_request(timeoutScanNodes[1], 321));
    TEST_ASSERT_EQUAL(HAL_UNKNOWN_ID, can_bridge_cancel_request(timeoutScanNodes[1], 301));
    inject(service_id(timeoutScanNodes[1], node, 301, 0), NULL, 0, 0, 0);
    TEST_ASSERT_EQUAL(7, calls);
}

static void test_full_hal_queue_retries_without_dropping_queued_transfer(void)
{
    drain();
    uint8_t data[] = {
        1,
        2,
        3,
    };
    unsigned filled = 0;

    while (hal_can_send(1, data, 3) == ERR_OK)
    {
        filled++;
    }
    TEST_ASSERT_GREATER_THAN(0, filled);
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_publish(1234, 2, data, 3));
    can_bridge_round();
    drain();
    uint8_t wire[600];
    unsigned tid;
    TEST_ASSERT_EQUAL(3,
                      takeTransfer(0x1fffffff, message_id(node, 1234, 2), wire, sizeof wire, &tid));
    TEST_ASSERT_EQUAL_MEMORY(data, wire, 3);
}

static void test_max_payload_and_priority(void)
{
    uint8_t data[600];
    memset(data, 0x55, sizeof data);
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_publish(1234, 5, data, sizeof data));
    uint8_t urgent = 0xaa;
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_publish(1235, 1, &urgent, 1));
    can_bridge_round();
    CanFrame frame;
    TEST_ASSERT_TRUE(simCanTake(&frame));
    TEST_ASSERT_EQUAL(message_id(node, 1235, 1), frame.id);
    uint8_t decoded[600];
    unsigned tid;
    TEST_ASSERT_EQUAL(
        600, takeTransfer(0x1fffffff, message_id(node, 1234, 5), decoded, sizeof decoded, &tid));
    TEST_ASSERT_EQUAL_MEMORY(data, decoded, 600);
}

static void injectPresence(uint8_t source, uint8_t tid)
{
    uavcan_node_Heartbeat_1_0 heartbeat = {0};
    uint8_t data[7];
    size_t size = sizeof data;
    TEST_ASSERT_EQUAL(0, uavcan_node_Heartbeat_1_0_serialize_(&heartbeat, data, &size));
    inject(message_id(source, 7509, 4), data, (unsigned)size, tid, 0);
}

static void test_unanswered_collision_probes_use_three_bounded_spaced_attempts(void)
{
    drain();
    uint64_t start = hal_time_us();
    uint64_t sent[3] = {0};
    unsigned count = 0;
    injectPresence(node, 0);

    for (unsigned elapsed = 0; elapsed <= 2000000; elapsed += 1000)
    {
        can_bridge_round();
        CanFrame frame;

        while (simCanTake(&frame))
        {
            if ((frame.id & (1u << 25)) && (frame.id & (1u << 24)) &&
                ((frame.id >> 14) & 511) == 430 && (frame.id & 127) != node)
            {
                TEST_ASSERT_LESS_THAN(3, count);
                sent[count++] = hal_time_us();
            }
        }
        simAdvanceUs(1000);
    }
    TEST_ASSERT_EQUAL(3, count);
    TEST_ASSERT_NOT_EQUAL(sent[1] - sent[0], sent[2] - sent[1]);
    TEST_ASSERT_GREATER_OR_EQUAL_UINT64(1000, sent[0] - start);
    TEST_ASSERT_LESS_OR_EQUAL_UINT64(100000, sent[0] - start);

    for (unsigned i = 1; i < 3; i++)
    {
        TEST_ASSERT_GREATER_OR_EQUAL_UINT64(501000, sent[i] - sent[i - 1]);
        TEST_ASSERT_LESS_OR_EQUAL_UINT64(600000, sent[i] - sent[i - 1]);
    }
    uint8_t actual;
    uint8_t saved;
    uint16_t size;
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_node_id(&actual));
    TEST_ASSERT_EQUAL(node, actual);
    TEST_ASSERT_EQUAL(ERR_OK, settings_read(SETTING_CAN_NODE_ID, &saved, 1, &size));
    TEST_ASSERT_EQUAL(node, saved);
}

static void test_old_probe_response_before_first_attempt_cannot_change_identity(void)
{
    drain();
    uint8_t old = node;
    uint8_t next;
    if (node == 125)
    {
        next = 1;
    }
    else
    {
        next = node + 1;
    }
    injectPresence(old, 0);
    uavcan_node_GetInfo_Response_1_0 info = {0};
    info.unique_id[15] = 1;
    info.name.count = 1;
    info.name.elements[0] = 'x';
    uint8_t bytes[600];
    size_t size = sizeof bytes;
    TEST_ASSERT_EQUAL(0, uavcan_node_GetInfo_Response_1_0_serialize_(&info, bytes, &size));
    inject(service_id(old, next, 430, 0), bytes, (unsigned)size, 0, 0);
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_node_id(&node));
    TEST_ASSERT_EQUAL(old, node);
    simAdvanceUs(100000);
    unsigned tid;
    TEST_ASSERT_EQUAL(
        0, takeTransfer(0x1fffffff, service_id(next, old, 430, 1), bytes, sizeof bytes, &tid));
    TEST_ASSERT_EQUAL(1, tid);
}

static void test_collision_checks_uid_chooses_next_free_and_persists_only_on_comm(void)
{
    const uint8_t old = node;
    uint8_t occupied;
    if (node == 125)
    {
        occupied = 1;
    }
    else
    {
        occupied = node + 1;
    }
    injectPresence(old, 0);
    injectPresence(occupied, 0);
    simAdvanceUs(100000);
    uint8_t next;
    if (occupied == 125)
    {
        next = 1;
    }
    else
    {
        next = occupied + 1;
    }
    uint8_t bytes[600];
    unsigned tid;
    TEST_ASSERT_EQUAL(
        0, takeTransfer(0x1fffffff, service_id(next, old, 430, 1), bytes, sizeof bytes, &tid));
    can_bridge_node_id(&node);
    TEST_ASSERT_EQUAL(old, node); /* heartbeat alone has no UID. */
    uavcan_node_GetInfo_Response_1_0 info = {0};
    info.unique_id[15] = 1;
    info.name.count = 1;
    info.name.elements[0] = 'x';
    size_t size = sizeof bytes;
    uavcan_node_GetInfo_Response_1_0_serialize_(&info, bytes, &size);
    inject(service_id(old, next, 430, 0), bytes, (unsigned)size, tid, 0);
    can_bridge_node_id(&node);
    TEST_ASSERT_EQUAL(next, node);
    uint16_t n;
    uint8_t saved;
    settings_read(SETTING_CAN_NODE_ID, &saved, 1, &n);
    TEST_ASSERT_EQUAL(old, saved);
    simStorageFailNext(0, 0, 1);
    TEST_ASSERT_NOT_EQUAL(ERR_OK, can_bridge_comm_round());
    settings_read(SETTING_CAN_NODE_ID, &saved, 1, &n);
    TEST_ASSERT_EQUAL(old, saved);
    simAdvanceUs(1000000);
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_comm_round());
    settings_read(SETTING_CAN_NODE_ID, &saved, 1, &n);
    TEST_ASSERT_EQUAL(next, saved);
}

static void test_equal_uid_loopback_does_not_change_identity_and_peers_are_observed(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_subscribe(7509, 12, callback));
    uint8_t old = node;
    injectPresence(old, 0);
    TEST_ASSERT_EQUAL(1, calls);
    simAdvanceUs(100000);
    uint8_t next;
    if (old == 125)
    {
        next = 1;
    }
    else
    {
        next = old + 1;
    }
    uint8_t data[600];
    unsigned tid;
    TEST_ASSERT_EQUAL(
        0, takeTransfer(0x1fffffff, service_id(next, old, 430, 1), data, sizeof data, &tid));
    uavcan_node_GetInfo_Response_1_0 info = {0};
    uint64_t unique;
    hal_unique_id(&unique);

    for (unsigned i = 0; i < 8; i++)
    {
        info.unique_id[i] = (uint8_t)(unique >> (8 * i));
    }
    info.name.count = 1;
    info.name.elements[0] = 'x';
    size_t size = sizeof data;
    uavcan_node_GetInfo_Response_1_0_serialize_(&info, data, &size);
    inject(service_id(old, next, 430, 0), data, (unsigned)size, tid, 0);
    can_bridge_node_id(&node);
    TEST_ASSERT_EQUAL(old, node);
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_comm_round());
}

static void replyReentrant(uint8_t source, const uint8_t *data, uint16_t size, uint8_t tid)
{
    callback(source, data, size, tid);
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_respond(source, 201, tid, data, size));
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_publish(1234, 4, data, size));
}

static void test_reentrant_server_preserves_request_priority_and_hot_settings_change(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_serve(201, 100, replyReentrant));
    uint8_t remote;
    if (node == 1)
    {
        remote = 2;
    }
    else
    {
        remote = 1;
    }
    uint8_t data = 7;
    uint32_t id = (service_id(remote, node, 201, 1) & 0x03ffffff) | (2u << 26);
    inject(id, &data, 1, 7, 0);
    TEST_ASSERT_EQUAL(1, calls);
    uint8_t wire[600];
    unsigned tid;
    TEST_ASSERT_EQUAL(1,
                      takeTransfer(0x1fffffff,
                                   (service_id(node, remote, 201, 0) & 0x03ffffff) | (2u << 26),
                                   wire,
                                   sizeof wire,
                                   &tid));
    TEST_ASSERT_EQUAL(7, tid);
    TEST_ASSERT_EQUAL(7, wire[0]);
    uint8_t chosen;
    if (node == 125)
    {
        chosen = 1;
    }
    else
    {
        chosen = node + 1;
    }
    TEST_ASSERT_EQUAL(ERR_OK, settings_write(SETTING_CAN_NODE_ID, &chosen, 1, OWNER_FLOW));
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_comm_round());
    can_bridge_node_id(&node);
    TEST_ASSERT_EQUAL(chosen, node);
    chosen = 255;
    settings_write(SETTING_CAN_NODE_ID, &chosen, 1, OWNER_FLOW);
    can_bridge_comm_round();
    can_bridge_comm_round();
    uint16_t n;
    settings_read(SETTING_CAN_NODE_ID, &chosen, 1, &n);
    can_bridge_node_id(&node);
    TEST_ASSERT_EQUAL(node, chosen);
    TEST_ASSERT_NOT_EQUAL(255, chosen);
}

static void test_custom_dsdl_wire_sizes_and_heap_exhaustion_recover(void)
{
    spaghetti_Value_1_0 value = {.value = 0x12345678, .quality = 2, .time_ms = 0xabcd};
    uint8_t wire[602];
    size_t size = sizeof wire;
    TEST_ASSERT_EQUAL(0, spaghetti_Value_1_0_serialize_(&value, wire, &size));
    TEST_ASSERT_EQUAL(7, size);
    const uint8_t expected[] = {
        0x78,
        0x56,
        0x34,
        0x12,
        2,
        0xcd,
        0xab,
    };
    TEST_ASSERT_EQUAL_MEMORY(expected, wire, 7);
    spaghetti_Event_1_0 event = {.data = {.count = 8}, .time_ms = 0xabcd};
    size = sizeof wire;
    TEST_ASSERT_EQUAL(0, spaghetti_Event_1_0_serialize_(&event, wire, &size));
    TEST_ASSERT_EQUAL(11, size);
    TEST_ASSERT_EQUAL(8, wire[0]);
    spaghetti_Tunnel_Request_1_0 tunnel = {.data = {.count = 600}};
    memset(tunnel.data.elements, 0x55, 600);
    size = sizeof wire;
    TEST_ASSERT_EQUAL(0, spaghetti_Tunnel_Request_1_0_serialize_(&tunnel, wire, &size));
    TEST_ASSERT_EQUAL(602, size);
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_publish(1234, 5, wire, (uint16_t)size));
    TEST_ASSERT_EQUAL(CAN_QUEUE_FULL, can_bridge_publish(1234, 5, wire, (uint16_t)size));
    uint8_t data[602];
    unsigned tid;
    TEST_ASSERT_EQUAL(602,
                      takeTransfer(0x1fffffff, message_id(node, 1234, 5), data, sizeof data, &tid));
    TEST_ASSERT_EQUAL_MEMORY(wire, data, 602);
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_publish(1234, 5, wire, (uint16_t)size));
    TEST_ASSERT_EQUAL(602,
                      takeTransfer(0x1fffffff, message_id(node, 1234, 5), data, sizeof data, &tid));
    TEST_ASSERT_EQUAL(1, tid);
}

static void test_publish_transfer_id_wrap_and_invalid_calls_do_not_consume_sessions(void)
{
    uint8_t data = 7;
    uint8_t wire[602];
    unsigned tid;

    for (unsigned i = 0; i < 300; i++)
    {
        TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, can_bridge_publish((uint16_t)(8192 + i), 4, &data, 1));
    }

    for (unsigned i = 0; i < 35; i++)
    {
        TEST_ASSERT_EQUAL(ERR_OK, can_bridge_publish(1234, 4, &data, 1));
        TEST_ASSERT_EQUAL(
            1, takeTransfer(0x1fffffff, message_id(node, 1234, 4), wire, sizeof wire, &tid));
        TEST_ASSERT_EQUAL(i & 31, tid);
    }
}

/* CAN-02: no topology means no signal transmission; 1 kHz caps at 100 Hz. */
static void test_only_shared_topics_forward_with_origin_time_at_one_hundred_hz(void)
{
    warmSender();
    TEST_ASSERT_EQUAL(ERR_OK,
                      internal_bus_declare(
                          0x200, TOPIC_KIND_VALUE, TOPIC_FORMAT_INT, 0, OWNER_FLOW, 100, 0, NULL));
    int32_t value = 7;
    internal_bus_publish(0x200, OWNER_FLOW, (uint8_t *)&value, 4);
    can_bridge_round();
    CanFrame frame;

    while (simCanTake(&frame))
    {
        TEST_ASSERT_NOT_EQUAL(1007, (frame.id >> 8) & 8191);
    }
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_set_sharing(0x200, TOPIC_ROLE_PUBLISHED, 7));
    unsigned count = 0;
    uint16_t startedMs = (uint16_t)(hal_time_us() / 1000);

    for (unsigned i = 0; i < 1000; i++)
    {
        simAdvanceUs(1000);
        value = i;
        internal_bus_publish(0x200, OWNER_FLOW, (uint8_t *)&value, 4);
        can_bridge_round();

        while (simCanTake(&frame))
        {
            if (((frame.id >> 8) & 8191) == 1007)
            {
                TEST_ASSERT_EQUAL(8, frame.len);
                TEST_ASSERT_EQUAL(3, frame.id >> 26);
                spaghetti_Value_1_0 decoded;
                size_t size = 7;
                TEST_ASSERT_EQUAL(0, spaghetti_Value_1_0_deserialize_(&decoded, frame.data, &size));
                TEST_ASSERT_EQUAL(count * 10, decoded.value);
                TEST_ASSERT_EQUAL(QUALITY_GOOD, decoded.quality);
                TEST_ASSERT_EQUAL((uint16_t)(startedMs + 1 + count * 10), decoded.time_ms);
                count++;
            }
        }
    }
    TEST_ASSERT_EQUAL(100, count);
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_set_sharing(0x200, TOPIC_ROLE_RECEIVED, 7));
    simAdvanceUs(10000);
    internal_bus_publish(0x200, OWNER_FLOW, (uint8_t *)&value, 4);
    can_bridge_round();

    while (simCanTake(&frame))
    {
        TEST_ASSERT_NOT_EQUAL(1007, (frame.id >> 8) & 8191);
    }
}

/* A second overflow is throttled while its samples drain. Once the queue
 * is empty, the deferred loss report must still be emitted at its deadline. */
static void test_signal_loss_report_survives_empty_queue_after_throttle(void)
{
    warmSender();
    TEST_ASSERT_EQUAL(ERR_OK,
                      internal_bus_declare(
                          0x200, TOPIC_KIND_VALUE, TOPIC_FORMAT_INT, 0, OWNER_FLOW, 100, 0, NULL));
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_set_sharing(0x200, TOPIC_ROLE_PUBLISHED, 7));

    for (unsigned batch = 0; batch < 2; batch++)
    {
        for (unsigned i = 0; i < 33; i++)
        {
            simAdvanceUs(10001);
            int32_t value = (int32_t)(batch * 33 + i);
            TEST_ASSERT_EQUAL(ERR_OK,
                              internal_bus_publish(0x200, OWNER_FLOW, (uint8_t *)&value, 4));
        }

        for (unsigned round = 0; round < 4; round++)
        {
            TEST_ASSERT_EQUAL(ERR_OK, can_bridge_round());
            drain();
        }
    }
    LogRecord records[32];
    uint16_t count;
    uint32_t next;
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_read(0, records, 32, &count, &next));
    unsigned reports = 0;

    for (unsigned i = 0; i < count; i++)
    {
        if (records[i].source == LOG_SOURCE_CAN_BRIDGE && records[i].message_id == CAN_QUEUE_FULL)
        {
            TEST_ASSERT_EQUAL(1, records[i].arg0);
            reports++;
        }
    }
    TEST_ASSERT_EQUAL(1, reports); /* Second drop remains deferred, not forgotten. */
    uint32_t from = next;
    simAdvanceUs(1000001);
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_round());
    drain();
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_read(from, records, 32, &count, &next));
    reports = 0;

    for (unsigned i = 0; i < count; i++)
    {
        if (records[i].source == LOG_SOURCE_CAN_BRIDGE && records[i].message_id == CAN_QUEUE_FULL)
        {
            TEST_ASSERT_EQUAL(1, records[i].arg0);
            reports++;
        }
    }
    TEST_ASSERT_EQUAL(1, reports);
}

static void test_event_bytes_priority_and_mapping_validation(void)
{
    warmSender();
    TEST_ASSERT_EQUAL(
        ERR_OK,
        internal_bus_declare(
            0x200, TOPIC_KIND_EVENT, TOPIC_FORMAT_BYTES, 0, OWNER_FLOW, 1000, 0, NULL));
    TEST_ASSERT_EQUAL(BUS_UNKNOWN_TOPIC, internal_bus_set_sharing(0x201, TOPIC_ROLE_PUBLISHED, 7));
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE,
                      internal_bus_set_sharing(0x200, TOPIC_ROLE_PUBLISHED, 990));
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, internal_bus_set_sharing(0x200, (TopicRole)-1, 7));
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_set_sharing(0x200, TOPIC_ROLE_PUBLISHED, 7));
    TEST_ASSERT_EQUAL(
        ERR_OK,
        internal_bus_declare(
            0x201, TOPIC_KIND_VALUE, TOPIC_FORMAT_BYTES, 0, OWNER_FLOW, 1000, 0, NULL));
    TEST_ASSERT_EQUAL(BUS_ALREADY_DECLARED,
                      internal_bus_set_sharing(0x201, TOPIC_ROLE_PUBLISHED, 7));
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_set_sharing(0x201, TOPIC_ROLE_PUBLISHED, 8));
    uint8_t bytes[] = {
        1,
        2,
        3,
        4,
        5,
        6,
        7,
        8,
    };
    simAdvanceUs(65537000);
    internal_bus_publish(0x200, OWNER_FLOW, bytes, 8);
    uint8_t data[602];
    unsigned tid;
    unsigned size = takeTransfer(0x1fffffff, message_id(node, 1007, 2), data, sizeof data, &tid);
    TEST_ASSERT_EQUAL(11, size);
    spaghetti_Event_1_0 event;
    size_t length = size;
    TEST_ASSERT_EQUAL(0, spaghetti_Event_1_0_deserialize_(&event, data, &length));
    TEST_ASSERT_EQUAL(8, event.data.count);
    TEST_ASSERT_EQUAL_MEMORY(bytes, event.data.elements, 8);
    TEST_ASSERT_EQUAL((uint16_t)(hal_time_us() / 1000), event.time_ms);
    internal_bus_publish(0x201, OWNER_FLOW, bytes, 1);
    TEST_ASSERT_EQUAL(4,
                      takeTransfer(0x1fffffff, message_id(node, 1008, 2), data, sizeof data, &tid));
}

static void test_remapping_discards_queued_old_samples_and_old_transport_frames(void)
{
    warmSender();
    internal_bus_declare(0x200, TOPIC_KIND_VALUE, TOPIC_FORMAT_INT, 0, OWNER_FLOW, 1000, 0, NULL);
    internal_bus_set_sharing(0x200, TOPIC_ROLE_PUBLISHED, 7);
    uint32_t value = 1;
    internal_bus_publish(0x200, OWNER_FLOW, (uint8_t *)&value, 4);
    uint8_t dummy = 0;

    while (hal_can_send(1, &dummy, 1) == ERR_OK)
    {
    }
    can_bridge_round(); /* old transfer retained behind HAL pressure */
    internal_bus_set_sharing(0x200, TOPIC_ROLE_PUBLISHED, 8);
    simAdvanceUs(10000);
    value = 2;
    internal_bus_publish(0x200, OWNER_FLOW, (uint8_t *)&value, 4);
    drain();
    can_bridge_round();
    CanFrame frame;
    unsigned count = 0;

    while (simCanTake(&frame))
    {
        unsigned subject = (frame.id >> 8) & 8191;
        TEST_ASSERT_NOT_EQUAL(1007, subject);
        if (subject == 1008)
        {
            count++;
            TEST_ASSERT_EQUAL(2, frame.data[0]);
        }
    }
    TEST_ASSERT_EQUAL(1, count);
    value = 3;
    simAdvanceUs(10000);
    internal_bus_publish(0x200, OWNER_FLOW, (uint8_t *)&value, 4);
    internal_bus_set_received(0x200, 0);
    can_bridge_round();

    while (simCanTake(&frame))
    {
        TEST_ASSERT_NOT_EQUAL(1008, (frame.id >> 8) & 8191);
    }
    internal_bus_set_sharing(0x200, TOPIC_ROLE_PUBLISHED, 8);
    simAdvanceUs(10000);
    value = 4;
    internal_bus_publish(0x200, OWNER_FLOW, (uint8_t *)&value, 4);
    internal_bus_remove_user_topics();
    can_bridge_round();

    while (simCanTake(&frame))
    {
        TEST_ASSERT_NOT_EQUAL(1008, (frame.id >> 8) & 8191);
    }
}

static void test_urgent_event_evicts_only_lower_priority_complete_transfers(void)
{
    warmSender();
    internal_bus_declare(0x200, TOPIC_KIND_EVENT, TOPIC_FORMAT_BYTES, 0, OWNER_FLOW, 1000, 0, NULL);
    internal_bus_set_sharing(0x200, TOPIC_ROLE_PUBLISHED, 7);
    can_bridge_round();
    drain();
    uint8_t bytes[] = {
        1,
        2,
        3,
        4,
        5,
        6,
        7,
        8,
    };
    unsigned filled = 0;
    uint8_t bulk[602];
    memset(bulk, 0x55, sizeof bulk);
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_publish(3001, 7, bulk, sizeof bulk));

    while (can_bridge_publish(3000, 4, bytes, 1) == ERR_OK)
    {
        filled++;
    }
    TEST_ASSERT_GREATER_THAN(0, filled);
    internal_bus_publish(0x200, OWNER_FLOW, bytes, 8);
    uint8_t data[602];
    unsigned tid;
    TEST_ASSERT_EQUAL(11,
                      takeTransfer(0x1fffffff, message_id(node, 1007, 2), data, sizeof data, &tid));
    spaghetti_Event_1_0 event;
    size_t size = 11;
    TEST_ASSERT_EQUAL(0, spaghetti_Event_1_0_deserialize_(&event, data, &size));
    TEST_ASSERT_EQUAL_MEMORY(bytes, event.data.elements, 8);
    LogRecord records[32];
    uint16_t count;
    uint32_t next;
    diagnostics_read(0, records, 32, &count, &next);
    unsigned losses = 0;

    for (unsigned i = 0; i < count; i++)
    {
        if (records[i].source == LOG_SOURCE_CAN_BRIDGE && records[i].message_id == CAN_QUEUE_FULL)
        {
            losses++;
        }
    }
    TEST_ASSERT_GREATER_THAN(0, losses);

    for (unsigned round = 0; round < 10; round++)
    {
        can_bridge_round();
        CanFrame frame;

        while (simCanTake(&frame))
        {
            TEST_ASSERT_NOT_EQUAL(3001, (frame.id >> 8) & 8191);
        }
    }
}

static void test_event_cannot_evict_fault_priority_traffic(void)
{
    warmSender();
    internal_bus_declare(0x200, TOPIC_KIND_EVENT, TOPIC_FORMAT_BYTES, 0, OWNER_FLOW, 1000, 0, NULL);
    internal_bus_set_sharing(0x200, TOPIC_ROLE_PUBLISHED, 7);
    can_bridge_round();
    drain();
    uint8_t value = 1;
    unsigned filled = 0;

    while (can_bridge_publish(3000, 1, &value, 1) == ERR_OK)
    {
        filled++;
    }
    TEST_ASSERT_GREATER_THAN(0, filled);
    internal_bus_publish(0x200, OWNER_FLOW, &value, 1);

    for (unsigned round = 0; round < 10; round++)
    {
        can_bridge_round();
        CanFrame frame;

        while (simCanTake(&frame))
        {
            TEST_ASSERT_NOT_EQUAL(1007, (frame.id >> 8) & 8191);
        }
    }
}

static uint8_t remapped;

static void replaceBeforeObserver(uint8_t local, const Topic *snapshot)
{
    (void)local;
    if (remapped)
    {
        return;
    }
    remapped = 1;
    TEST_ASSERT_EQUAL(7, snapshot->can_channel);
    internal_bus_set_sharing(0x200, TOPIC_ROLE_PUBLISHED, 8);
    uint32_t value = 2;
    internal_bus_publish(0x200, OWNER_FLOW, (uint8_t *)&value, 4);
    TEST_ASSERT_EQUAL(7, snapshot->can_channel);
    TEST_ASSERT_EQUAL(1, snapshot->value[0]);
}

static void test_delayed_old_mapping_callback_cannot_reset_new_rate_limit(void)
{
    warmSender();
    remapped = 0;
    internal_bus_declare(0x200, TOPIC_KIND_VALUE, TOPIC_FORMAT_INT, 0, OWNER_FLOW, 100, 0, NULL);
    internal_bus_set_sharing(0x200, TOPIC_ROLE_PUBLISHED, 7);
    internal_bus_set_remote_hook(replaceBeforeObserver);
    uint32_t value = 1;
    internal_bus_publish(0x200, OWNER_FLOW, (uint8_t *)&value, 4);
    value = 3;
    internal_bus_publish(0x200, OWNER_FLOW, (uint8_t *)&value, 4);
    can_bridge_round();
    CanFrame frame;
    unsigned count = 0;

    while (simCanTake(&frame))
    {
        unsigned subject = (frame.id >> 8) & 8191;
        TEST_ASSERT_NOT_EQUAL(1007, subject);
        if (subject == 1008)
        {
            count++;
            TEST_ASSERT_EQUAL(2, frame.data[0]);
        }
    }
    TEST_ASSERT_EQUAL(1, count);
}

/* CAN-03: peers use the independent wire encoder above. */
static uint8_t peerNode(void)
{
    if (node == 1)
    {
        return 2;
    }
    else
    {
        return 1;
    }
}

static void receiveTopic(uint16_t network, uint16_t channel, uint8_t board, TopicKind kind,
                         TopicFormat format)
{
    TEST_ASSERT_EQUAL(ERR_OK,
                      internal_bus_declare(network, kind, format, 0, OWNER_CAN, 100, 0, NULL));
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_set_sharing(network, TOPIC_ROLE_RECEIVED, channel));
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_set_received(network, board));
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_listen(channel, network));
    proveClockSource(peerNode());
}

static void injectValue(uint8_t source, uint16_t channel, uint32_t bits, uint8_t quality,
                        uint16_t time_ms, uint8_t tid)
{
    uint8_t data[7];

    for (unsigned i = 0; i < 4; i++)
    {
        data[i] = (uint8_t)(bits >> (8 * i));
    }
    data[4] = quality;
    data[5] = (uint8_t)time_ms;
    data[6] = (uint8_t)(time_ms >> 8);
    inject(message_id(source, 1000 + channel, 3), data, 7, tid, 0);
}

static uint32_t receivedValue(uint16_t network, Quality *quality, uint64_t *origin)
{
    uint8_t data[8];
    uint8_t len;
    uint32_t value;
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_read(network, data, &len, origin, quality));
    TEST_ASSERT_EQUAL(4, len);
    memcpy(&value, data, 4);
    return value;
}

static void test_received_value_reaches_local_readers_without_can_echo(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_bind_source(3, peerNode()));
    receiveTopic(0x200, 7, 3, TOPIC_KIND_VALUE, TOPIC_FORMAT_INT);
    uint8_t subscriber;
    internal_bus_add_subscriber(OWNER_PROTOTHREAD(1), SUBSCRIBER_PROTOTHREAD, NULL, &subscriber);
    internal_bus_subscribe(0x200, subscriber, NULL);
    simAdvanceUs(100000);
    injectPresence(peerNode(), 0);
    injectValue(peerNode(), 7, 31, QUALITY_GOOD, 100, 0);
    Quality quality;
    uint64_t time;
    TEST_ASSERT_EQUAL(31, receivedValue(0x200, &quality, &time));
    TEST_ASSERT_EQUAL(QUALITY_GOOD, quality);
    TEST_ASSERT_EQUAL(100000, time);
    uint8_t local;
    internal_bus_find(0x200, &local);
    Event event;
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_take_delivery(subscriber, local, &event));
    TEST_ASSERT_EQUAL(31, event.data[0]);
    can_bridge_round();
    CanFrame frame;

    while (simCanTake(&frame))
    {
        TEST_ASSERT_NOT_EQUAL(1007, (frame.id >> 8) & 8191);
    }
}

static void test_received_payload_requires_expected_owner_exact_encoding_and_quality(void)
{
    can_bridge_bind_source(3, peerNode());
    receiveTopic(0x200, 7, 3, TOPIC_KIND_VALUE, TOPIC_FORMAT_INT);
    injectValue(peerNode(), 7, 7, QUALITY_GOOD, 0, 0);
    uint8_t wrong;
    if (peerNode() == 1)
    {
        wrong = 3;
    }
    else
    {
        wrong = 1;
    }
    injectValue(wrong, 7, 99, QUALITY_GOOD, 0, 0);
    injectValue(peerNode(), 7, 99, 3, 0, 1);
    uint8_t malformed[13] = {0};
    inject(message_id(peerNode(), 1007, 3), malformed, 6, 2, 0);
    inject(message_id(peerNode(), 1007, 3), malformed, 8, 3, 0);
    Quality quality;
    uint64_t time;
    TEST_ASSERT_EQUAL(7, receivedValue(0x200, &quality, &time));
    injectValue(peerNode(), 7, 41, QUALITY_STALE, 0, 4);
    TEST_ASSERT_EQUAL(41, receivedValue(0x200, &quality, &time));
    TEST_ASSERT_EQUAL(QUALITY_STALE, quality);
    Topic topic;
    ReceivedTopic old;
    internal_bus_sharing_state(0x200, &topic, &old.program_epoch, &old.sharing_version);
    old.can_channel = 7;
    old.source_board = 3;
    internal_bus_set_sharing(0x200, TOPIC_ROLE_LOCAL, 0xffff);
    uint32_t value = 123;
    TEST_ASSERT_EQUAL(
        PRG_STATE_NOT_ALLOWED,
        internal_bus_publish_received(0x200, &old, (uint8_t *)&value, 4, 0, QUALITY_GOOD));
    TEST_ASSERT_EQUAL(41, receivedValue(0x200, &quality, &time));
}

static unsigned qualityWakes;
static unsigned qualityActions;

static void qualityWake(uint8_t subscriber)
{
    (void)subscriber;
    qualityWakes++;
}

static void qualityAction(uint8_t local, const Event *event)
{
    (void)local;
    (void)event;
    qualityActions++;
}

/* A quality wake may replace the source while an outer unbind is between
 * invalidation and commit. Maintenance must retain the winning generation. */
static uint8_t rebindReader;
static uint8_t rebindNext;
static uint8_t rebindPending;
static ErrorCode rebindResult;

static void rebindQualityWake(uint8_t subscriber)
{
    if (subscriber != rebindReader || !rebindPending)
    {
        return;
    }
    rebindPending = 0;
    rebindResult = can_bridge_bind_source(3, rebindNext);
}

static void test_reentrant_unbind_preserves_winning_source_and_lease_maintenance(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_bind_source(3, peerNode()));
    receiveTopic(0x200, 7, 3, TOPIC_KIND_VALUE, TOPIC_FORMAT_INT);
    TEST_ASSERT_EQUAL(ERR_OK,
                      internal_bus_add_subscriber(
                          OWNER_PROTOTHREAD(1), SUBSCRIBER_PROTOTHREAD, NULL, &rebindReader));
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_subscribe(0x200, rebindReader, NULL));
    injectValue(peerNode(), 7, 11, QUALITY_GOOD, 0, 0);
    uint8_t local;
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_find(0x200, &local));
    Event event;
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_take_delivery(rebindReader, local, &event));
    can_bridge_round();
    rebindNext = 1;

    while (rebindNext == node || rebindNext == peerNode())
    {
        ++rebindNext;
    }
    rebindPending = 1;
    rebindResult = HAL_IO;
    internal_bus_set_wake_hook(rebindQualityWake);
    TEST_ASSERT_EQUAL(HAL_BUSY, can_bridge_unbind_source(3));
    TEST_ASSERT_EQUAL(0, rebindPending);
    TEST_ASSERT_EQUAL(ERR_OK, rebindResult);
    proveClockSource(rebindNext);
    injectPresence(rebindNext, 0);
    uint64_t common;
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_common_time(hal_time_us(), &common));
    injectValue(rebindNext, 7, 22, QUALITY_GOOD, (uint16_t)(common / 1000), 0);
    Quality quality;
    uint64_t time;
    TEST_ASSERT_EQUAL(22, receivedValue(0x200, &quality, &time));
    TEST_ASSERT_EQUAL(QUALITY_GOOD, quality);
    can_bridge_round();
    simAdvanceUs(3000000);
    can_bridge_round();
    TEST_ASSERT_EQUAL(22, receivedValue(0x200, &quality, &time));
    TEST_ASSERT_EQUAL(QUALITY_UNREACHABLE, quality);
    internal_bus_set_wake_hook(NULL);
}

static void test_three_second_presence_loss_notifies_without_new_sample_or_watch_action(void)
{
    can_bridge_bind_source(3, peerNode());
    receiveTopic(0x200, 7, 3, TOPIC_KIND_VALUE, TOPIC_FORMAT_INT);
    uint8_t reader;
    uint8_t action;
    internal_bus_add_subscriber(OWNER_PROTOTHREAD(1), SUBSCRIBER_PROTOTHREAD, NULL, &reader);
    internal_bus_subscribe(0x200, reader, NULL);
    internal_bus_add_subscriber(
        LOG_SOURCE_DEBUG_CONTROL, SUBSCRIBER_SYSTEM_ACTION, qualityAction, &action);
    internal_bus_subscribe(0x200, action, NULL);
    internal_bus_set_wake_hook(qualityWake);
    qualityWakes = qualityActions = 0;
    simAdvanceUs(1000000);
    injectPresence(peerNode(), 0);
    proveClockSource(peerNode());
    injectValue(peerNode(), 7, 31, QUALITY_GOOD, 1000, 0);
    uint8_t local;
    internal_bus_find(0x200, &local);
    Event event;
    internal_bus_take_delivery(reader, local, &event);
    TEST_ASSERT_EQUAL(1, qualityActions);
    qualityWakes = 0;
    /* Keep the independent clock lease valid: this case isolates heartbeat
     * expiry, with no new value publication or SYSTEM_ACTION delivery. */
    simAdvanceUs(1999999);
    proveClockSource(peerNode());
    simAdvanceUs(1000000);
    can_bridge_round();
    Quality quality;
    uint64_t time;
    receivedValue(0x200, &quality, &time);
    TEST_ASSERT_NOT_EQUAL(QUALITY_UNREACHABLE, quality);
    TEST_ASSERT_EQUAL(0, qualityWakes);
    simAdvanceUs(1);
    can_bridge_round();
    TEST_ASSERT_EQUAL(31, receivedValue(0x200, &quality, &time));
    TEST_ASSERT_EQUAL(QUALITY_UNREACHABLE, quality);
    TEST_ASSERT_EQUAL(1000000, time);
    TEST_ASSERT_EQUAL(1, qualityWakes);
    TEST_ASSERT_EQUAL(1, qualityActions);
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_take_delivery(reader, local, &event));
    TEST_ASSERT_EQUAL(1000000, event.timestamp_us);
    TEST_ASSERT_EQUAL(31, event.data[0]);
    can_bridge_round();
    TEST_ASSERT_EQUAL(1, qualityWakes);
    TEST_ASSERT_EQUAL(BUS_EMPTY, internal_bus_take_delivery(reader, local, &event));
    injectValue(peerNode(), 7, 32, QUALITY_GOOD, 4000, 1);
    receivedValue(0x200, &quality, &time);
    TEST_ASSERT_EQUAL(QUALITY_UNREACHABLE, quality); /* data is not a heartbeat */
    syncClock();
    proveClockSource(peerNode());
    injectPresence(peerNode(), 1);
    injectValue(peerNode(), 7, 33, QUALITY_GOOD, 4000, 2);
    TEST_ASSERT_EQUAL(33, receivedValue(0x200, &quality, &time));
    TEST_ASSERT_EQUAL(QUALITY_GOOD, quality);
}

static void test_received_event_keeps_bytes_and_origin_wrap_without_echo(void)
{
    can_bridge_bind_source(3, peerNode());
    receiveTopic(0x200, 7, 3, TOPIC_KIND_EVENT, TOPIC_FORMAT_BYTES);
    uint8_t reader;
    internal_bus_add_subscriber(OWNER_PROTOTHREAD(1), SUBSCRIBER_PROTOTHREAD, NULL, &reader);
    internal_bus_subscribe(0x200, reader, NULL);
    simAdvanceUs(65537000);
    proveClockSource(peerNode());
    injectPresence(peerNode(), 0);
    uint8_t data[11] = {
        8,
        1,
        2,
        3,
        4,
        5,
        6,
        7,
        8,
        1,
        0,
    };
    inject(message_id(peerNode(), 1007, 2), data, 11, 0, 0);
    Event event;
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_next_event(reader, &event));
    TEST_ASSERT_EQUAL(8, event.len);
    TEST_ASSERT_EQUAL_MEMORY(data + 1, event.data, 8);
    TEST_ASSERT_EQUAL(65537000, event.timestamp_us);
    data[0] = 0;
    inject(message_id(peerNode(), 1007, 2), data, 3, 1, 0);
    data[0] = 8;
    inject(message_id(peerNode(), 1007, 2), data, 10, 2, 0);
    uint8_t oversized[12] = {8};
    inject(message_id(peerNode(), 1007, 2), oversized, 12, 3, 0);
    TEST_ASSERT_EQUAL(BUS_EMPTY, internal_bus_next_event(reader, &event));
    can_bridge_round();
    CanFrame frame;

    while (simCanTake(&frame))
    {
        TEST_ASSERT_NOT_EQUAL(1007, (frame.id >> 8) & 8191);
    }
}

static void test_source_rebinding_and_forget_preserve_monitor_and_reject_old_fences(void)
{
    can_bridge_bind_source(3, peerNode());
    receiveTopic(0x200, 7, 3, TOPIC_KIND_VALUE, TOPIC_FORMAT_INT);
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_subscribe(1007, 12, callback));
    injectValue(peerNode(), 7, 1, QUALITY_GOOD, 0, 0);
    TEST_ASSERT_EQUAL(1, calls);
    Topic topic;
    ReceivedTopic old;
    internal_bus_sharing_state(0x200, &topic, &old.program_epoch, &old.sharing_version);
    old.can_channel = 7;
    old.source_board = 3;
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_forget_all());
    injectValue(peerNode(), 7, 2, QUALITY_GOOD, 0, 1);
    TEST_ASSERT_EQUAL(2, calls);
    Quality quality;
    uint64_t time;
    TEST_ASSERT_EQUAL(1, receivedValue(0x200, &quality, &time));
    TEST_ASSERT_EQUAL(QUALITY_UNREACHABLE, quality);
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_listen(7, 0x200));
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_unsubscribe(1007));
    uint8_t next;
    if (peerNode() == 1)
    {
        next = 3;
    }
    else
    {
        next = 1;
    }
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_bind_source(3, next));
    proveClockSource(next);
    injectValue(peerNode(), 7, 3, QUALITY_GOOD, 0, 2);
    TEST_ASSERT_EQUAL(1, receivedValue(0x200, &quality, &time));
    injectValue(next, 7, 4, QUALITY_GOOD, 0, 0);
    TEST_ASSERT_EQUAL(4, receivedValue(0x200, &quality, &time));
    TEST_ASSERT_EQUAL(2, calls);
    TEST_ASSERT_EQUAL(PRG_STATE_NOT_ALLOWED, internal_bus_received_unreachable(0x200, &old));
    TEST_ASSERT_EQUAL(4, receivedValue(0x200, &quality, &time));
    TEST_ASSERT_EQUAL(QUALITY_GOOD, quality);
}

static void test_program_change_keeps_new_binding_installed_before_can_round(void)
{
    can_bridge_bind_source(3, peerNode());
    receiveTopic(0x200, 7, 3, TOPIC_KIND_VALUE, TOPIC_FORMAT_INT);
    internal_bus_remove_user_topics();
    receiveTopic(0x300, 7, 3, TOPIC_KIND_VALUE, TOPIC_FORMAT_INT);
    can_bridge_round();
    injectValue(peerNode(), 7, 77, QUALITY_GOOD, 0, 0);
    Quality quality;
    uint64_t time;
    TEST_ASSERT_EQUAL(77, receivedValue(0x300, &quality, &time));
    uint8_t data[8];
    uint8_t length;
    TEST_ASSERT_EQUAL(BUS_UNKNOWN_TOPIC, internal_bus_read(0x200, data, &length, &time, &quality));
}

static void test_partial_transfer_before_relisten_cannot_finish_in_new_lifetime(void)
{
    can_bridge_bind_source(3, peerNode());
    receiveTopic(0x200, 7, 3, TOPIC_KIND_EVENT, TOPIC_FORMAT_BYTES);
    can_bridge_subscribe(1007, 12, callback);
    uint8_t reader;
    internal_bus_add_subscriber(OWNER_PROTOTHREAD(1), SUBSCRIBER_PROTOTHREAD, NULL, &reader);
    internal_bus_subscribe(0x200, reader, NULL);
    uint8_t data[13] = {
        8,
        1,
        2,
        3,
        4,
        5,
        6,
        7,
        8,
        0,
        0,
    };
    uint16_t crc = crc16(data, 11);
    data[11] = (uint8_t)(crc >> 8);
    data[12] = (uint8_t)crc;
    CanFrame frame = {.id = message_id(peerNode(), 1007, 2), .len = 8};
    memcpy(frame.data, data, 7);
    frame.data[7] = 0xa0;
    simCanInject(&frame);
    roundRx();
    can_bridge_forget_all();
    can_bridge_listen(7, 0x200);
    frame.len = 7;
    memcpy(frame.data, data + 7, 6);
    frame.data[6] = 0x40;
    simCanInject(&frame);
    roundRx();
    Event event;
    TEST_ASSERT_EQUAL(BUS_EMPTY, internal_bus_next_event(reader, &event));
    TEST_ASSERT_EQUAL(0, calls);
    data[1] = 99;
    inject(message_id(peerNode(), 1007, 2), data, 11, 1, 0);
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_next_event(reader, &event));
    TEST_ASSERT_EQUAL(99, event.data[0]);
    TEST_ASSERT_EQUAL(1, calls);
}

static void test_device_command_startup_guard_does_not_consume_transfer_id(void)
{
    uint8_t remote;
    if (node == 1)
    {
        remote = 2;
    }
    else
    {
        remote = 1;
    }
    uint8_t tid = 42;
    uint8_t bytes[8] = {0};
    TEST_ASSERT_FALSE(can_bridge_commands_ready());
    TEST_ASSERT_EQUAL(
        HAL_BUSY,
        can_bridge_request_tagged(remote, 201, 2, bytes, sizeof bytes, 100, callback, &tid));
    TEST_ASSERT_EQUAL(42, tid);
    simAdvanceUs(2101000);
    TEST_ASSERT_TRUE(can_bridge_commands_ready());
    TEST_ASSERT_EQUAL(
        ERR_OK,
        can_bridge_request_tagged(remote, 201, 2, bytes, sizeof bytes, 100, callback, &tid));
    TEST_ASSERT_EQUAL(0, tid);
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_cancel_request(remote, 201));
}

static void test_management_routes_have_exclusive_uid_node_and_identity_lifetimes(void)
{
    CanManagementPeer before;
    CanManagementPeer after;
    uint8_t peer = peerNode();
    uint8_t other;
    if (peer == 1)
    {
        other = 3;
    }
    else
    {
        other = 1;
    }
    TEST_ASSERT_EQUAL(COM_UNKNOWN_BOARD, can_bridge_management_peer(111, &before));
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_confirm_management_peer(1, 111, peer, hal_time_us()));
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_management_peer(111, &before));
    TEST_ASSERT_NOT_EQUAL(0, before.lifetime);
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_management_source(peer, &after));
    TEST_ASSERT_EQUAL(111, after.unique_id);
    simAdvanceUs(1000000);
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_confirm_management_peer(1, 111, peer, hal_time_us()));
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_management_peer(111, &after));
    TEST_ASSERT_EQUAL(before.lifetime, after.lifetime);
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_confirm_management_peer(2, 111, other, hal_time_us()));
    TEST_ASSERT_EQUAL(COM_UNKNOWN_BOARD, can_bridge_management_source(peer, &after));
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_management_peer(111, &after));
    TEST_ASSERT_NOT_EQUAL(before.lifetime, after.lifetime);
    TEST_ASSERT_EQUAL(other, after.node);
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_confirm_management_peer(3, 222, other, hal_time_us()));
    TEST_ASSERT_EQUAL(COM_UNKNOWN_BOARD, can_bridge_management_peer(111, &after));
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_management_source(other, &before));
    TEST_ASSERT_EQUAL(222, before.unique_id);
    can_bridge_forget_management_peer(3);
    TEST_ASSERT_EQUAL(COM_UNKNOWN_BOARD, can_bridge_management_peer(222, &after));
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_confirm_management_peer(3, 222, other, hal_time_us()));
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_management_peer(222, &after));
    TEST_ASSERT_NOT_EQUAL(before.lifetime, after.lifetime);
}

static void test_management_routes_expire_without_discovery_and_require_reconfirmation(void)
{
    CanManagementPeer peer;
    uint8_t remote = peerNode();
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_confirm_management_peer(1, 123, remote, hal_time_us()));
    simAdvanceUs(2000000);
    can_bridge_forget_management_peer(2);
    simAdvanceUs(999999);
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_management_peer(123, &peer));
    uint32_t old = peer.lifetime;
    simAdvanceUs(1);
    TEST_ASSERT_EQUAL(COM_UNKNOWN_BOARD, can_bridge_management_peer(123, &peer));
    TEST_ASSERT_EQUAL(COM_UNKNOWN_BOARD, can_bridge_management_source(remote, &peer));
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_confirm_management_peer(1, 123, remote, hal_time_us()));
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_management_peer(123, &peer));
    TEST_ASSERT_NOT_EQUAL(old, peer.lifetime);
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,
                      can_bridge_confirm_management_peer(0, 123, remote, hal_time_us()));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,
                      can_bridge_confirm_management_peer(32, 123, remote, hal_time_us()));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,
                      can_bridge_confirm_management_peer(1, 0, remote, hal_time_us()));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,
                      can_bridge_confirm_management_peer(1, 123, node, hal_time_us()));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,
                      can_bridge_confirm_management_peer(1, 123, remote, hal_time_us() + 1));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, can_bridge_management_peer(0, &peer));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, can_bridge_management_source(126, &peer));
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, can_bridge_management_source(remote, NULL));
}

static void test_tunnel_wire_ids_are_quarantined_and_tagged_cancel_cannot_cancel_a_new_rpc(void)
{
    uint8_t remote = peerNode();
    uint8_t tid = 99;
    uint8_t bytes[2] = {0};
    TEST_ASSERT_FALSE(can_bridge_tunnels_ready());
    TEST_ASSERT_EQUAL(HAL_BUSY,
                      can_bridge_request_tagged(remote, 200, 5, bytes, 2, 100, callback, &tid));
    TEST_ASSERT_EQUAL(99, tid);
    simAdvanceUs(3001000);
    TEST_ASSERT_TRUE(can_bridge_tunnels_ready());

    for (unsigned i = 0; i < 32; i++)
    {
        TEST_ASSERT_EQUAL(ERR_OK,
                          can_bridge_request_tagged(remote, 200, 5, bytes, 2, 100, callback, &tid));
        TEST_ASSERT_EQUAL(i, tid);
        TEST_ASSERT_EQUAL(ERR_OK, can_bridge_cancel_request_tagged(remote, 200, tid));
    }
    TEST_ASSERT_EQUAL(HAL_BUSY,
                      can_bridge_request_tagged(remote, 200, 5, bytes, 2, 100, callback, &tid));
    simAdvanceUs(3001000);
    TEST_ASSERT_EQUAL(ERR_OK,
                      can_bridge_request_tagged(remote, 200, 5, bytes, 2, 100, callback, &tid));
    TEST_ASSERT_EQUAL(0, tid);
    TEST_ASSERT_EQUAL(HAL_UNKNOWN_ID, can_bridge_cancel_request_tagged(remote, 200, 31));
    simAdvanceUs(100000);
    can_bridge_round();
    TEST_ASSERT_EQUAL(1, calls);
    TEST_ASSERT_EQUAL(0, receivedLen);
}

static uint64_t callbackStamp;

static void stampedCallback(uint8_t source, const uint8_t *data, uint16_t size, uint8_t tid)
{
    callback(source, data, size, tid);
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_message_received_at(source, 1990, &callbackStamp));
    uint64_t unchanged = 99;
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, can_bridge_message_received_at(source, 1991, &unchanged));
    TEST_ASSERT_EQUAL(99, unchanged);
    uint8_t selectedSource;
    if (source == 1)
    {
        selectedSource = 2;
    }
    else
    {
        selectedSource = 1;
    }
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM,
                      can_bridge_message_received_at(selectedSource, 1990, &unchanged));
    TEST_ASSERT_EQUAL(99, unchanged);
}

static void
test_message_callback_timestamp_is_first_hal_frame_and_not_available_after_callback(void)
{
    uint64_t unchanged = 99;
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, can_bridge_message_received_at(1, 1990, &unchanged));
    TEST_ASSERT_EQUAL(99, unchanged);
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_subscribe(1990, 8, stampedCallback));
    simAdvanceUs(5000);
    uint8_t bytes[10] = {
        1,
        2,
        3,
        4,
        5,
        6,
        7,
        8,
    };
    uint16_t crc = crc16(bytes, 8);
    bytes[8] = (uint8_t)(crc >> 8);
    bytes[9] = (uint8_t)crc;
    uint8_t remote;
    if (node == 1)
    {
        remote = 2;
    }
    else
    {
        remote = 1;
    }
    CanFrame first = {.id = message_id(remote, 1990, 4), .timestamp_us = 1000, .len = 8};
    memcpy(first.data, bytes, 7);
    first.data[7] = 0xa1;
    CanFrame last = {.id = first.id, .timestamp_us = 2000, .len = 4};
    memcpy(last.data, bytes + 7, 3);
    last.data[3] = 0x41;
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_on_frame(&first));
    TEST_ASSERT_EQUAL(0, calls);
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_on_frame(&last));
    TEST_ASSERT_EQUAL(1, calls);
    TEST_ASSERT_EQUAL(1000, callbackStamp);
    TEST_ASSERT_EQUAL(HAL_INVALID_PARAM, can_bridge_message_received_at(remote, 1990, &unchanged));
    TEST_ASSERT_EQUAL(99, unchanged);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_reentrant_unbind_preserves_winning_source_and_lease_maintenance);
    RUN_TEST(test_timeout_scan_revalidates_later_slot_after_reentrant_cancel_and_reuse);
    RUN_TEST(test_signal_loss_report_survives_empty_queue_after_throttle);
    RUN_TEST(test_message_callback_timestamp_is_first_hal_frame_and_not_available_after_callback);
    RUN_TEST(test_tunnel_wire_ids_are_quarantined_and_tagged_cancel_cannot_cancel_a_new_rpc);
    RUN_TEST(test_management_routes_have_exclusive_uid_node_and_identity_lifetimes);
    RUN_TEST(test_management_routes_expire_without_discovery_and_require_reconfirmation);
    RUN_TEST(test_device_command_startup_guard_does_not_consume_transfer_id);
    RUN_TEST(test_received_value_reaches_local_readers_without_can_echo);
    RUN_TEST(test_received_payload_requires_expected_owner_exact_encoding_and_quality);
    RUN_TEST(test_three_second_presence_loss_notifies_without_new_sample_or_watch_action);
    RUN_TEST(test_received_event_keeps_bytes_and_origin_wrap_without_echo);
    RUN_TEST(test_source_rebinding_and_forget_preserve_monitor_and_reject_old_fences);
    RUN_TEST(test_program_change_keeps_new_binding_installed_before_can_round);
    RUN_TEST(test_partial_transfer_before_relisten_cannot_finish_in_new_lifetime);
    RUN_TEST(test_delayed_old_mapping_callback_cannot_reset_new_rate_limit);
    RUN_TEST(test_urgent_event_evicts_only_lower_priority_complete_transfers);
    RUN_TEST(test_event_cannot_evict_fault_priority_traffic);
    RUN_TEST(test_only_shared_topics_forward_with_origin_time_at_one_hundred_hz);
    RUN_TEST(test_event_bytes_priority_and_mapping_validation);
    RUN_TEST(test_remapping_discards_queued_old_samples_and_old_transport_frames);
    RUN_TEST(test_custom_dsdl_wire_sizes_and_heap_exhaustion_recover);
    RUN_TEST(test_publish_transfer_id_wrap_and_invalid_calls_do_not_consume_sessions);
    RUN_TEST(test_reentrant_server_preserves_request_priority_and_hot_settings_change);
    RUN_TEST(test_unanswered_collision_probes_use_three_bounded_spaced_attempts);
    RUN_TEST(test_old_probe_response_before_first_attempt_cannot_change_identity);
    RUN_TEST(test_collision_checks_uid_chooses_next_free_and_persists_only_on_comm);
    RUN_TEST(test_equal_uid_loopback_does_not_change_identity_and_peers_are_observed);
    RUN_TEST(test_crc_identity_is_saved_and_reused);
    RUN_TEST(test_standard_heartbeat_each_second_with_status_snapshot);
    RUN_TEST(test_getinfo_is_standard_multiframe_and_unique_id_stable);
    RUN_TEST(test_receive_reassembles_and_rejects_bad_crc_duplicates_and_other_node);
    RUN_TEST(test_request_reply_timeout_and_callback_can_publish);
    RUN_TEST(test_full_hal_queue_retries_without_dropping_queued_transfer);
    RUN_TEST(test_max_payload_and_priority);
    return UNITY_END();
}
