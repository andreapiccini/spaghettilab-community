/** Actual bridge/Flow/HAL wire paths, independent Cyphal peer encoder. */
#include <string.h>
#include "unity.h"
#include "test_support.h"
#include "can_bridge.h"
#include "can_private.h"
#include "uavcan/node/GetInfo_1_0.h"
#include "flow_channel.h"
#include "message_codec.h"
#include "internal_bus.h"
#include "diagnostics.h"
#include "settings.h"
#include "sim_control.h"
#include "system_tables.h"
#include "error_codes.h"
static HalQueue *can_queue;
static HalQueue *usb_queue;
static uint8_t node;
static uint32_t request_id;
static sbb_Frame request;
static uint8_t syncWire[7];
static uint8_t syncTid;
static uint8_t question[64];
static uint8_t answer[64];
static uint8_t questionTid;
static uint8_t questionNode;
static unsigned syncCount;
static unsigned questionCount;
static unsigned questionLen;
static unsigned questionAt;
static unsigned answerLen;
static unsigned answerAt;
static uint64_t syncAt;
static uint8_t probeSource;
static uint8_t probeTarget;
static uint8_t probeTid;
static unsigned probeSeen;
static unsigned app_count;
static uint16_t appWire;
static uint8_t appValue;

static uint16_t crc16(const uint8_t *data, unsigned size)
{
    uint16_t crc = 65535;

    for (unsigned i = 0; i < size; i++)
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

static uint32_t msg(unsigned source, unsigned subject)
{
    return (3u << 26) | (3u << 21) | (subject << 8) | source;
}

static uint32_t svc(unsigned source, unsigned dest, unsigned service, unsigned req)
{
    return (3u << 26) | (1u << 25) | (req << 24) | (service << 14) | (dest << 7) | source;
}

static uint64_t u64(const uint8_t *p, unsigned n)
{
    uint64_t x = 0;

    for (unsigned i = 0; i < n; i++)
    {
        x |= (uint64_t)p[i] << (8 * i);
    }
    return x;
}

static void put(uint8_t *p, uint64_t x, unsigned n)
{
    for (unsigned i = 0; i < n; i++)
    {
        p[i] = (uint8_t)(x >> (8 * i));
    }
}

static void inject(uint32_t id, const uint8_t *data, unsigned size, uint8_t tid)
{
    uint8_t bytes[64];
    memcpy(bytes, data, size);
    unsigned length = size;
    if (size > 7)
    {
        uint16_t crc = crc16(data, size);
        bytes[length++] = (uint8_t)(crc >> 8);
        bytes[length++] = (uint8_t)crc;
    }
    unsigned at = 0;
    unsigned index = 0;

    do
    {
        CanFrame f = {.id = id, .timestamp_us = hal_time_us()};
        unsigned n = length - at;
        if (n > 7)
        {
            n = 7;
        }
        memcpy(f.data, bytes + at, n);
        at += n;
        uint32_t selectedFlags = (tid & 31);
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
        f.data[n] = (uint8_t)(selectedFlags);
        f.len = (uint8_t)(n + 1);
        TEST_ASSERT_EQUAL(ERR_OK, can_bridge_on_frame(&f));
        index++;
    } while (at < length);
}

static void collect(void)
{
    CanFrame f;

    while (simCanTake(&f))
    {
        if (!(f.id & (1u << 25)) && ((f.id >> 8) & 8191) == 7168)
        {
            TEST_ASSERT_EQUAL(8, f.len);
            memcpy(syncWire, f.data, 7);
            syncTid = f.data[7] & 31;
            syncAt = f.timestamp_us;
            syncCount++;
        }
        else if (!(f.id & (1u << 25)) && ((f.id >> 8) & 8191) == 1007 && f.len == 8)
        {
            app_count++;
            appValue = f.data[0];
            appWire = (uint16_t)(f.data[5] | ((uint16_t)f.data[6] << 8));
        }
        else if ((f.id & (1u << 25)) && (f.id & (1u << 24)) && ((f.id >> 14) & 511) == 430)
        {
            probeSource = f.id & 127;
            probeTarget = (f.id >> 7) & 127;
            probeTid = f.data[f.len - 1] & 31;
            probeSeen++;
        }
        else if ((f.id & (1u << 25)) &&
                 (((f.id >> 14) & 511) == 203 || ((f.id >> 14) & 511) == 510))
        {
            uint8_t request = (f.id >> 24) & 1;
            uint8_t tail = f.data[f.len - 1];
            uint8_t *bytes;
            if (request)
            {
                bytes = question;
            }
            else
            {
                bytes = answer;
            }
            unsigned *at;
            if (request)
            {
                at = &questionAt;
            }
            else
            {
                at = &answerAt;
            }
            unsigned *length;
            if (request)
            {
                length = &questionLen;
            }
            else
            {
                length = &answerLen;
            }
            if (tail & 0x80)
            {
                *at = 0;
            }
            TEST_ASSERT_LESS_OR_EQUAL(64, *at + f.len - 1);
            memcpy(bytes + *at, f.data, f.len - 1);
            *at += f.len - 1;
            if (tail & 0x40)
            {
                if (*at > 7)
                {
                    TEST_ASSERT_EQUAL(0, crc16(bytes, *at));
                    *length = *at - 2;
                }
                else
                {
                    *length = *at;
                }
                if (request)
                {
                    questionCount++;
                    questionTid = tail & 31;
                    questionNode = (f.id >> 7) & 127;
                }
            }
        }
    }
}

static void usb(unsigned tag)
{
    memset(&request, 0, sizeof request);
    request.request_id = ++request_id;
    request.which_body = tag;
    if (tag == sbb_Frame_hello_tag)
    {
        request.body.hello.protocol_version = 1;
    }
    uint8_t raw[600];
    uint8_t wire[600];
    uint16_t n;
    uint16_t length;
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_encode(&request, raw, sizeof raw, &n));
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_frame(raw, n, wire, sizeof wire, &length));
    simUsbInject(wire, length);
    UsbEvent event;

    while (hal_queue_receive(usb_queue, &event, 0) == ERR_OK)
    {
        TEST_ASSERT_EQUAL(ERR_OK, flow_channel_on_usb(&event));
    }
}

static void step(uint64_t us, uint8_t connected)
{
    simAdvanceUs(us);
    if (connected)
    {
        usb(sbb_Frame_ping_tag);
    }
    TEST_ASSERT_EQUAL(ERR_OK, flow_channel_round());
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_round());
    collect();
}

static void advance(uint64_t us, uint8_t connected)
{
    while (us)
    {
        uint64_t part;
        if (us > 100000)
        {
            part = 100000;
        }
        else
        {
            part = us;
        }
        step(part, connected);
        us -= part;
    }
}

static void heartbeat(uint8_t source, uint8_t tid)
{
    uint8_t data[7] = {0};
    inject(msg(source, 7509), data, 7, tid);
}

static void witness(uint64_t common, uint8_t flags)
{
    TEST_ASSERT_EQUAL(8, questionLen);
    uint8_t response[24] = {0};
    memcpy(response, question, 8);
    put(response + 8, 200 + questionNode, 8);
    put(response + 16, common, 7);
    response[23] = flags;
    inject(svc(questionNode, node, 203, 0), response, 24, questionTid);
}

static uint8_t domainTid;

static void proveSource(uint8_t source)
{
    uint64_t common;
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_common_time(hal_time_us(), &common));
    uint8_t bytes[8] = {0};
    put(bytes, common, 7);
    bytes[7] = 1;
    inject(msg(source, 2000), bytes, 8, domainTid++ & 31);
}

void setUp(void)
{
    test_reset_all();
    TEST_ASSERT_EQUAL(ERR_OK, simSetUniqueId(100));
    diagnostics_init(0);
    internal_bus_init();
    settings_init();
    uint8_t configured = 10;
    TEST_ASSERT_EQUAL(ERR_OK,
                      settings_write(SETTING_CAN_NODE_ID, &configured, 1, LOG_SOURCE_SYSTEM));
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_create(32, sizeof(UsbEvent), &usb_queue));
    TEST_ASSERT_EQUAL(ERR_OK, flow_channel_init(usb_queue));
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_create(32, sizeof(CanFrame), &can_queue));
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_init(can_queue));
    can_bridge_node_id(&node);
    probeSeen = 0;
    domainTid = 0;
    app_count = appWire = appValue = 0;
    request_id = syncCount = questionCount = questionLen = questionAt = answerLen = answerAt = 0;
    syncAt = 0;
}

void tearDown(void)
{
}

static void test_isolated_physical_gateway_publishes_previous_actual_tx_timestamp(void)
{
    uint64_t common;
    TEST_ASSERT_EQUAL(HAL_BUSY, can_bridge_common_time(0, &common));
    usb(sbb_Frame_hello_tag);
    advance(2900000, 1);
    TEST_ASSERT_EQUAL(0, syncCount);
    simAdvanceUs(100000);
    usb(sbb_Frame_ping_tag);
    flow_channel_round();
    can_bridge_round();
    TEST_ASSERT_EQUAL(0, syncCount);
    simAdvanceUs(400);
    collect();
    TEST_ASSERT_EQUAL(1, syncCount);
    TEST_ASSERT_EQUAL_UINT64(0, u64(syncWire, 7));
    uint64_t actual = syncAt;
    advance(900000, 1);
    TEST_ASSERT_EQUAL(2, syncCount);
    TEST_ASSERT_EQUAL_UINT64(actual, u64(syncWire, 7));
    TEST_ASSERT_EQUAL(1, syncTid);
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_common_time(hal_time_us(), &common));
    TEST_ASSERT_EQUAL_UINT64(hal_time_us(), common);
}

static void test_unanswered_observed_peer_cannot_be_forgotten_to_create_new_epoch(void)
{
    usb(sbb_Frame_hello_tag);
    heartbeat(20, 0);
    advance(8000000, 1);
    uint64_t common;
    TEST_ASSERT_EQUAL(8, questionLen);
    TEST_ASSERT_EQUAL(20, questionNode);
    TEST_ASSERT_EQUAL(0, syncCount);
    TEST_ASSERT_EQUAL(HAL_BUSY, can_bridge_common_time(hal_time_us(), &common));
}

static void test_all_observed_peers_must_confirm_unmapped_before_initial_epoch(void)
{
    usb(sbb_Frame_hello_tag);
    heartbeat(20, 0);
    advance(3000000, 1);
    TEST_ASSERT_EQUAL(8, questionLen);
    witness(0, 0);
    step(1, 1);
    TEST_ASSERT_EQUAL(1, syncCount);
    uint64_t common;
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_common_time(hal_time_us(), &common));
    TEST_ASSERT_EQUAL_UINT64(hal_time_us(), common);
}

static void test_cold_gateway_inherits_surviving_peer_epoch_instead_of_local_boot_zero(void)
{
    usb(sbb_Frame_hello_tag);
    heartbeat(20, 0);
    advance(3000000, 1);
    uint64_t local = hal_time_us();
    uint64_t oldEpoch = UINT64_C(90000000);
    witness(oldEpoch, 1);
    step(1, 1);
    uint64_t common;
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_common_time(local, &common));
    TEST_ASSERT_EQUAL_UINT64(oldEpoch, common);
    TEST_ASSERT_EQUAL(1, syncCount);
    advance(900000, 1);
    TEST_ASSERT_EQUAL_UINT64(oldEpoch + 1, u64(syncWire, 7));
}

static void test_lower_flow_authority_prevents_two_independent_initial_masters(void)
{
    usb(sbb_Frame_hello_tag);
    heartbeat(2, 0);
    advance(3000000, 1);
    witness(0, 2);
    step(1, 1);
    TEST_ASSERT_EQUAL(0, syncCount);
    uint64_t common;
    TEST_ASSERT_EQUAL(HAL_BUSY, can_bridge_common_time(hal_time_us(), &common));
    advance(1000000, 1);
    witness(UINT64_C(50000000), 3);
    step(1, 1);
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_common_time(hal_time_us(), &common));
    TEST_ASSERT_GREATER_THAN_UINT64(UINT64_C(49000000), common);
}

static void test_readonly_witness_responds_without_creating_a_clock_or_changing_authority(void)
{
    uint8_t query[8];
    put(query, UINT64_C(0x0123456789abcdef), 8);
    inject(svc(20, node, 203, 1), query, 8, 7);
    can_bridge_round();
    collect();
    TEST_ASSERT_EQUAL(24, answerLen);
    TEST_ASSERT_EQUAL_MEMORY(query, answer, 8);
    TEST_ASSERT_EQUAL_UINT64(100, u64(answer + 8, 8));
    TEST_ASSERT_EQUAL_UINT64(0, u64(answer + 16, 7));
    TEST_ASSERT_EQUAL(0, answer[23]);
    TEST_ASSERT_EQUAL(0, syncCount);
}

static void test_bad_nonce_consumes_no_epoch_and_retries_with_a_new_challenge(void)
{
    usb(sbb_Frame_hello_tag);
    heartbeat(20, 0);
    advance(3000000, 1);
    uint64_t challenge = u64(question, 8);
    uint8_t response[24] = {0};
    put(response, challenge + 1, 8);
    put(response + 8, 220, 8);
    put(response + 16, 90000000, 7);
    response[23] = 1;
    inject(svc(20, node, 203, 0), response, 24, questionTid);
    uint64_t common;
    TEST_ASSERT_EQUAL(HAL_BUSY, can_bridge_common_time(hal_time_us(), &common));
    advance(100000, 1);
    TEST_ASSERT_GREATER_THAN_UINT64(challenge, u64(question, 8));
    witness(90000000, 1);
    step(1, 1);
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_common_time(hal_time_us(), &common));
    TEST_ASSERT_GREATER_THAN_UINT64(89000000, common);
}

static void test_both_observed_unmapped_peers_must_reply_before_epoch_creation(void)
{
    usb(sbb_Frame_hello_tag);
    heartbeat(20, 0);
    heartbeat(30, 0);
    advance(3000000, 1);
    TEST_ASSERT_EQUAL(20, questionNode);
    witness(0, 0);
    step(1, 1);
    TEST_ASSERT_EQUAL(0, syncCount);
    advance(100000, 1);
    TEST_ASSERT_EQUAL(30, questionNode);
    witness(0, 0);
    step(1, 1);
    TEST_ASSERT_EQUAL(1, syncCount);
}

static void tunnel(unsigned tag)
{
    memset(&request, 0, sizeof request);
    request.request_id = ++request_id;
    request.which_body = tag;
    if (tag == sbb_Frame_hello_tag)
    {
        request.body.hello.protocol_version = 1;
    }
    uint8_t bytes[600];
    uint16_t size;
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_encode(&request, bytes, sizeof bytes, &size));
    TEST_ASSERT_EQUAL(ERR_OK, flow_channel_on_tunnel(20, bytes, size));
}

static void test_virtual_can_flow_endpoint_never_becomes_a_clock_master(void)
{
    tunnel(sbb_Frame_hello_tag);
    uint8_t linked;
    flow_channel_linked(&linked);
    TEST_ASSERT_TRUE(linked);
    TEST_ASSERT_FALSE(flow_channel_gateway_linked());

    for (unsigned i = 0; i < 40; i++)
    {
        simAdvanceUs(100000);
        tunnel(sbb_Frame_ping_tag);
        flow_channel_round();
        can_bridge_round();
        collect();
    }
    flow_channel_linked(&linked);
    TEST_ASSERT_TRUE(linked);
    TEST_ASSERT_EQUAL(0, syncCount);
    uint64_t common;
    TEST_ASSERT_EQUAL(HAL_BUSY, can_bridge_common_time(hal_time_us(), &common));
}

static void test_unequal_boots_translate_received_origin_and_published_wire_time(void)
{
    simAdvanceUs(10000000);
    uint8_t stamp[7] = {0};
    inject(msg(2, 7168), stamp, 7, 0);
    simAdvanceUs(500000);
    put(stamp, 1000000, 7);
    inject(msg(2, 7168), stamp, 7, 1);
    uint64_t common;
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_common_time(hal_time_us(), &common));
    TEST_ASSERT_EQUAL_UINT64(1500000, common);
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_bind_source(3, 20));
    TEST_ASSERT_EQUAL(ERR_OK,
                      internal_bus_declare(
                          0x200, TOPIC_KIND_VALUE, TOPIC_FORMAT_INT, 0, OWNER_CAN, 100, 0, NULL));
    internal_bus_set_sharing(0x200, TOPIC_ROLE_RECEIVED, 7);
    internal_bus_set_received(0x200, 3);
    can_bridge_listen(7, 0x200);
    proveSource(20);
    uint8_t value[7] = {
        31,
        0,
        0,
        0,
        QUALITY_GOOD,
        0x78,
        0x05,
    };
    inject(msg(20, 1007), value, 7, 0);
    uint8_t read[8];
    uint8_t len;
    uint64_t origin;
    Quality quality;
    internal_bus_read(0x200, read, &len, &origin, &quality);
    TEST_ASSERT_EQUAL(31, read[0]);
    TEST_ASSERT_EQUAL_UINT64(10400000, origin);
    TEST_ASSERT_EQUAL(QUALITY_GOOD, quality);
    internal_bus_declare(0x201, TOPIC_KIND_VALUE, TOPIC_FORMAT_INT, 0, OWNER_FLOW, 100, 0, NULL);
    internal_bus_set_sharing(0x201, TOPIC_ROLE_PUBLISHED, 8);
    uint32_t bits = 42;
    internal_bus_publish(0x201, OWNER_FLOW, (uint8_t *)&bits, 4);
    can_bridge_round();
    CanFrame f;
    unsigned seen = 0;

    while (simCanTake(&f))
    {
        if (!(f.id & (1u << 25)) && ((f.id >> 8) & 8191) == 1008)
        {
            seen++;
            TEST_ASSERT_EQUAL(1500, f.data[5] | ((unsigned)f.data[6] << 8));
        }
    }
    TEST_ASSERT_EQUAL(1, seen);
    simAdvanceUs(2000000);
    value[0] = 32;
    value[5] = 0x48;
    value[6] = 0x0d;
    inject(msg(20, 1007), value, 7, 1);
    internal_bus_read(0x200, read, &len, &origin, &quality);
    TEST_ASSERT_EQUAL(32, read[0]);
    TEST_ASSERT_EQUAL_UINT64(12400000, origin);
    TEST_ASSERT_EQUAL(QUALITY_STALE, quality);
}

static void test_standard_master_info_reports_monotonic_system_with_unknown_accuracy(void)
{
    uint8_t empty = 0;
    inject(svc(20, node, 510, 1), &empty, 0, 9);
    can_bridge_round();
    collect();
    TEST_ASSERT_GREATER_OR_EQUAL(5, answerLen);
    TEST_ASSERT_EQUAL_HEX32(0x7f800000, (uint32_t)u64(answer, 4));
    TEST_ASSERT_EQUAL(0, answer[4] & 15);
}

static void test_all_can_node_witnesses_do_not_consume_application_tx_sessions(void)
{
    usb(sbb_Frame_hello_tag);

    for (unsigned peer = 1; peer <= 125; peer++)
    {
        if (peer != node)
        {
            heartbeat((uint8_t)peer, 0);
        }
    }
    advance(3000000, 1);
    unsigned count = 0;

    for (unsigned peer = 1; peer <= 125; peer++)
    {
        if (peer != node)
        {
            TEST_ASSERT_EQUAL(peer, questionNode);
            TEST_ASSERT_EQUAL((uint8_t)(count & 31), questionTid);
            witness(0, 0);
            count++;
            if (count < 124)
            {
                advance(100000, 1);
            }
        }
    }
    step(1, 1);
    TEST_ASSERT_EQUAL(1, syncCount);
    uint8_t payload = 7;

    for (unsigned i = 0; i < 192; i++)
    {
        TEST_ASSERT_EQUAL(ERR_OK, can_bridge_publish((uint16_t)(3000 + i), 4, &payload, 1));
        can_bridge_round();
        collect();
    }
    TEST_ASSERT_EQUAL(124, questionCount);
}

static void test_unanswered_peer_does_not_starve_a_surviving_mapped_witness(void)
{
    usb(sbb_Frame_hello_tag);
    heartbeat(20, 0);
    heartbeat(30, 0);
    advance(3000000, 1);
    TEST_ASSERT_EQUAL(20, questionNode);
    advance(200000, 1);
    TEST_ASSERT_EQUAL(30, questionNode);
    witness(90000000, 1);
    step(1, 1);
    uint64_t common;
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_common_time(hal_time_us(), &common));
    TEST_ASSERT_GREATER_THAN_UINT64(89000000, common);
}

static void unused(uint8_t source, const uint8_t *bytes, uint16_t size, uint8_t tid)
{
    (void)source;
    (void)bytes;
    (void)size;
    (void)tid;
    TEST_FAIL_MESSAGE("reserved clock service was replaced");
}

static void test_clock_ports_cannot_be_replaced_or_share_the_private_query_stream(void)
{
    uint8_t bytes[8] = {0};
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, can_bridge_publish(7168, 3, bytes, 7));
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, can_bridge_unsubscribe(7168));
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, can_bridge_serve(203, 9, unused));
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, can_bridge_serve(510, 1, unused));
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, can_bridge_request(20, 203, 3, bytes, 8, 100, unused));
}

static void test_old_pending_sample_is_not_retimed_or_wrapped_into_a_future_sample(void)
{
    internal_bus_declare(0x200, TOPIC_KIND_VALUE, TOPIC_FORMAT_INT, 0, OWNER_FLOW, 60000, 0, NULL);
    internal_bus_set_sharing(0x200, TOPIC_ROLE_PUBLISHED, 7);
    uint32_t value = 31;
    internal_bus_publish(0x200, OWNER_FLOW, (uint8_t *)&value, 4);
    can_bridge_round();
    collect();
    simAdvanceUs(39500000);
    uint8_t stamp[7] = {0};
    inject(msg(2, 7168), stamp, 7, 0);
    simAdvanceUs(500000);
    put(stamp, 39500000, 7);
    inject(msg(2, 7168), stamp, 7, 1);
    can_bridge_round();
    CanFrame f;

    while (simCanTake(&f))
    {
        TEST_ASSERT_NOT_EQUAL(1007, (f.id >> 8) & 8191);
    }
    value = 32;
    internal_bus_publish(0x200, OWNER_FLOW, (uint8_t *)&value, 4);
    can_bridge_round();
    unsigned count = 0;

    while (simCanTake(&f))
    {
        if (!(f.id & (1u << 25)) && ((f.id >> 8) & 8191) == 1007)
        {
            count++;
            TEST_ASSERT_EQUAL(32, f.data[0]);
            TEST_ASSERT_EQUAL(40000, f.data[5] | ((unsigned)f.data[6] << 8));
        }
    }
    TEST_ASSERT_EQUAL(1, count);
}

static void test_received_timestamp_expands_at_original_rx_not_late_queue_processing_time(void)
{
    simAdvanceUs(500000);
    uint8_t stamp[7] = {0};
    inject(msg(2, 7168), stamp, 7, 0);
    simAdvanceUs(500000);
    put(stamp, 500000, 7);
    inject(msg(2, 7168), stamp, 7, 1);
    can_bridge_bind_source(3, 20);
    internal_bus_declare(0x200, TOPIC_KIND_VALUE, TOPIC_FORMAT_INT, 0, OWNER_CAN, 100, 0, NULL);
    internal_bus_set_sharing(0x200, TOPIC_ROLE_RECEIVED, 7);
    internal_bus_set_received(0x200, 3);
    can_bridge_listen(7, 0x200);
    proveSource(20);
    uint8_t sample[7] = {
        31,
        0,
        0,
        0,
        QUALITY_GOOD,
        0x84,
        0x03,
    };
    inject(msg(20, 1007), sample, 7, 0);
    CanFrame f = {.id = (3u << 26) | (3u << 21) | (1007u << 8) | 20,
                  .len = 8,
                  .timestamp_us = hal_time_us() + 1,
                  .data = {99, 0, 0, 0, QUALITY_GOOD, 0x84, 0x03, 0xe1}};
    simAdvanceUs(39000000);
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_on_frame(&f));
    can_bridge_round();
    uint8_t bytes[8];
    uint8_t len;
    uint64_t origin;
    Quality quality;
    internal_bus_read(0x200, bytes, &len, &origin, &quality);
    TEST_ASSERT_EQUAL(31, bytes[0]);
    TEST_ASSERT_EQUAL_UINT64(900000, origin);
    TEST_ASSERT_EQUAL(QUALITY_UNREACHABLE, quality);
    /* The mapping still expands relative to original RX. An expired source lease
     * cannot use that arithmetic fact to deliver an unproved old packet. */
    uint8_t fresh;
    TEST_ASSERT_EQUAL(ERR_OK, can_clock_network_origin(900, 1000000, &origin, &fresh));
    TEST_ASSERT_EQUAL_UINT64(900000, origin);
}

static void test_old_queued_frame_cannot_enter_a_rebound_source_lifetime(void)
{
    simAdvanceUs(500000);
    uint8_t stamp[7] = {0};
    inject(msg(2, 7168), stamp, 7, 0);
    simAdvanceUs(500000);
    put(stamp, 500000, 7);
    inject(msg(2, 7168), stamp, 7, 1);
    can_bridge_bind_source(3, 20);
    internal_bus_declare(0x200, TOPIC_KIND_VALUE, TOPIC_FORMAT_INT, 0, OWNER_CAN, 100, 0, NULL);
    internal_bus_set_sharing(0x200, TOPIC_ROLE_RECEIVED, 7);
    internal_bus_set_received(0x200, 3);
    can_bridge_listen(7, 0x200);
    proveSource(20);
    uint8_t sample[7] = {
        31,
        0,
        0,
        0,
        QUALITY_GOOD,
        0xe8,
        0x03,
    };
    inject(msg(20, 1007), sample, 7, 0);
    CanFrame old = {.id = (3u << 26) | (3u << 21) | (1007u << 8) | 20,
                    .len = 8,
                    .timestamp_us = hal_time_us(),
                    .data = {99, 0, 0, 0, QUALITY_GOOD, 0xe8, 0x03, 0xe1}};
    simAdvanceUs(1000);
    can_bridge_unbind_source(3);
    can_bridge_bind_source(3, 20);
    proveSource(20);
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_on_frame(&old));
    uint8_t bytes[8];
    uint8_t len;
    uint64_t origin;
    Quality quality;
    internal_bus_read(0x200, bytes, &len, &origin, &quality);
    TEST_ASSERT_EQUAL(31, bytes[0]);
    TEST_ASSERT_EQUAL(QUALITY_UNREACHABLE, quality);
    sample[0] = 32;
    sample[5] = 0xe9;
    inject(msg(20, 1007), sample, 7, 2);
    internal_bus_read(0x200, bytes, &len, &origin, &quality);
    TEST_ASSERT_EQUAL(32, bytes[0]);
    TEST_ASSERT_EQUAL(QUALITY_GOOD, quality);
}

static void
test_isolated_owner_reconciles_a_later_observed_witness_without_retiming_pending_samples(void)
{
    usb(sbb_Frame_hello_tag);
    advance(3000000, 1);
    uint64_t before;
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_common_time(hal_time_us(), &before));
    heartbeat(20, 0);
    step(1, 1);
    TEST_ASSERT_EQUAL(20, questionNode);
    internal_bus_declare(0x200, TOPIC_KIND_VALUE, TOPIC_FORMAT_INT, 0, OWNER_FLOW, 100, 0, NULL);
    internal_bus_set_sharing(0x200, TOPIC_ROLE_PUBLISHED, 7);
    uint64_t sampled = hal_time_us();
    uint32_t value = 71;
    internal_bus_publish(0x200, OWNER_FLOW, (uint8_t *)&value, 4);
    witness(90000000, 1);
    step(1, 1);
    uint64_t common;
    uint64_t origin;
    uint8_t fresh;
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_common_time(hal_time_us(), &common));
    TEST_ASSERT_GREATER_THAN_UINT64(before, common);
    TEST_ASSERT_EQUAL(HAL_BUSY, can_bridge_origin_time(3000, &origin, &fresh));
    TEST_ASSERT_EQUAL(0, app_count);
    advance(3100000, 1);
    TEST_ASSERT_EQUAL(0, app_count);
    advance(100000, 1);
    TEST_ASSERT_EQUAL(1, app_count);
    TEST_ASSERT_EQUAL(71, appValue);
    TEST_ASSERT_EQUAL((uint16_t)90000, appWire);
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_origin_time((uint16_t)90000, &origin, &fresh));
    TEST_ASSERT_EQUAL_UINT64(sampled, origin);
}

static void test_mapped_owner_does_not_adopt_an_older_witness_epoch(void)
{
    usb(sbb_Frame_hello_tag);
    advance(3000000, 1);
    heartbeat(20, 0);
    step(1, 1);
    uint64_t before;
    uint64_t after;
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_common_time(hal_time_us(), &before));
    witness(1000000, 1);
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_common_time(hal_time_us(), &after));
    TEST_ASSERT_EQUAL_UINT64(before, after);
}

static void test_forward_clock_discontinuity_cannot_reinterpret_an_old_queued_rx_packet(void)
{
    uint8_t stamp[7] = {0};
    simAdvanceUs(500000);
    inject(msg(20, 7168), stamp, 7, 0);
    simAdvanceUs(500000);
    put(stamp, 500000, 7);
    inject(msg(20, 7168), stamp, 7, 1);
    can_bridge_bind_source(3, 20);
    internal_bus_declare(0x200, TOPIC_KIND_VALUE, TOPIC_FORMAT_INT, 0, OWNER_CAN, 100, 0, NULL);
    internal_bus_set_sharing(0x200, TOPIC_ROLE_RECEIVED, 7);
    internal_bus_set_received(0x200, 3);
    can_bridge_listen(7, 0x200);
    proveSource(20);
    uint8_t sample[7] = {
        31,
        0,
        0,
        0,
        QUALITY_GOOD,
        0xe8,
        0x03,
    };
    inject(msg(20, 1007), sample, 7, 0);
    CanFrame old = {.id = (3u << 26) | (3u << 21) | (1007u << 8) | 20,
                    .len = 8,
                    .timestamp_us = hal_time_us() + 1000,
                    .data = {99, 0, 0, 0, QUALITY_GOOD, 0xe9, 0x03, 0xe1}};
    simAdvanceUs(500000);
    put(stamp, 90000000, 7);
    inject(msg(20, 7168), stamp, 7, 2);
    uint64_t origin;
    uint8_t fresh;
    TEST_ASSERT_EQUAL(HAL_BUSY, can_bridge_origin_time(2600, &origin, &fresh));
    simAdvanceUs(3200000);
    proveSource(20);
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_on_frame(&old));
    uint8_t bytes[8];
    uint8_t len;
    Quality quality;
    internal_bus_read(0x200, bytes, &len, &origin, &quality);
    TEST_ASSERT_EQUAL(31, bytes[0]);
    sample[0] = 32;
    uint16_t wire = (uint16_t)93700;
    sample[5] = (uint8_t)wire;
    sample[6] = (uint8_t)(wire >> 8);
    inject(msg(20, 1007), sample, 7, 2);
    internal_bus_read(0x200, bytes, &len, &origin, &quality);
    TEST_ASSERT_EQUAL(32, bytes[0]);
    TEST_ASSERT_EQUAL_UINT64(4700000, origin);
}

static void receiveFixture(void)
{
    simAdvanceUs(500000);
    uint8_t stamp[7] = {0};
    inject(msg(2, 7168), stamp, 7, 0);
    simAdvanceUs(500000);
    put(stamp, 500000, 7);
    inject(msg(2, 7168), stamp, 7, 1);
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_bind_source(3, 20));
    internal_bus_declare(0x200, TOPIC_KIND_VALUE, TOPIC_FORMAT_INT, 0, OWNER_CAN, 100, 0, NULL);
    internal_bus_set_sharing(0x200, TOPIC_ROLE_RECEIVED, 7);
    internal_bus_set_received(0x200, 3);
    can_bridge_listen(7, 0x200);
    proveSource(20);
    uint8_t sample[7] = {
        31,
        0,
        0,
        0,
        QUALITY_GOOD,
        0xe8,
        0x03,
    };
    inject(msg(20, 1007), sample, 7, 0);
}

static void test_future_rx_timestamp_is_rejected_without_overwriting_the_last_value(void)
{
    receiveFixture();
    uint64_t origin;
    uint8_t fresh;
    TEST_ASSERT_EQUAL(COM_INVALID_MESSAGE, can_bridge_origin_time(2000, &origin, &fresh));
    uint8_t sample[7] = {
        99,
        0,
        0,
        0,
        QUALITY_GOOD,
        0xd0,
        0x07,
    };
    inject(msg(20, 1007), sample, 7, 1);
    uint8_t bytes[8];
    uint8_t len;
    Quality quality;
    internal_bus_read(0x200, bytes, &len, &origin, &quality);
    TEST_ASSERT_EQUAL(31, bytes[0]);
    TEST_ASSERT_EQUAL_UINT64(1000000, origin);
    /* The bounded snapshot uncertainty is retained, not silently retimestamped.
     * A future origin within100ms is explicitly uncertain rather than GOOD. */
    sample[0] = 32;
    sample[5] = 0x4c;
    sample[6] = 0x04;
    inject(msg(20, 1007), sample, 7, 2);
    internal_bus_read(0x200, bytes, &len, &origin, &quality);
    TEST_ASSERT_EQUAL(32, bytes[0]);
    TEST_ASSERT_EQUAL_UINT64(1100000, origin);
    TEST_ASSERT_EQUAL(QUALITY_STALE, quality);
    sample[0] = 99;
    sample[5] = 0x4d;
    inject(msg(20, 1007), sample, 7, 3);
    internal_bus_read(0x200, bytes, &len, &origin, &quality);
    TEST_ASSERT_EQUAL(32, bytes[0]);
}

static void test_future_rx_check_uses_original_reception_even_if_processing_is_late(void)
{
    receiveFixture();
    CanFrame queued = {.id = (3u << 26) | (3u << 21) | (1007u << 8) | 20,
                       .len = 8,
                       .timestamp_us = hal_time_us() + 1,
                       .data = {99, 0, 0, 0, QUALITY_GOOD, 0xd0, 0x07, 0xe1}};
    simAdvanceUs(2000000);
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_on_frame(&queued));
    uint8_t bytes[8];
    uint8_t len;
    uint64_t origin;
    Quality quality;
    internal_bus_read(0x200, bytes, &len, &origin, &quality);
    TEST_ASSERT_EQUAL(31, bytes[0]);
    TEST_ASSERT_EQUAL_UINT64(1000000, origin);
}

static void test_future_bound_survives_ms_rollover_and_exact_microsecond_edge(void)
{
    simAdvanceUs(499999);
    uint8_t stamp[7] = {0};
    inject(msg(2, 7168), stamp, 7, 0);
    simAdvanceUs(500000);
    put(stamp, 499999, 7);
    inject(msg(2, 7168), stamp, 7, 1);
    uint64_t origin;
    uint8_t fresh;
    TEST_ASSERT_EQUAL(COM_INVALID_MESSAGE,
                      can_bridge_origin_time(1100, &origin, &fresh)); /*100001us*/
    simAdvanceUs(1);
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_origin_time(1100, &origin, &fresh));
    TEST_ASSERT_FALSE(fresh);
    TEST_ASSERT_EQUAL_UINT64(1100000, origin);
    simAdvanceUs(64535000); /*65535ms, one millisecond before16-bit wrap*/
    TEST_ASSERT_EQUAL(COM_INVALID_MESSAGE,
                      can_bridge_origin_time((uint16_t)65736, &origin, &fresh));
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_origin_time((uint16_t)65635, &origin, &fresh));
    TEST_ASSERT_EQUAL_UINT64(65635000, origin);
}

static void test_future_event_is_not_delivered_and_bounded_uncertainty_is_stale(void)
{
    receiveFixture();
    internal_bus_declare(0x201, TOPIC_KIND_EVENT, TOPIC_FORMAT_INT, 0, OWNER_CAN, 100, 0, NULL);
    internal_bus_set_sharing(0x201, TOPIC_ROLE_RECEIVED, 8);
    internal_bus_set_received(0x201, 3);
    can_bridge_listen(8, 0x201);
    uint8_t event[7] = {
        4,
        33,
        0,
        0,
        0,
        0xe8,
        0x03,
    };
    inject(msg(20, 1008), event, 7, 0);
    event[1] = 99;
    event[5] = 0xd0;
    event[6] = 0x07;
    inject(msg(20, 1008), event, 7, 1);
    uint8_t bytes[8];
    uint8_t len;
    uint64_t origin;
    Quality quality;
    internal_bus_read(0x201, bytes, &len, &origin, &quality);
    TEST_ASSERT_EQUAL(33, bytes[0]);
    TEST_ASSERT_EQUAL_UINT64(1000000, origin);
    event[1] = 34;
    event[5] = 0x4c;
    event[6] = 0x04;
    inject(msg(20, 1008), event, 7, 2);
    internal_bus_read(0x201, bytes, &len, &origin, &quality);
    TEST_ASSERT_EQUAL(34, bytes[0]);
    TEST_ASSERT_EQUAL_UINT64(1100000, origin);
    TEST_ASSERT_EQUAL(QUALITY_STALE, quality);
}

static void test_unproved_sender_cannot_alias_another_time_domain_as_a_fresh_value(void)
{
    simAdvanceUs(500000);
    uint8_t stamp[7] = {0};
    inject(msg(2, 7168), stamp, 7, 0);
    simAdvanceUs(500000);
    put(stamp, 66036000, 7);
    inject(msg(2, 7168), stamp, 7, 1);
    uint64_t common;
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_common_time(hal_time_us(), &common));
    TEST_ASSERT_EQUAL_UINT64(66536000, common);
    can_bridge_bind_source(3, 20);
    internal_bus_declare(0x200, TOPIC_KIND_VALUE, TOPIC_FORMAT_INT, 0, OWNER_CAN, 100, 0, NULL);
    internal_bus_set_sharing(0x200, TOPIC_ROLE_RECEIVED, 7);
    internal_bus_set_received(0x200, 3);
    can_bridge_listen(7, 0x200);
    /* The sender's boot-relative1s aliases the receiver's66.536s exactly.
     * A bound node number and plausible16-bit stamp are not clock proof. */
    uint8_t sample[7] = {
        99,
        0,
        0,
        0,
        QUALITY_GOOD,
        0xe8,
        0x03,
    };
    inject(msg(20, 1007), sample, 7, 0);
    uint8_t bytes[8];
    uint8_t len;
    uint64_t origin;
    Quality quality;
    internal_bus_read(0x200, bytes, &len, &origin, &quality);
    TEST_ASSERT_EQUAL(0, len);
    TEST_ASSERT_NOT_EQUAL(QUALITY_GOOD, quality);
}

static void test_full_snapshot_rejects_mismatched_domain_and_fences_old_rx_after_alignment(void)
{
    simAdvanceUs(500000);
    uint8_t stamp[7] = {0};
    inject(msg(2, 7168), stamp, 7, 0);
    simAdvanceUs(500000);
    put(stamp, 66036000, 7);
    inject(msg(2, 7168), stamp, 7, 1);
    can_bridge_bind_source(3, 20);
    internal_bus_declare(0x200, TOPIC_KIND_VALUE, TOPIC_FORMAT_INT, 0, OWNER_CAN, 100, 0, NULL);
    internal_bus_set_sharing(0x200, TOPIC_ROLE_RECEIVED, 7);
    internal_bus_set_received(0x200, 3);
    can_bridge_listen(7, 0x200);
    uint8_t wrong[8] = {0};
    put(wrong, 1000000, 7);
    wrong[7] = 1;
    inject(msg(20, 2000), wrong, 8, domainTid++ & 31);
    uint8_t sample[7] = {
        99,
        0,
        0,
        0,
        QUALITY_GOOD,
        0xe8,
        0x03,
    };
    inject(msg(20, 1007), sample, 7, 0);
    uint8_t bytes[8];
    uint8_t len;
    uint64_t origin;
    Quality quality;
    internal_bus_read(0x200, bytes, &len, &origin, &quality);
    TEST_ASSERT_EQUAL(0, len);
    CanFrame old = {.id = (3u << 26) | (3u << 21) | (1007u << 8) | 20,
                    .len = 8,
                    .timestamp_us = hal_time_us() + 1,
                    .data = {99, 0, 0, 0, QUALITY_GOOD, 0xe8, 0x03, 0xe1}};
    simAdvanceUs(2000);
    proveSource(20);
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_on_frame(&old));
    internal_bus_read(0x200, bytes, &len, &origin, &quality);
    TEST_ASSERT_EQUAL(0, len);
    sample[0] = 32;
    sample[5] = 0xea;
    inject(msg(20, 1007), sample, 7, 2);
    internal_bus_read(0x200, bytes, &len, &origin, &quality);
    TEST_ASSERT_EQUAL(32, bytes[0]);
    TEST_ASSERT_EQUAL_UINT64(1002000, origin);
}

static void test_source_lease_expires_at_three_seconds_and_fresh_proof_restores_delivery(void)
{
    receiveFixture();
    simAdvanceUs(2999000);
    uint8_t sample[7] = {
        32,
        0,
        0,
        0,
        QUALITY_GOOD,
        0x9f,
        0x0f,
    };
    inject(msg(20, 1007), sample, 7, 1);
    uint8_t bytes[8];
    uint8_t len;
    uint64_t origin;
    Quality quality;
    internal_bus_read(0x200, bytes, &len, &origin, &quality);
    TEST_ASSERT_EQUAL(32, bytes[0]);
    simAdvanceUs(1000);
    sample[0] = 99;
    sample[5] = 0xa0;
    inject(msg(20, 1007), sample, 7, 2);
    internal_bus_read(0x200, bytes, &len, &origin, &quality);
    TEST_ASSERT_EQUAL(32, bytes[0]);
    proveSource(20);
    sample[0] = 33;
    inject(msg(20, 1007), sample, 7, 3);
    internal_bus_read(0x200, bytes, &len, &origin, &quality);
    TEST_ASSERT_EQUAL(33, bytes[0]);
    TEST_ASSERT_EQUAL_UINT64(4000000, origin);
}

static void test_expired_proof_retires_cached_quality_and_previously_captured_bus_scope(void)
{
    receiveFixture();
    Topic topic;
    ReceivedTopic old;
    internal_bus_sharing_state(0x200, &topic, &old.program_epoch, &old.sharing_version);
    old.source_board = 3;
    old.can_channel = 7;
    simAdvanceUs(3000000);
    can_receive_round();
    uint8_t bytes[8];
    uint8_t len;
    uint64_t origin;
    Quality quality;
    internal_bus_read(0x200, bytes, &len, &origin, &quality);
    TEST_ASSERT_EQUAL(QUALITY_UNREACHABLE, quality);
    uint8_t sample[7] = {
        99,
        0,
        0,
        0,
        QUALITY_GOOD,
        0xa0,
        0x0f,
    };
    TEST_ASSERT_EQUAL(
        PRG_STATE_NOT_ALLOWED,
        internal_bus_publish_received(0x200, &old, sample, 4, hal_time_us(), QUALITY_GOOD));
    proveSource(20);
    sample[0] = 33;
    inject(msg(20, 1007), sample, 7, 3);
    internal_bus_read(0x200, bytes, &len, &origin, &quality);
    TEST_ASSERT_EQUAL(33, bytes[0]);
}

static void test_new_proof_before_expiry_maintenance_cannot_be_invalidated_later(void)
{
    receiveFixture();
    simAdvanceUs(3000000);
    uint8_t sample[7] = {
        99,
        0,
        0,
        0,
        QUALITY_GOOD,
        0xa0,
        0x0f,
    };
    inject(msg(20, 1007), sample, 7, 1); /* sweep expires the old proof */
    proveSource(20);
    sample[0] = 33;
    inject(msg(20, 1007), sample, 7, 2);
    can_receive_round();
    uint8_t bytes[8];
    uint8_t len;
    uint64_t origin;
    Quality quality;
    internal_bus_read(0x200, bytes, &len, &origin, &quality);
    TEST_ASSERT_EQUAL(33, bytes[0]);
    TEST_ASSERT_NOT_EQUAL(QUALITY_UNREACHABLE, quality);
}

static void test_compact_lease_timestamp_cannot_become_fresh_again_after_65536ms(void)
{
    receiveFixture();
    simAdvanceUs(65536000);
    uint8_t sample[7] = {
        99,
        0,
        0,
        0,
        QUALITY_GOOD,
        0xe8,
        0x03,
    };
    inject(msg(20, 1007), sample, 7, 1);
    uint8_t bytes[8];
    uint8_t len;
    uint64_t origin;
    Quality quality;
    internal_bus_read(0x200, bytes, &len, &origin, &quality);
    TEST_ASSERT_EQUAL(31, bytes[0]);
    TEST_ASSERT_EQUAL_UINT64(1000000, origin);
}

static void test_unstable_domain_revokes_bus_scope_until_a_stable_matching_snapshot(void)
{
    receiveFixture();
    Topic topic;
    ReceivedTopic old;
    internal_bus_sharing_state(0x200, &topic, &old.program_epoch, &old.sharing_version);
    old.source_board = 3;
    old.can_channel = 7;
    uint8_t domain[8] = {0};
    put(domain, hal_time_us(), 7);
    inject(msg(20, 2000), domain, 8, domainTid++ & 31);
    uint8_t sample[7] = {
        99,
        0,
        0,
        0,
        QUALITY_GOOD,
        0xe8,
        0x03,
    };
    inject(msg(20, 1007), sample, 7, 1);
    uint8_t bytes[8];
    uint8_t len;
    uint64_t origin;
    Quality quality;
    internal_bus_read(0x200, bytes, &len, &origin, &quality);
    TEST_ASSERT_EQUAL(31, bytes[0]);
    TEST_ASSERT_EQUAL(
        PRG_STATE_NOT_ALLOWED,
        internal_bus_publish_received(0x200, &old, sample, 4, hal_time_us(), QUALITY_GOOD));
    proveSource(20);
    sample[0] = 32;
    inject(msg(20, 1007), sample, 7, 2);
    internal_bus_read(0x200, bytes, &len, &origin, &quality);
    TEST_ASSERT_EQUAL(32, bytes[0]);
}

static void test_small_phase_steps_cannot_bypass_the_cumulative_domain_fence(void)
{
    simAdvanceUs(500000);
    uint8_t stamp[7] = {0};
    inject(msg(2, 7168), stamp, 7, 0);
    simAdvanceUs(500000);
    put(stamp, 500000, 7);
    inject(msg(2, 7168), stamp, 7, 1);
    simAdvanceUs(500000);
    put(stamp, 1050000, 7);
    inject(msg(2, 7168), stamp, 7, 2);
    simAdvanceUs(500000);
    put(stamp, 1600000, 7);
    inject(msg(2, 7168), stamp, 7, 3);
    uint64_t origin;
    uint8_t fresh;
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_origin_time(2100, &origin, &fresh));
    simAdvanceUs(500000);
    put(stamp, 2150000, 7);
    inject(msg(2, 7168), stamp, 7, 4);
    TEST_ASSERT_EQUAL(HAL_BUSY, can_bridge_origin_time(2650, &origin, &fresh));
    simAdvanceUs(3200000);
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_origin_time(5850, &origin, &fresh));
    TEST_ASSERT_EQUAL_UINT64(5700000, origin);
}

static void test_domain_builtin_cannot_be_replaced_or_published_by_public_callers(void)
{
    uint8_t bytes[9] = {0};
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, can_bridge_publish(2000, 1, bytes, 8));
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, can_bridge_subscribe(2000, 9, unused));
    TEST_ASSERT_EQUAL(SYS_INVALID_VALUE, can_bridge_unsubscribe(2000));
    receiveFixture(); /* Reserved bits cannot revoke or renew the valid proof. */
    uint8_t bad[8] = {0};
    put(bad, hal_time_us(), 7);
    bad[7] = 0x80;
    inject(msg(20, 2000), bad, 8, domainTid++ & 31);
    uint8_t sample[7] = {
        32,
        0,
        0,
        0,
        QUALITY_GOOD,
        0xe8,
        0x03,
    };
    inject(msg(20, 1007), sample, 7, 1);
    uint8_t out[8];
    uint8_t len;
    uint64_t origin;
    Quality quality;
    internal_bus_read(0x200, out, &len, &origin, &quality);
    TEST_ASSERT_EQUAL(32, out[0]);
}

static void test_late_old_proof_callback_cannot_revoke_a_newer_source_lifetime(void)
{
    receiveFixture();
    simAdvanceUs(2000);
    proveSource(20);
    TEST_ASSERT_EQUAL(ERR_OK, can_receive_clock_domain(20, 0, 999999));
    TEST_ASSERT_EQUAL(ERR_OK, can_receive_clock_domain(20, 0, 1000000));
    uint8_t sample[7] = {
        32,
        0,
        0,
        0,
        QUALITY_GOOD,
        0xea,
        0x03,
    };
    inject(msg(20, 1007), sample, 7, 1);
    uint8_t out[8];
    uint8_t len;
    uint64_t origin;
    Quality quality;
    internal_bus_read(0x200, out, &len, &origin, &quality);
    TEST_ASSERT_EQUAL(32, out[0]);
    TEST_ASSERT_EQUAL_UINT64(1002000, origin);
}

static void test_node_conflict_and_reassignment_quarantine_data_without_resetting_common_time(void)
{
    usb(sbb_Frame_hello_tag);
    advance(3500000, 1);
    TEST_ASSERT_TRUE(can_clock_network_ready());
    uint8_t old = node;
    uint64_t before;
    uint64_t after;
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_common_time(hal_time_us(), &before));
    heartbeat(node, 0);
    TEST_ASSERT_FALSE(can_clock_network_ready());
    step(1, 1);
    TEST_ASSERT_EQUAL(0, probeSeen);
    advance(100000, 1);
    TEST_ASSERT_GREATER_THAN(0, probeSeen);
    TEST_ASSERT_EQUAL(old, probeTarget);
    TEST_ASSERT_NOT_EQUAL(old, probeSource);
    uavcan_node_GetInfo_Response_1_0 info = {0};
    info.unique_id[15] = 1;
    info.name.count = 1;
    info.name.elements[0] = 'x';
    uint8_t bytes[600];
    size_t n = sizeof bytes;
    TEST_ASSERT_EQUAL(0, uavcan_node_GetInfo_Response_1_0_serialize_(&info, bytes, &n));
    inject(svc(old, probeSource, 430, 0), bytes, (unsigned)n, probeTid);
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_node_id(&node));
    TEST_ASSERT_NOT_EQUAL(old, node);
    step(1, 1);
    TEST_ASSERT_FALSE(can_clock_network_ready());
    uint64_t origin;
    uint8_t fresh;
    TEST_ASSERT_EQUAL(HAL_BUSY,
                      can_bridge_origin_time((uint16_t)(hal_time_us() / 1000), &origin, &fresh));
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_common_time(hal_time_us(), &after));
    TEST_ASSERT_EQUAL_UINT64(before + 100002, after);
    advance(3200000, 1);
    TEST_ASSERT_TRUE(can_clock_network_ready());
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_common_time(hal_time_us(), &after));
    TEST_ASSERT_EQUAL_UINT64(before + 3300002, after);
}

/* Actual Cyphal multi-frame bytes, crossing a source clock-proof lifetime.
 * CRC and first/last fragment timestamps are independent wire inputs; no
 * receiver state or Bus value is set by the fixture. */
static void partialEventLifetime(unsigned transition)
{
    receiveFixture();
    TEST_ASSERT_EQUAL(ERR_OK,
                      internal_bus_declare(
                          0x203, TOPIC_KIND_EVENT, TOPIC_FORMAT_BYTES, 0, OWNER_CAN, 100, 0, NULL));
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_set_sharing(0x203, TOPIC_ROLE_RECEIVED, 8));
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_set_received(0x203, 3));
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_listen(8, 0x203));
    uint8_t reader;
    TEST_ASSERT_EQUAL(
        ERR_OK,
        internal_bus_add_subscriber(OWNER_PROTOTHREAD(1), SUBSCRIBER_PROTOTHREAD, NULL, &reader));
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_subscribe(0x203, reader, NULL));
    if (transition == 0)
    {
        simAdvanceUs(2999999);
    }
    else
    {
        simAdvanceUs(2000);
    }
    uint64_t original = hal_time_us();
    uint8_t bytes[13] = {
        8,
        11,
        12,
        13,
        14,
        15,
        16,
        17,
        18,
    };
    put(bytes + 9, (uint16_t)(original / 1000), 2);
    uint16_t crc = crc16(bytes, 11);
    bytes[11] = (uint8_t)(crc >> 8);
    bytes[12] = (uint8_t)crc;
    CanFrame first = {.id = msg(20, 1008), .timestamp_us = original, .len = 8};
    memcpy(first.data, bytes, 7);
    first.data[7] = 0xa0;
    if (transition != 3)
    {
        TEST_ASSERT_EQUAL(ERR_OK, can_bridge_on_frame(&first));
    }
    if (transition == 4)
    {
        CanFrame last = {.id = msg(20, 1008), .timestamp_us = hal_time_us(), .len = 7};
        memcpy(last.data, bytes + 7, 6);
        last.data[6] = 0x40;
        TEST_ASSERT_EQUAL(ERR_OK, can_bridge_on_frame(&last));
        Event event;
        TEST_ASSERT_EQUAL(ERR_OK, internal_bus_next_event(reader, &event));
        TEST_ASSERT_EQUAL(8, event.len);
        TEST_ASSERT_EQUAL_MEMORY(bytes + 1, event.data, 8);
        return;
    }
    simAdvanceUs(2);
    if (transition == 0)
    {
        can_receive_round();
    }
    else
    {
        uint8_t domain[8] = {0};
        uint64_t transitionOffsetUs = 0;
        if (transition == 2)
        {
            transitionOffsetUs = UINT64_C(65536000);
        }
        put(domain, hal_time_us() + transitionOffsetUs, 7);
        domain[7] = transition == 2;
        inject(msg(20, 2000), domain, 8, domainTid++ & 31);
    }
    simAdvanceUs(2000);
    proveSource(20);
    heartbeat(20, 1);
    /* In case3, first RX was queued before proof but both fragments are
     * processed afterwards; original reception, not processing, must fence it. */
    if (transition == 3)
    {
        TEST_ASSERT_EQUAL(ERR_OK, can_bridge_on_frame(&first));
    }
    CanFrame last = {.id = msg(20, 1008), .timestamp_us = hal_time_us(), .len = 7};
    memcpy(last.data, bytes + 7, 6);
    last.data[6] = 0x40;
    TEST_ASSERT_EQUAL(ERR_OK, can_bridge_on_frame(&last));
    Event event;
    TEST_ASSERT_EQUAL(BUS_EMPTY, internal_bus_next_event(reader, &event));
    uint8_t value[8];
    uint8_t len;
    uint64_t at;
    Quality quality;
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_read(0x203, value, &len, &at, &quality));
    TEST_ASSERT_EQUAL(0, len);
    bytes[1] = 99;
    put(bytes + 9, (uint16_t)(hal_time_us() / 1000), 2);
    inject(msg(20, 1008), bytes, 11, 1);
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_next_event(reader, &event));
    TEST_ASSERT_EQUAL(8, event.len);
    TEST_ASSERT_EQUAL(99, event.data[0]);
    TEST_ASSERT_EQUAL_UINT64(hal_time_us() / 1000 * 1000, event.timestamp_us);
    TEST_ASSERT_EQUAL(BUS_EMPTY, internal_bus_next_event(reader, &event));
}

static void test_partial_byte_event_wire_positive_control(void)
{
    partialEventLifetime(4);
}

static void test_partial_byte_event_cannot_cross_clock_proof_expiry(void)
{
    partialEventLifetime(0);
}

static void test_partial_byte_event_cannot_cross_unstable_domain_revocation(void)
{
    partialEventLifetime(1);
}

static void test_partial_byte_event_cannot_cross_a_mismatching_full_domain(void)
{
    partialEventLifetime(2);
}

static void test_queued_byte_event_first_rx_before_new_proof_is_rejected(void)
{
    partialEventLifetime(3);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_partial_byte_event_wire_positive_control);
    RUN_TEST(test_partial_byte_event_cannot_cross_clock_proof_expiry);
    RUN_TEST(test_partial_byte_event_cannot_cross_unstable_domain_revocation);
    RUN_TEST(test_partial_byte_event_cannot_cross_a_mismatching_full_domain);
    RUN_TEST(test_queued_byte_event_first_rx_before_new_proof_is_rejected);
    RUN_TEST(test_new_proof_before_expiry_maintenance_cannot_be_invalidated_later);
    RUN_TEST(test_expired_proof_retires_cached_quality_and_previously_captured_bus_scope);
    RUN_TEST(test_isolated_physical_gateway_publishes_previous_actual_tx_timestamp);
    RUN_TEST(test_unanswered_observed_peer_cannot_be_forgotten_to_create_new_epoch);
    RUN_TEST(test_all_observed_peers_must_confirm_unmapped_before_initial_epoch);
    RUN_TEST(test_cold_gateway_inherits_surviving_peer_epoch_instead_of_local_boot_zero);
    RUN_TEST(test_lower_flow_authority_prevents_two_independent_initial_masters);
    RUN_TEST(test_readonly_witness_responds_without_creating_a_clock_or_changing_authority);
    RUN_TEST(test_bad_nonce_consumes_no_epoch_and_retries_with_a_new_challenge);
    RUN_TEST(test_both_observed_unmapped_peers_must_reply_before_epoch_creation);
    RUN_TEST(test_virtual_can_flow_endpoint_never_becomes_a_clock_master);
    RUN_TEST(test_unequal_boots_translate_received_origin_and_published_wire_time);
    RUN_TEST(test_standard_master_info_reports_monotonic_system_with_unknown_accuracy);
    RUN_TEST(test_all_can_node_witnesses_do_not_consume_application_tx_sessions);
    RUN_TEST(test_unanswered_peer_does_not_starve_a_surviving_mapped_witness);
    RUN_TEST(test_clock_ports_cannot_be_replaced_or_share_the_private_query_stream);
    RUN_TEST(test_old_pending_sample_is_not_retimed_or_wrapped_into_a_future_sample);
    RUN_TEST(test_received_timestamp_expands_at_original_rx_not_late_queue_processing_time);
    RUN_TEST(test_old_queued_frame_cannot_enter_a_rebound_source_lifetime);
    RUN_TEST(
        test_isolated_owner_reconciles_a_later_observed_witness_without_retiming_pending_samples);
    RUN_TEST(test_mapped_owner_does_not_adopt_an_older_witness_epoch);
    RUN_TEST(test_forward_clock_discontinuity_cannot_reinterpret_an_old_queued_rx_packet);
    RUN_TEST(test_future_rx_timestamp_is_rejected_without_overwriting_the_last_value);
    RUN_TEST(test_future_rx_check_uses_original_reception_even_if_processing_is_late);
    RUN_TEST(test_future_bound_survives_ms_rollover_and_exact_microsecond_edge);
    RUN_TEST(test_future_event_is_not_delivered_and_bounded_uncertainty_is_stale);
    RUN_TEST(test_unproved_sender_cannot_alias_another_time_domain_as_a_fresh_value);
    RUN_TEST(test_full_snapshot_rejects_mismatched_domain_and_fences_old_rx_after_alignment);
    RUN_TEST(test_source_lease_expires_at_three_seconds_and_fresh_proof_restores_delivery);
    RUN_TEST(test_compact_lease_timestamp_cannot_become_fresh_again_after_65536ms);
    RUN_TEST(test_unstable_domain_revokes_bus_scope_until_a_stable_matching_snapshot);
    RUN_TEST(test_small_phase_steps_cannot_bypass_the_cumulative_domain_fence);
    RUN_TEST(test_domain_builtin_cannot_be_replaced_or_published_by_public_callers);
    RUN_TEST(test_late_old_proof_callback_cannot_revoke_a_newer_source_lifetime);
    RUN_TEST(test_node_conflict_and_reassignment_quarantine_data_without_resetting_common_time);
    return UNITY_END();
}
