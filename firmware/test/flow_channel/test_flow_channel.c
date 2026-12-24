/** Flow byte-stream, pressure, duplicate and bus acceptance. COM-02..06. */
#include <math.h>
#include <string.h>
#include "unity.h"
#include "test_support.h"
#include "flow_channel.h"
#if defined(SBB_EXPERIMENT_FLOW_REPLY_CACHE_PSRAM) && SBB_EXPERIMENT_FLOW_REPLY_CACHE_PSRAM
#include "../../middleware/flow_channel/flow_private.h"
#endif
#include "message_codec.h"
#include "internal_bus.h"
#include "diagnostics.h"
#include "hal_platform_services.h"
#include "hal_system.h"
#include "hal_rows.h"
#include "sim_control.h"
#include "crc32.h"
#include "error_codes.h"
#include "system_tables.h"
static HalQueue *queue;
static sbb_Frame tx, rx;
static uint8_t received[16384];
static uint16_t received_len, received_at;
static unsigned calls, changes;
static ErrorCode reject_chunk;
static uint8_t want_log;
void setUp(void)
{
    test_reset_all();
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_init(0));
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_init());
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_create(32, sizeof(UsbEvent), &queue));
    TEST_ASSERT_EQUAL(ERR_OK, flow_channel_init(queue));
    calls = changes = 0; reject_chunk = ERR_OK;want_log=0;
    received_len = received_at = 0;
    memset(&tx, 0, sizeof tx);
}
void tearDown(void) {}
/* COM-02: cross the actual HAL receive queue, in arbitrarily short pieces. */
static void pump(void)
{
    UsbEvent e;
    while (hal_queue_receive(queue, &e, 0) == ERR_OK) TEST_ASSERT_EQUAL(ERR_OK, flow_channel_on_usb(&e));
    TEST_ASSERT_EQUAL(ERR_OK, flow_channel_round());
    received_len += sim_usb_take(received + received_len, sizeof received - received_len);
}
static void send_request(void)
{
    uint8_t raw[CODEC_MAX_PACKET], packet[CODEC_MAX_PACKET]; uint16_t len, framed;
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_encode(&tx, raw, sizeof raw, &len));
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_frame(raw, len, packet, sizeof packet, &framed));
    sim_usb_inject(packet, framed); pump();
}
static int next_reply(void)
{
    unsigned end = received_at;
    while (end < received_len && received[end]) end++;
    if (end == received_len) return 0;
    if (end == received_at) { received_at++; return next_reply(); }
    uint8_t raw[CODEC_MAX_PACKET]; uint16_t len;
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_unframe(received + received_at, end - received_at, raw, sizeof raw, &len));
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_decode(raw, len, &rx));
    received_at = end + 1;
    if(rx.which_body==sbb_Frame_log_tag && !want_log)return next_reply();
    return 1;
}
static void hello(void)
{
    memset(&tx, 0, sizeof tx); tx.request_id = 7; tx.which_body = sbb_Frame_hello_tag;
    tx.body.hello.protocol_version = 1; send_request();
    TEST_ASSERT_TRUE(next_reply()); TEST_ASSERT_EQUAL(sbb_Frame_info_tag, rx.which_body);
    TEST_ASSERT_EQUAL(7, rx.request_id);
}
static void handler(FlowChannel channel, const sbb_Frame *frame)
{
    calls++;
    if (frame->which_body == sbb_Frame_load_chunk_tag || frame->which_body == sbb_Frame_firmware_chunk_tag) {
        if (reject_chunk != ERR_OK) flow_channel_reply_result(channel, frame->request_id, reject_chunk, 0);
    } else flow_channel_reply_result(channel, frame->request_id, ERR_OK, 0);
}
static void link_hook(uint8_t linked) { changes += linked ? 1 : 10; }
static void test_hello_info_and_split_stream(void)
{
    uint8_t raw[600], packet[600]; uint16_t len, framed;
    tx.request_id = 7; tx.which_body = sbb_Frame_hello_tag; tx.body.hello.protocol_version = 1;
    message_codec_encode(&tx, raw, sizeof raw, &len);
    message_codec_frame(raw, len, packet, sizeof packet, &framed);
    for (unsigned i = 0; i < framed; i++) { sim_usb_inject(packet + i, 1); pump(); }
    TEST_ASSERT_TRUE(next_reply()); TEST_ASSERT_EQUAL(sbb_Frame_info_tag, rx.which_body);
    TEST_ASSERT_EQUAL(7, rx.request_id); TEST_ASSERT_EQUAL_STRING("backbone", rx.body.info.hardware);
    uint64_t id; hal_unique_id(&id); TEST_ASSERT_EQUAL_UINT64(id, rx.body.info.unique_id);
    TEST_ASSERT_EQUAL(131072, rx.body.info.max_package_bytes); TEST_ASSERT_EQUAL(1, rx.body.info.protocol_version);
}
static void test_optional_hardware_info_distinguishes_unknown_absent_present(void)
{
    const MatrixPresence states[]={MATRIX_UNKNOWN,MATRIX_ABSENT,MATRIX_PRESENT};
    for(unsigned i=0;i<3;++i) {
        setUp();TEST_ASSERT_EQUAL(ERR_OK,hal_matrix_presence_set(states[i]));
        tx.request_id=7;tx.which_body=sbb_Frame_hello_tag;tx.body.hello.protocol_version=1;
        send_request();TEST_ASSERT_TRUE(next_reply());
        TEST_ASSERT_EQUAL(sbb_Frame_info_tag,rx.which_body);
        TEST_ASSERT_EQUAL(states[i]!=MATRIX_UNKNOWN,rx.body.info.optional_hardware_known);
        TEST_ASSERT_EQUAL(states[i]==MATRIX_PRESENT,rx.body.info.matrix_available);
        TEST_ASSERT_EQUAL(states[i]==MATRIX_PRESENT,rx.body.info.buffered_reference_available);
    }
}
static void test_bad_packet_and_overflow_resynchronize(void)
{
    uint8_t malformed[] = {2, 0xab, 0}; sim_usb_inject(malformed, sizeof malformed); pump();
    TEST_ASSERT_TRUE(next_reply()); TEST_ASSERT_EQUAL(sbb_Frame_error_tag,rx.which_body);
    TEST_ASSERT_EQUAL(COM_INVALID_MESSAGE, rx.body.error.code);
    uint8_t junk[64]; memset(junk, 1, sizeof junk);
    for (unsigned i = 0; i < 12; i++) { sim_usb_inject(junk, sizeof junk); pump(); }
    const uint8_t zero = 0; sim_usb_inject(&zero, 1); pump();
    TEST_ASSERT_TRUE(next_reply()); TEST_ASSERT_EQUAL(COM_INVALID_MESSAGE, rx.body.error.code);
    TEST_ASSERT_FALSE(next_reply()); hello();
}
static void test_handshake_required_and_wrong_version(void)
{
    tx.request_id = 8; tx.which_body = sbb_Frame_ping_tag; send_request();
    TEST_ASSERT_TRUE(next_reply()); TEST_ASSERT_EQUAL(COM_INVALID_MESSAGE, rx.body.error.code);
    tx.request_id = 9; tx.which_body = sbb_Frame_hello_tag; tx.body.hello.protocol_version = 99; send_request();
    TEST_ASSERT_TRUE(next_reply()); TEST_ASSERT_EQUAL(COM_INVALID_MESSAGE, rx.body.error.code);
    uint8_t linked; flow_channel_linked(&linked); TEST_ASSERT_EQUAL(0, linked);
}
static void test_handler_duplicate_and_remote_target(void)
{
    hello(); TEST_ASSERT_EQUAL(ERR_OK, flow_channel_register(sbb_Frame_start_tag, handler));
    memset(&tx, 0, sizeof tx); tx.request_id = 12; tx.which_body = sbb_Frame_start_tag;
    send_request(); TEST_ASSERT_TRUE(next_reply()); TEST_ASSERT_EQUAL(sbb_Frame_result_tag, rx.which_body);
    uint8_t original[CODEC_MAX_MESSAGE],duplicate[CODEC_MAX_MESSAGE];uint16_t original_len,duplicate_len;
    TEST_ASSERT_EQUAL(ERR_OK,message_codec_encode(&rx,original,sizeof original,&original_len));
    send_request(); TEST_ASSERT_TRUE(next_reply()); TEST_ASSERT_EQUAL(12, rx.request_id); TEST_ASSERT_EQUAL(1, calls);
    TEST_ASSERT_EQUAL(ERR_OK,message_codec_encode(&rx,duplicate,sizeof duplicate,&duplicate_len));
    TEST_ASSERT_EQUAL(original_len,duplicate_len);TEST_ASSERT_EQUAL_MEMORY(original,duplicate,original_len);
    tx.request_id = 13; tx.target_board = 42; send_request();
    TEST_ASSERT_TRUE(next_reply()); TEST_ASSERT_EQUAL(COM_UNKNOWN_BOARD, rx.body.error.code); TEST_ASSERT_EQUAL(1, calls);
}
static void test_unknown_handler(void)
{
    hello(); memset(&tx, 0, sizeof tx); tx.request_id = 13; tx.which_body = sbb_Frame_read_rows_tag;
    send_request(); TEST_ASSERT_TRUE(next_reply()); TEST_ASSERT_EQUAL(COM_UNKNOWN_MESSAGE, rx.body.error.code);
}
static void test_ping_and_link_timeout(void)
{
    flow_channel_on_link(link_hook); hello(); TEST_ASSERT_EQUAL(1, changes);
    sim_advance_us(2000000); memset(&tx, 0, sizeof tx); tx.request_id = 8; tx.which_body = sbb_Frame_ping_tag;
    send_request(); TEST_ASSERT_TRUE(next_reply()); TEST_ASSERT_EQUAL(sbb_Frame_pong_tag, rx.which_body);
    TEST_ASSERT_EQUAL_UINT64(2000000, rx.body.pong.time_us);
    sim_advance_us(2999999); pump(); uint8_t linked; flow_channel_linked(&linked); TEST_ASSERT_EQUAL(1, linked);
    sim_advance_us(1); pump(); flow_channel_linked(&linked); TEST_ASSERT_EQUAL(0, linked); TEST_ASSERT_EQUAL(11, changes);
    uint8_t bytes[8], len; uint64_t when; Quality quality;
    internal_bus_read(TOPIC_FLOW_LINK, bytes, &len, &when, &quality); TEST_ASSERT_EQUAL(0, bytes[0]);
}
static void test_physical_disconnect_clears_reply_cache(void)
{
    hello(); flow_channel_register(sbb_Frame_start_tag, handler);
    memset(&tx, 0, sizeof tx); tx.request_id = 12; tx.which_body = sbb_Frame_start_tag; send_request(); next_reply();
    sim_usb_connect(0); pump(); hello();
    memset(&tx, 0, sizeof tx); tx.request_id = 12; tx.which_body = sbb_Frame_start_tag; send_request();
    TEST_ASSERT_EQUAL(2, calls);
}
static void test_priority_and_partial_write(void)
{
    hello(); received_len = received_at = 0;
    sim_usb_set_send_limit(0);
    memset(&tx, 0, sizeof tx); tx.which_body = sbb_Frame_log_tag;want_log=1; tx.body.log.records.size = 500;
    memset(tx.body.log.records.bytes, 0xab, 500);
    for (unsigned i = 0; i < 7; i++) TEST_ASSERT_EQUAL(ERR_OK, flow_channel_send(CHANNEL_USB, &tx, PRIORITY_LOG));
    tx.request_id = 42; /* Force a large high-priority packet, requiring eviction. */
    TEST_ASSERT_EQUAL(ERR_OK, flow_channel_send(CHANNEL_USB, &tx, PRIORITY_REPLY));
    uint32_t dropped; flow_channel_dropped(&dropped); TEST_ASSERT_GREATER_THAN(0, dropped);
    pump(); TEST_ASSERT_EQUAL(0, received_len);
    sim_usb_set_send_limit(7);
    for (unsigned i = 0; i < 700; i++) pump();
    TEST_ASSERT_TRUE(next_reply()); TEST_ASSERT_EQUAL(42, rx.request_id);
    unsigned count = 1; while (next_reply()) count++;
    TEST_ASSERT_EQUAL(7, count); /* one low-priority packet was displaced */
}
static void test_partial_packet_is_not_preempted(void)
{
    hello(); received_len = received_at = 0; sim_usb_set_send_limit(3);
    memset(&tx, 0, sizeof tx); tx.which_body = sbb_Frame_log_tag;want_log=1; tx.body.log.records.size = 100;
    flow_channel_send(CHANNEL_USB, &tx, PRIORITY_LOG); pump();
    flow_channel_reply_result(CHANNEL_USB, 99, ERR_OK, 0);
    for (unsigned i = 0; i < 80; i++) pump();
    TEST_ASSERT_TRUE(next_reply()); TEST_ASSERT_EQUAL(sbb_Frame_log_tag, rx.which_body);
    TEST_ASSERT_TRUE(next_reply()); TEST_ASSERT_EQUAL(99, rx.request_id); TEST_ASSERT_FALSE(next_reply());
}
/* COM-03: fill descriptor capacity, then observe actual reply delivery and
 * exactly one lower-priority notification eviction without resetting session. */
static void test_full_notification_queue_delivers_reply_and_drops_exactly_one(void)
{
    hello();received_len=received_at=0;want_log=1;
    sim_usb_set_send_limit(0);
    memset(&tx,0,sizeof tx);tx.which_body=sbb_Frame_log_tag;tx.body.log.records.size=16;
    for(unsigned i=0;i<64;i++) {
        tx.body.log.records.bytes[0]=(uint8_t)i;
        TEST_ASSERT_EQUAL(ERR_OK,flow_channel_send(CHANNEL_USB,&tx,PRIORITY_LOG));
    }
    uint32_t dropped;TEST_ASSERT_EQUAL(ERR_OK,flow_channel_dropped(&dropped));
    TEST_ASSERT_EQUAL(0,dropped);
    TEST_ASSERT_EQUAL(ERR_OK,flow_channel_reply_result(CHANNEL_USB,42,ERR_OK,123));
    TEST_ASSERT_EQUAL(ERR_OK,flow_channel_dropped(&dropped));TEST_ASSERT_EQUAL(1,dropped);
    sim_usb_set_send_limit(UINT16_MAX);
    for(unsigned i=0;i<64;i++)pump();
    TEST_ASSERT_TRUE(next_reply());TEST_ASSERT_EQUAL(sbb_Frame_result_tag,rx.which_body);
    TEST_ASSERT_EQUAL(42,rx.request_id);TEST_ASSERT_TRUE(rx.body.result.ok);
    TEST_ASSERT_EQUAL(123,rx.body.result.position);
    for(unsigned i=1;i<64;i++) {
        TEST_ASSERT_TRUE(next_reply());TEST_ASSERT_EQUAL(sbb_Frame_log_tag,rx.which_body);
        TEST_ASSERT_EQUAL(16,rx.body.log.records.size);
        TEST_ASSERT_EQUAL(i,rx.body.log.records.bytes[0]);
    }
    TEST_ASSERT_FALSE(next_reply());
    TEST_ASSERT_EQUAL(ERR_OK,flow_channel_dropped(&dropped));TEST_ASSERT_EQUAL(1,dropped);
}
static void begin(void)
{
    flow_channel_register(sbb_Frame_load_begin_tag, handler); flow_channel_register(sbb_Frame_load_chunk_tag, handler);
    memset(&tx, 0, sizeof tx); tx.request_id = 20; tx.which_body = sbb_Frame_load_begin_tag;
    tx.body.load_begin.total_size = 512; send_request(); TEST_ASSERT_TRUE(next_reply());
}
static void chunk(uint32_t id, unsigned index)
{
    memset(&tx, 0, sizeof tx); tx.request_id = id; tx.which_body = sbb_Frame_load_chunk_tag;
    tx.body.load_chunk.index = index; tx.body.load_chunk.data.size = 3;
    memcpy(tx.body.load_chunk.data.bytes, "abc", 3); tx.body.load_chunk.crc32 = crc32_update(0, (uint8_t *)"abc", 3);
    send_request(); TEST_ASSERT_TRUE(next_reply());
}
static void test_chunks_missing_crc_and_repeated_ack(void)
{
    hello(); begin(); chunk(21, 0); TEST_ASSERT_EQUAL(1, rx.body.ack.next_index);
    chunk(22, 1); TEST_ASSERT_EQUAL(2, rx.body.ack.next_index);
    chunk(23, 3); TEST_ASSERT_EQUAL(2, rx.body.ack.next_index); TEST_ASSERT_EQUAL(3, calls);
    chunk(22, 1); TEST_ASSERT_EQUAL(2, rx.body.ack.next_index); TEST_ASSERT_EQUAL(3, calls);
    tx.request_id = 24; tx.body.load_chunk.index = 2; tx.body.load_chunk.crc32 ^= 1; send_request();
    TEST_ASSERT_TRUE(next_reply()); TEST_ASSERT_EQUAL(COM_INTEGRITY, rx.body.error.code); TEST_ASSERT_EQUAL(3, calls);
    chunk(25, 2); TEST_ASSERT_EQUAL(3, rx.body.ack.next_index); TEST_ASSERT_EQUAL(4, calls);
}
static void test_chunk_handler_failure_does_not_advance(void)
{
    hello(); begin(); reject_chunk = HAL_IO; chunk(21, 0);
    TEST_ASSERT_EQUAL(sbb_Frame_result_tag, rx.which_body); TEST_ASSERT_EQUAL(HAL_IO, rx.body.result.error);
    reject_chunk = ERR_OK; chunk(22, 0); TEST_ASSERT_EQUAL(sbb_Frame_ack_tag, rx.which_body);
    TEST_ASSERT_EQUAL(1, rx.body.ack.next_index);
}
static void declare(unsigned network, TopicKind kind, OwnerId owner, uint8_t flags)
{
    uint8_t local; TEST_ASSERT_EQUAL(ERR_OK, internal_bus_declare(network, kind, TOPIC_FORMAT_INT, 0, owner, 100, flags, &local));
}
static void subscribe(unsigned id, unsigned network, int unsubscribe)
{
    memset(&tx, 0, sizeof tx); tx.request_id = id; tx.which_body = sbb_Frame_subscribe_tag;
    tx.body.subscribe.network = network; tx.body.subscribe.threshold = NAN; tx.body.subscribe.unsubscribe = unsubscribe;
    send_request(); TEST_ASSERT_TRUE(next_reply()); TEST_ASSERT_EQUAL(sbb_Frame_result_tag, rx.which_body);
}
static void test_values_batches_events_and_unsubscribe(void)
{
    hello(); for (unsigned i = 0; i < 3; i++) { declare(400 + i, TOPIC_KIND_VALUE, OWNER_PROTOTHREAD(0), 0); subscribe(30+i, 400+i, 0); }
    declare(500, TOPIC_KIND_EVENT, OWNER_PROTOTHREAD(0), 0); subscribe(33, 500, 0);
    unsigned batches = 0;
    for (unsigned tick = 0; tick < 100; tick++) {
        int32_t value = tick;
        for (unsigned i = 0; i < 3; i++) internal_bus_publish(400+i, OWNER_PROTOTHREAD(0), (uint8_t *)&value, 4);
        sim_advance_us(10000); pump();
        while (next_reply()) { TEST_ASSERT_EQUAL(sbb_Frame_values_tag, rx.which_body); TEST_ASSERT_EQUAL(3, rx.body.values.items_count); batches++; }
    }
    TEST_ASSERT_EQUAL(20, batches);
    int32_t value = 42; internal_bus_publish(500, OWNER_PROTOTHREAD(0), (uint8_t *)&value, 4); pump();
    TEST_ASSERT_TRUE(next_reply()); TEST_ASSERT_EQUAL(sbb_Frame_event_tag, rx.which_body); TEST_ASSERT_EQUAL(42, rx.body.event.data.int_value);
    subscribe(100, 500, 1); internal_bus_publish(500, OWNER_PROTOTHREAD(0), (uint8_t *)&value, 4); pump(); TEST_ASSERT_FALSE(next_reply());
    sim_usb_connect(0); pump(); sim_advance_us(50000);
    internal_bus_publish(400, OWNER_PROTOTHREAD(0), (uint8_t *)&value, 4); pump(); TEST_ASSERT_FALSE(next_reply());
    /* A fresh Hello must not silently restore the old subscriptions. */
    hello();
    for(unsigned i=0;i<3;i++)
        TEST_ASSERT_EQUAL(ERR_OK,internal_bus_publish(400+i,OWNER_PROTOTHREAD(0),(uint8_t *)&value,4));
    TEST_ASSERT_EQUAL(ERR_OK,internal_bus_publish(500,OWNER_PROTOTHREAD(0),(uint8_t *)&value,4));
    sim_advance_us(50000);pump();TEST_ASSERT_FALSE(next_reply());
}
static void test_subscription_limit_and_owned_write(void)
{
    hello();
    for (unsigned i = 0; i < 65; i++) {
        declare(400+i, TOPIC_KIND_VALUE, OWNER_PROTOTHREAD(0), 0); subscribe(100+i, 400+i, 0);
        TEST_ASSERT_EQUAL(i == 64 ? BUS_TOO_MANY_SUBSCRIPTIONS : ERR_OK, rx.body.result.error);
    }
    declare(600, TOPIC_KIND_VALUE, OWNER_FLOW, TOPIC_FLAG_WRITABLE);
    memset(&tx, 0, sizeof tx); tx.request_id = 200; tx.which_body = sbb_Frame_write_tag;
    tx.body.write.network = 600; tx.body.write.which_data = sbb_Write_int_value_tag; tx.body.write.data.int_value = 123;
    send_request(); TEST_ASSERT_TRUE(next_reply()); TEST_ASSERT_EQUAL(ERR_OK, rx.body.result.error);
    uint8_t bytes[8], len; uint64_t when; Quality q;
    internal_bus_read(600, bytes, &len, &when, &q); TEST_ASSERT_EQUAL(123, bytes[0]);
    tx.request_id = 201; tx.body.write.network = 400; send_request(); TEST_ASSERT_TRUE(next_reply()); TEST_ASSERT_EQUAL(BUS_NOT_OWNER, rx.body.result.error);
    sim_usb_connect(0); pump();
    internal_bus_read(600, bytes, &len, &when, &q); TEST_ASSERT_EQUAL(QUALITY_UNREACHABLE, q);
}
/* COM-04: runtime may reply after the comm handler has returned. */
static void deferred(FlowChannel channel, const sbb_Frame *frame)
{ (void)channel; (void)frame; calls++; }
static void test_duplicate_while_reply_is_pending(void)
{
    hello(); flow_channel_register(sbb_Frame_start_tag, deferred);
    memset(&tx, 0, sizeof tx); tx.which_body = sbb_Frame_start_tag; tx.request_id = 12;
    send_request(); send_request(); TEST_ASSERT_EQUAL(1, calls); TEST_ASSERT_FALSE(next_reply());
    flow_channel_reply_result(CHANNEL_USB, 12, ERR_OK, 0); pump(); TEST_ASSERT_TRUE(next_reply());
    send_request(); TEST_ASSERT_TRUE(next_reply()); TEST_ASSERT_EQUAL(12, rx.request_id); TEST_ASSERT_EQUAL(1, calls);
}
static void test_disconnect_after_partial_output_resynchronizes(void)
{
    hello(); received_len = received_at = 0;
    sim_usb_set_send_limit(3);
    memset(&tx, 0, sizeof tx); tx.which_body = sbb_Frame_log_tag;want_log=1; tx.body.log.records.size = 100;
    flow_channel_send(CHANNEL_USB, &tx, PRIORITY_LOG); pump();
    TEST_ASSERT_EQUAL(3, received_len);
    sim_usb_connect(0); pump();
    /* Receiver discards the incomplete packet through the recovery zero. */
    TEST_ASSERT_EQUAL(0, received[received_len - 1]);
    received_len = received_at = 0; sim_usb_set_send_limit(UINT16_MAX); hello();
}
static void test_cached_reply_survives_queue_rejection(void)
{
    hello(); flow_channel_register(sbb_Frame_start_tag, handler);
    sim_usb_set_send_limit(0);
    /* Exhaust descriptors with non-evictable replies. */
    for (unsigned i = 0; i < 64; i++) flow_channel_reply_result(CHANNEL_USB, 1000+i, ERR_OK, 0);
    memset(&tx, 0, sizeof tx); tx.request_id = 12; tx.which_body = sbb_Frame_start_tag;
    send_request(); TEST_ASSERT_EQUAL(1, calls);
    sim_usb_set_send_limit(UINT16_MAX); pump();
    while (next_reply()) {}
    send_request(); TEST_ASSERT_TRUE(next_reply()); TEST_ASSERT_EQUAL(12, rx.request_id);
    TEST_ASSERT_EQUAL(1, calls);
}
static void test_link_quality_stays_fresh_during_pings(void)
{
    hello();
    for (unsigned i = 0; i < 6; i++) {
        sim_advance_us(1000000);
        memset(&tx, 0, sizeof tx); tx.request_id = 100+i; tx.which_body = sbb_Frame_ping_tag;
        send_request(); TEST_ASSERT_TRUE(next_reply());
        internal_bus_check_quality();
        uint8_t bytes[8], len; uint64_t when; Quality quality;
        internal_bus_read(TOPIC_FLOW_LINK, bytes, &len, &when, &quality);
        TEST_ASSERT_EQUAL(QUALITY_GOOD, quality); TEST_ASSERT_EQUAL(1, bytes[0]);
    }
}
/* SAF-02: Fault is automatic, independent of user Subscribe state. */
static void test_safety_fault_is_automatically_forwarded_and_session_scoped(void)
{
    hello();received_len=received_at=0;
    int32_t ma=-123;uint32_t raw;memcpy(&raw,&ma,4);
    uint8_t event[8]={(uint8_t)SAF_SHORT_CIRCUIT,(uint8_t)(SAF_SHORT_CIRCUIT>>8),4,0,
        (uint8_t)raw,(uint8_t)(raw>>8),(uint8_t)(raw>>16),(uint8_t)(raw>>24)};
    internal_bus_publish(TOPIC_SAFETY_FAULT,LOG_SOURCE_SAFETY_SUPERVISOR,event,8);pump();
    TEST_ASSERT_TRUE(next_reply());TEST_ASSERT_EQUAL(sbb_Frame_fault_tag,rx.which_body);
    TEST_ASSERT_EQUAL(SAF_SHORT_CIRCUIT,rx.body.fault.code);TEST_ASSERT_EQUAL(4,rx.body.fault.rows);
    TEST_ASSERT_EQUAL(-123,rx.body.fault.current_ma);
    sim_usb_connect(0);pump();received_len=received_at=0;
    internal_bus_publish(TOPIC_SAFETY_FAULT,LOG_SOURCE_SAFETY_SUPERVISOR,event,8);pump();
    TEST_ASSERT_FALSE(next_reply());hello();received_len=received_at=0;pump();TEST_ASSERT_FALSE(next_reply());
}
/* CAN-04 uses a transport double here; wire/Cyphal integration is tested in
 * can_bridge. These cases assert Flow session, routing and delivery contracts. */
static uint8_t forwarded[600],tunnel_output[32][600];
static uint16_t forwarded_len,tunnel_lengths[32];
static uint64_t forwarded_board,last_ticket;
static uint32_t last_tunnel_epoch;
static uint8_t last_node;
static unsigned forwards,tunnel_count;
static ErrorCode forward_error;
static uint16_t blocked_body;
static sbb_Frame wire_frame;
static FlowChannel handler_channel;
static ErrorCode forward_stub(uint64_t board,const uint8_t *raw,uint16_t len)
{
    forwards++;forwarded_board=board;forwarded_len=len;memcpy(forwarded,raw,len);return forward_error;
}
static ErrorCode tunnel_stub(uint8_t node,const uint8_t *raw,uint16_t len,uint64_t ticket,uint32_t epoch)
{
    TEST_ASSERT_EQUAL(ERR_OK,message_codec_decode(raw,len,&wire_frame));
    last_ticket=ticket;last_node=node;last_tunnel_epoch=epoch;
    if(wire_frame.which_body==blocked_body)return HAL_BUSY;
    if(wire_frame.which_body!=sbb_Frame_log_tag){
        TEST_ASSERT_LESS_THAN(32,tunnel_count);memcpy(tunnel_output[tunnel_count],raw,len);tunnel_lengths[tunnel_count++]=len;
    }
    return ERR_OK;
}
static void tunnel_setup(void)
{
    forwards=tunnel_count=0;forward_error=ERR_OK;blocked_body=0;last_ticket=0;
    TEST_ASSERT_EQUAL(ERR_OK,flow_channel_set_tunnel(forward_stub));flow_channel_set_tunnel_transmit(tunnel_stub);
}
static ErrorCode tunnel_request(uint8_t node)
{
    uint8_t raw[600];uint16_t len;
    TEST_ASSERT_EQUAL(ERR_OK,message_codec_encode(&tx,raw,sizeof raw,&len));
    return flow_channel_on_tunnel(node,raw,len);
}
static void routed_handler(FlowChannel channel,const sbb_Frame *frame)
{handler_channel=channel;handler(channel,frame);}
static void test_foreign_requests_preserve_bytes_and_scope_dedup_by_destination(void)
{
    hello();tunnel_setup();flow_channel_register(sbb_Frame_start_tag,routed_handler);
    memset(&tx,0,sizeof tx);tx.request_id=33;tx.which_body=sbb_Frame_start_tag;tx.target_board=111;
    uint8_t raw[600];uint16_t len;message_codec_encode(&tx,raw,sizeof raw,&len);
    send_request();TEST_ASSERT_EQUAL(1,forwards);TEST_ASSERT_EQUAL(111,forwarded_board);TEST_ASSERT_EQUAL(len,forwarded_len);TEST_ASSERT_EQUAL_MEMORY(raw,forwarded,len);TEST_ASSERT_FALSE(next_reply());
    send_request();TEST_ASSERT_EQUAL(1,forwards);TEST_ASSERT_FALSE(next_reply());
    tx.target_board=222;send_request();TEST_ASSERT_EQUAL(2,forwards);
    tx.target_board=0;send_request();TEST_ASSERT_EQUAL(1,calls);TEST_ASSERT_EQUAL(CHANNEL_USB,handler_channel);TEST_ASSERT_TRUE(next_reply());
    uint32_t epoch=flow_channel_epoch();memset(&tx,0,sizeof tx);tx.request_id=33;tx.which_body=sbb_Frame_result_tag;tx.body.result.ok=1;
    message_codec_encode(&tx,raw,sizeof raw,&len);
    /* Preserve an unknown future field too; do not decode/re-encode the wire. */
    raw[len++]=0xa0;raw[len++]=0x06;raw[len++]=0x37;
    TEST_ASSERT_EQUAL(ERR_OK,flow_channel_on_tunnel_reply(111,raw,len,epoch));pump();
    unsigned end=received_at;while(end<received_len&&received[end])end++;
    uint8_t actual[600];uint16_t actual_len;TEST_ASSERT_EQUAL(ERR_OK,message_codec_unframe(received+received_at,end-received_at,actual,sizeof actual,&actual_len));
    TEST_ASSERT_EQUAL(len,actual_len);TEST_ASSERT_EQUAL_MEMORY(raw,actual,len);received_at=end+1;
    TEST_ASSERT_EQUAL(COM_INVALID_MESSAGE,flow_channel_on_tunnel_reply(444,raw,len,epoch));
    memset(&tx,0,sizeof tx);tx.request_id=33;tx.which_body=sbb_Frame_start_tag;tx.target_board=111;send_request();
    TEST_ASSERT_EQUAL(2,forwards);TEST_ASSERT_TRUE(next_reply());TEST_ASSERT_EQUAL(sbb_Frame_result_tag,rx.which_body);
    /* A second destination has its own still-pending reservation. */
    TEST_ASSERT_EQUAL(ERR_OK,flow_channel_on_tunnel_reply(222,raw,len,epoch));pump();TEST_ASSERT_TRUE(next_reply());
    TEST_ASSERT_EQUAL(1,calls);
}
static void test_tunnel_transport_failures_are_retryable_and_old_epoch_replies_are_rejected(void)
{
    hello();tunnel_setup();memset(&tx,0,sizeof tx);tx.request_id=90;tx.which_body=sbb_Frame_read_rows_tag;tx.target_board=111;
    forward_error=COM_UNKNOWN_BOARD;send_request();TEST_ASSERT_EQUAL(1,forwards);TEST_ASSERT_TRUE(next_reply());TEST_ASSERT_EQUAL(COM_UNKNOWN_BOARD,rx.body.error.code);
    forward_error=ERR_OK;send_request();TEST_ASSERT_EQUAL(2,forwards);TEST_ASSERT_FALSE(next_reply());uint32_t epoch=flow_channel_epoch();
    TEST_ASSERT_EQUAL(ERR_OK,flow_channel_tunnel_failed(111,90,epoch,IO_TIMEOUT));pump();TEST_ASSERT_TRUE(next_reply());TEST_ASSERT_EQUAL(IO_TIMEOUT,rx.body.error.code);
    send_request();TEST_ASSERT_EQUAL(3,forwards);TEST_ASSERT_FALSE(next_reply());
    sim_usb_connect(0);pump();uint8_t raw[600];uint16_t len;memset(&tx,0,sizeof tx);tx.request_id=90;tx.which_body=sbb_Frame_result_tag;message_codec_encode(&tx,raw,sizeof raw,&len);
    TEST_ASSERT_EQUAL(COM_INVALID_MESSAGE,flow_channel_on_tunnel_reply(111,raw,len,epoch));
    hello();tx.request_id=90;tx.which_body=sbb_Frame_read_rows_tag;tx.target_board=111;send_request();TEST_ASSERT_EQUAL(4,forwards);
}
static void test_virtual_controller_dispatch_dedup_and_owner_reset(void)
{
    tunnel_setup();flow_channel_register(sbb_Frame_read_rows_tag,routed_handler);
    memset(&tx,0,sizeof tx);tx.request_id=44;tx.which_body=sbb_Frame_read_rows_tag;hal_unique_id(&tx.target_board);
    TEST_ASSERT_EQUAL(ERR_OK,tunnel_request(9));TEST_ASSERT_EQUAL(1,calls);TEST_ASSERT_EQUAL(CHANNEL_CAN_TUNNEL,handler_channel);
    TEST_ASSERT_EQUAL(ERR_OK,flow_channel_round());TEST_ASSERT_EQUAL(1,tunnel_count);TEST_ASSERT_EQUAL(9,last_node);TEST_ASSERT_EQUAL(flow_channel_epoch(),last_tunnel_epoch);
    TEST_ASSERT_EQUAL(ERR_OK,message_codec_decode(tunnel_output[0],tunnel_lengths[0],&wire_frame));TEST_ASSERT_EQUAL(44,wire_frame.request_id);TEST_ASSERT_EQUAL(0,wire_frame.target_board);
    TEST_ASSERT_EQUAL(ERR_OK,tunnel_request(9));TEST_ASSERT_EQUAL(ERR_OK,flow_channel_round());TEST_ASSERT_EQUAL(1,calls);TEST_ASSERT_EQUAL(2,tunnel_count);
    uint32_t epoch=flow_channel_epoch();UsbEvent e={.kind=USB_DISCONNECTED};TEST_ASSERT_EQUAL(ERR_OK,flow_channel_on_usb(&e));
    TEST_ASSERT_EQUAL(epoch,flow_channel_epoch());uint8_t linked;flow_channel_linked(&linked);TEST_ASSERT_TRUE(linked);
    TEST_ASSERT_EQUAL(HAL_BUSY,tunnel_request(10));TEST_ASSERT_EQUAL(HAL_BUSY,flow_channel_on_tunnel(10,NULL,0));TEST_ASSERT_EQUAL(1,calls);
    TEST_ASSERT_EQUAL(ERR_OK,flow_channel_on_tunnel(9,NULL,0));TEST_ASSERT_NOT_EQUAL(epoch,flow_channel_epoch());flow_channel_linked(&linked);TEST_ASSERT_FALSE(linked);
    TEST_ASSERT_EQUAL(ERR_OK,tunnel_request(9));TEST_ASSERT_EQUAL(2,calls);TEST_ASSERT_EQUAL(ERR_OK,flow_channel_round());
    TEST_ASSERT_EQUAL(0,sim_usb_take(received,sizeof received));
}
static void test_virtual_controller_validation_and_explicit_usb_takeover(void)
{
    tunnel_setup();flow_channel_register(sbb_Frame_start_tag,routed_handler);
    uint8_t malformed[]={0xff};TEST_ASSERT_EQUAL(COM_INVALID_MESSAGE,flow_channel_on_tunnel(9,malformed,sizeof malformed));
    memset(&tx,0,sizeof tx);tx.which_body=sbb_Frame_start_tag;tx.request_id=12;tx.security.size=1;
    TEST_ASSERT_EQUAL(COM_INVALID_MESSAGE,tunnel_request(9));tx.security.size=0;tx.target_board=123;
    TEST_ASSERT_EQUAL(COM_UNKNOWN_BOARD,tunnel_request(9));uint8_t linked;flow_channel_linked(&linked);TEST_ASSERT_FALSE(linked);
    tx.target_board=0;TEST_ASSERT_EQUAL(ERR_OK,tunnel_request(9));TEST_ASSERT_EQUAL(ERR_OK,flow_channel_round());uint32_t epoch=flow_channel_epoch();
    /* A stray USB command or malformed Hello cannot steal the CAN session. */
    tx.request_id=12;send_request();TEST_ASSERT_TRUE(next_reply());TEST_ASSERT_EQUAL(HAL_BUSY,rx.body.error.code);TEST_ASSERT_EQUAL(epoch,flow_channel_epoch());
    TEST_ASSERT_EQUAL(ERR_OK,tunnel_request(9));TEST_ASSERT_EQUAL(ERR_OK,flow_channel_round());TEST_ASSERT_EQUAL(1,calls);
    tx.which_body=sbb_Frame_hello_tag;tx.body.hello.protocol_version=99;send_request();TEST_ASSERT_TRUE(next_reply());TEST_ASSERT_EQUAL(COM_INVALID_MESSAGE,rx.body.error.code);TEST_ASSERT_EQUAL(epoch,flow_channel_epoch());
    hello();TEST_ASSERT_NOT_EQUAL(epoch,flow_channel_epoch());TEST_ASSERT_EQUAL(CHANNEL_USB,flow_channel_active_channel());
    tx.request_id=14;tx.which_body=sbb_Frame_start_tag;TEST_ASSERT_EQUAL(HAL_BUSY,tunnel_request(9));TEST_ASSERT_EQUAL(1,calls);
}
static void test_tunnel_notification_delivery_is_acknowledged_and_source_labelled(void)
{
    tunnel_setup();memset(&tx,0,sizeof tx);tx.request_id=1;tx.which_body=sbb_Frame_ping_tag;
    TEST_ASSERT_EQUAL(ERR_OK,tunnel_request(9));TEST_ASSERT_EQUAL(ERR_OK,flow_channel_round());tunnel_count=0;
    uint32_t epoch=flow_channel_epoch();memset(&tx,0,sizeof tx);tx.which_body=sbb_Frame_stopped_at_tag;
    tx.body.stopped_at.protothread=3;tx.body.stopped_at.sequence=123;blocked_body=sbb_Frame_stopped_at_tag;
    TEST_ASSERT_EQUAL(ERR_OK,flow_channel_send_session(CHANNEL_USB,&tx,PRIORITY_STOPPED,epoch,0));
    TEST_ASSERT_EQUAL(HAL_BUSY,flow_channel_round());uint64_t ticket=last_ticket;uint8_t pending,delivered;
    TEST_ASSERT_EQUAL(ERR_OK,flow_channel_stop_state(3,epoch,123,&pending,&delivered));TEST_ASSERT_TRUE(pending);TEST_ASSERT_FALSE(delivered);
    TEST_ASSERT_EQUAL(HAL_BUSY,flow_channel_round());TEST_ASSERT_EQUAL(ticket,last_ticket);
    TEST_ASSERT_EQUAL(ERR_OK,flow_channel_reply_result(CHANNEL_CAN_TUNNEL,77,ERR_OK,0));
    TEST_ASSERT_EQUAL(HAL_BUSY,flow_channel_round());TEST_ASSERT_EQUAL(1,tunnel_count);TEST_ASSERT_EQUAL(ticket,last_ticket);
    blocked_body=0;TEST_ASSERT_EQUAL(ERR_OK,flow_channel_round());TEST_ASSERT_EQUAL(2,tunnel_count);
    TEST_ASSERT_EQUAL(ERR_OK,flow_channel_stop_state(3,epoch,123,&pending,&delivered));TEST_ASSERT_FALSE(pending);TEST_ASSERT_TRUE(delivered);
    TEST_ASSERT_EQUAL(ERR_OK,message_codec_decode(tunnel_output[1],tunnel_lengths[1],&wire_frame));uint64_t uid;hal_unique_id(&uid);TEST_ASSERT_EQUAL_UINT64(uid,wire_frame.target_board);TEST_ASSERT_EQUAL(0,tx.target_board);
    /* Full 512-byte sample notifications with all scalar fields at maximum
     * still fit the USB return path after adding the source UID. */
    memset(&tx,0,sizeof tx);tx.which_body=sbb_Frame_samples_tag;tx.body.samples.data.size=512;memset(tx.body.samples.data.bytes,0xff,512);
    tx.body.samples.capture_id=tx.body.samples.index=tx.body.samples.trigger_sample=tx.body.samples.watchpoint=tx.body.samples.watch_generation=UINT32_MAX;tx.body.samples.last=1;
    blocked_body=sbb_Frame_samples_tag;TEST_ASSERT_EQUAL(ERR_OK,flow_channel_send_session(CHANNEL_USB,&tx,PRIORITY_VALUES,epoch,1));
    TEST_ASSERT_EQUAL(HAL_BUSY,flow_channel_round());TEST_ASSERT_TRUE(flow_channel_retained_pending(epoch));
    blocked_body=0;TEST_ASSERT_EQUAL(ERR_OK,flow_channel_round());TEST_ASSERT_FALSE(flow_channel_retained_pending(epoch));
    TEST_ASSERT_EQUAL(ERR_OK,message_codec_decode(tunnel_output[tunnel_count-1],tunnel_lengths[tunnel_count-1],&wire_frame));
    TEST_ASSERT_EQUAL_UINT64(uid,wire_frame.target_board);TEST_ASSERT_EQUAL(512,wire_frame.body.samples.data.size);TEST_ASSERT_EQUAL(0,sim_usb_take(received,sizeof received));
}

static void test_virtual_controller_owns_upload_sequence_and_reset_discards_it(void)
{
    tunnel_setup();flow_channel_register(sbb_Frame_load_begin_tag,handler);flow_channel_register(sbb_Frame_load_chunk_tag,handler);
    memset(&tx,0,sizeof tx);tx.request_id=100;tx.which_body=sbb_Frame_load_begin_tag;
    TEST_ASSERT_EQUAL(ERR_OK,tunnel_request(9));TEST_ASSERT_EQUAL(ERR_OK,flow_channel_round());TEST_ASSERT_EQUAL(1,calls);
    memset(&tx,0,sizeof tx);tx.request_id=101;tx.which_body=sbb_Frame_load_chunk_tag;tx.body.load_chunk.data.size=3;
    memcpy(tx.body.load_chunk.data.bytes,"abc",3);tx.body.load_chunk.crc32=crc32_update(0,tx.body.load_chunk.data.bytes,3);
    TEST_ASSERT_EQUAL(ERR_OK,tunnel_request(9));TEST_ASSERT_EQUAL(ERR_OK,flow_channel_round());TEST_ASSERT_EQUAL(2,calls);
    TEST_ASSERT_EQUAL(ERR_OK,message_codec_decode(tunnel_output[tunnel_count-1],tunnel_lengths[tunnel_count-1],&wire_frame));TEST_ASSERT_EQUAL(sbb_Frame_ack_tag,wire_frame.which_body);TEST_ASSERT_EQUAL(1,wire_frame.body.ack.next_index);
    TEST_ASSERT_EQUAL(ERR_OK,tunnel_request(9));TEST_ASSERT_EQUAL(ERR_OK,flow_channel_round());TEST_ASSERT_EQUAL(2,calls);
    tx.request_id=102;tx.body.load_chunk.index=2;TEST_ASSERT_EQUAL(ERR_OK,tunnel_request(9));TEST_ASSERT_EQUAL(ERR_OK,flow_channel_round());TEST_ASSERT_EQUAL(2,calls);
    TEST_ASSERT_EQUAL(ERR_OK,message_codec_decode(tunnel_output[tunnel_count-1],tunnel_lengths[tunnel_count-1],&wire_frame));TEST_ASSERT_EQUAL(1,wire_frame.body.ack.next_index);
    tx.request_id=103;tx.body.load_chunk.index=1;tx.body.load_chunk.crc32^=1;TEST_ASSERT_EQUAL(ERR_OK,tunnel_request(9));TEST_ASSERT_EQUAL(ERR_OK,flow_channel_round());TEST_ASSERT_EQUAL(2,calls);
    TEST_ASSERT_EQUAL(ERR_OK,message_codec_decode(tunnel_output[tunnel_count-1],tunnel_lengths[tunnel_count-1],&wire_frame));TEST_ASSERT_EQUAL(COM_INTEGRITY,wire_frame.body.error.code);
    tx.request_id=104;tx.body.load_chunk.crc32^=1;TEST_ASSERT_EQUAL(ERR_OK,tunnel_request(9));TEST_ASSERT_EQUAL(ERR_OK,flow_channel_round());TEST_ASSERT_EQUAL(3,calls);
    TEST_ASSERT_EQUAL(ERR_OK,flow_channel_on_tunnel(9,NULL,0));tx.request_id=105;TEST_ASSERT_EQUAL(ERR_OK,tunnel_request(9));TEST_ASSERT_EQUAL(ERR_OK,flow_channel_round());TEST_ASSERT_EQUAL(3,calls);
    TEST_ASSERT_EQUAL(ERR_OK,message_codec_decode(tunnel_output[tunnel_count-1],tunnel_lengths[tunnel_count-1],&wire_frame));TEST_ASSERT_EQUAL(PRG_STATE_NOT_ALLOWED,wire_frame.body.error.code);
}
static void test_foreign_admission_pressure_cannot_release_local_deferred_request(void)
{
    hello();tunnel_setup();flow_channel_register(sbb_Frame_start_tag,deferred);
    memset(&tx,0,sizeof tx);tx.request_id=33;tx.which_body=sbb_Frame_start_tag;send_request();TEST_ASSERT_EQUAL(1,calls);
    tx.which_body=sbb_Frame_read_rows_tag;
    for(unsigned i=1;i<=15;i++){tx.target_board=0x100000000ull+i;send_request();TEST_ASSERT_FALSE(next_reply());}
    TEST_ASSERT_EQUAL(15,forwards);tx.target_board=0x200000001ull;send_request();TEST_ASSERT_TRUE(next_reply());TEST_ASSERT_EQUAL(COM_QUEUE_FULL,rx.body.error.code);TEST_ASSERT_EQUAL(15,forwards);
    tx.target_board=0;tx.which_body=sbb_Frame_start_tag;send_request();TEST_ASSERT_EQUAL(1,calls);TEST_ASSERT_FALSE(next_reply());
}
static void test_blocked_usb_and_preserved_resync_delimiter_do_not_stall_tunnel(void)
{
    hello();tunnel_setup();received_len=received_at=0;memset(&tx,0,sizeof tx);tx.which_body=sbb_Frame_values_tag;tx.body.values.items_count=1;
    TEST_ASSERT_EQUAL(ERR_OK,flow_channel_send(CHANNEL_USB,&tx,PRIORITY_VALUES));sim_usb_set_send_limit(3);TEST_ASSERT_EQUAL(ERR_OK,flow_channel_round());
    UsbEvent e={.kind=USB_DISCONNECTED};TEST_ASSERT_EQUAL(ERR_OK,flow_channel_on_usb(&e));sim_usb_set_send_limit(0);
    memset(&tx,0,sizeof tx);tx.request_id=50;tx.which_body=sbb_Frame_ping_tag;TEST_ASSERT_EQUAL(ERR_OK,tunnel_request(9));
    TEST_ASSERT_EQUAL(ERR_OK,flow_channel_round());TEST_ASSERT_EQUAL(1,tunnel_count);
    TEST_ASSERT_EQUAL(ERR_OK,message_codec_decode(tunnel_output[0],tunnel_lengths[0],&wire_frame));TEST_ASSERT_EQUAL(sbb_Frame_pong_tag,wire_frame.which_body);
    /* The USB prefix remains untouched until its delimiter can be delivered,
     * even after repeated session clears. A subsequent Hello starts cleanly. */
    sim_usb_set_send_limit(600);memset(&tx,0,sizeof tx);tx.request_id=7;tx.which_body=sbb_Frame_hello_tag;tx.body.hello.protocol_version=1;send_request();
    unsigned end=0;while(end<received_len&&received[end])end++;
    TEST_ASSERT_EQUAL(3,end);uint8_t raw[600];uint16_t len;
    TEST_ASSERT_EQUAL(COM_INTEGRITY,message_codec_unframe(received,end,raw,sizeof raw,&len));received_at=end+1;
    TEST_ASSERT_TRUE(next_reply());TEST_ASSERT_EQUAL(sbb_Frame_info_tag,rx.which_body);TEST_ASSERT_EQUAL(CHANNEL_USB,flow_channel_active_channel());
}
static void test_reverse_notification_receipts_survive_partial_delivery_and_do_not_ack_local_debug(void)
{
    hello();memset(&tx,0,sizeof tx);tx.which_body=sbb_Frame_stopped_at_tag;tx.target_board=111;tx.body.stopped_at.protothread=3;tx.body.stopped_at.sequence=123;
    uint8_t raw[600];uint16_t len;message_codec_encode(&tx,raw,sizeof raw,&len);uint32_t epoch=flow_channel_epoch();uint64_t ticket=0;
    TEST_ASSERT_EQUAL(ERR_OK,flow_channel_on_tunnel_notification(111,raw,len,epoch,&ticket));sim_usb_set_send_limit(3);pump();FlowDelivery state;
    TEST_ASSERT_EQUAL(ERR_OK,flow_channel_delivery_state(epoch,ticket,&state));TEST_ASSERT_EQUAL(FLOW_DELIVERY_PENDING,state);
    sim_usb_set_send_limit(600);pump();TEST_ASSERT_TRUE(next_reply());TEST_ASSERT_EQUAL(sbb_Frame_stopped_at_tag,rx.which_body);
    TEST_ASSERT_EQUAL(ERR_OK,flow_channel_delivery_state(epoch,ticket,&state));TEST_ASSERT_EQUAL(FLOW_DELIVERY_DELIVERED,state);
    uint8_t pending,delivered;TEST_ASSERT_EQUAL(ERR_OK,flow_channel_stop_state(3,epoch,123,&pending,&delivered));TEST_ASSERT_FALSE(pending);TEST_ASSERT_FALSE(delivered);
    flow_channel_release_delivery(epoch,ticket);TEST_ASSERT_EQUAL(COM_INVALID_MESSAGE,flow_channel_delivery_state(epoch,ticket,&state));
    TEST_ASSERT_EQUAL(COM_INVALID_MESSAGE,flow_channel_on_tunnel_notification(222,raw,len,epoch,&ticket));
    sim_usb_connect(0);pump();TEST_ASSERT_EQUAL(COM_INVALID_MESSAGE,flow_channel_on_tunnel_notification(111,raw,len,epoch,&ticket));
}
static void test_reverse_notification_receipts_are_bounded_and_report_queue_eviction(void)
{
    hello();memset(&tx,0,sizeof tx);tx.which_body=sbb_Frame_log_tag;tx.target_board=111;tx.body.log.records.size=512;
    uint8_t raw[600];uint16_t len;message_codec_encode(&tx,raw,sizeof raw,&len);uint32_t epoch=flow_channel_epoch();uint64_t tickets[8]={0};
    for(unsigned i=0;i<7;i++)TEST_ASSERT_EQUAL(ERR_OK,flow_channel_on_tunnel_notification(111,raw,len,epoch,&tickets[i]));
    memset(&tx,0,sizeof tx);tx.which_body=sbb_Frame_log_tag;tx.request_id=123;tx.body.log.records.size=512;
    TEST_ASSERT_EQUAL(ERR_OK,flow_channel_send(CHANNEL_USB,&tx,PRIORITY_REPLY));FlowDelivery state;
    TEST_ASSERT_EQUAL(ERR_OK,flow_channel_delivery_state(epoch,tickets[0],&state));TEST_ASSERT_EQUAL(FLOW_DELIVERY_EVICTED,state);
    /* Eviction does not free or forget a receipt before its CAN owner polls. */
    memset(&tx,0,sizeof tx);tx.which_body=sbb_Frame_values_tag;tx.target_board=111;message_codec_encode(&tx,raw,sizeof raw,&len);
    TEST_ASSERT_EQUAL(ERR_OK,flow_channel_on_tunnel_notification(111,raw,len,epoch,&tickets[7]));uint64_t extra=0;
    TEST_ASSERT_EQUAL(COM_QUEUE_FULL,flow_channel_on_tunnel_notification(111,raw,len,epoch,&extra));
    flow_channel_release_delivery(epoch,tickets[0]);TEST_ASSERT_EQUAL(ERR_OK,flow_channel_on_tunnel_notification(111,raw,len,epoch,&extra));
    for(unsigned i=1;i<8;i++)flow_channel_release_delivery(epoch,tickets[i]);flow_channel_release_delivery(epoch,extra);
}
static void test_new_local_hello_resets_a_logical_session_without_physical_usb_detach(void)
{
    hello();flow_channel_register(sbb_Frame_start_tag,handler);
    memset(&tx,0,sizeof tx);tx.request_id=12;tx.which_body=sbb_Frame_start_tag;send_request();TEST_ASSERT_TRUE(next_reply());TEST_ASSERT_EQUAL(1,calls);uint32_t epoch=flow_channel_epoch();
    /* Retrying the identical Hello is idempotent and keeps current state. */
    hello();TEST_ASSERT_EQUAL(epoch,flow_channel_epoch());
    memset(&tx,0,sizeof tx);tx.request_id=99;tx.which_body=sbb_Frame_hello_tag;tx.body.hello.protocol_version=1;send_request();TEST_ASSERT_TRUE(next_reply());TEST_ASSERT_EQUAL(sbb_Frame_info_tag,rx.which_body);TEST_ASSERT_NOT_EQUAL(epoch,flow_channel_epoch());
    memset(&tx,0,sizeof tx);tx.request_id=12;tx.which_body=sbb_Frame_start_tag;send_request();TEST_ASSERT_TRUE(next_reply());TEST_ASSERT_EQUAL(2,calls);
}
static void test_foreign_hello_cannot_take_over_an_active_can_controller(void)
{
    tunnel_setup();memset(&tx,0,sizeof tx);tx.request_id=1;tx.which_body=sbb_Frame_ping_tag;
    TEST_ASSERT_EQUAL(ERR_OK,tunnel_request(9));TEST_ASSERT_EQUAL(ERR_OK,flow_channel_round());uint32_t epoch=flow_channel_epoch();
    memset(&tx,0,sizeof tx);tx.request_id=2;tx.target_board=123;tx.which_body=sbb_Frame_hello_tag;tx.body.hello.protocol_version=1;send_request();
    TEST_ASSERT_TRUE(next_reply());TEST_ASSERT_NOT_EQUAL(ERR_OK,rx.body.error.code);TEST_ASSERT_EQUAL(epoch,flow_channel_epoch());TEST_ASSERT_EQUAL(CHANNEL_CAN_TUNNEL,flow_channel_active_channel());
}
static uint64_t staged_target;
static unsigned staged_boards;
static void staged_handler(FlowChannel channel,const sbb_Frame *frame)
{
    TEST_ASSERT_EQUAL(CHANNEL_USB,channel);staged_target=frame->target_board;
    if(frame->which_body==sbb_Frame_firmware_begin_tag)staged_boards=frame->body.firmware_begin.boards_count;
    handler(channel,frame);
}
static void test_firmware_targets_are_staged_locally_without_changing_other_routing(void)
{
    hello();tunnel_setup();TEST_ASSERT_EQUAL(ERR_OK,flow_channel_set_tunnel(forward_stub));
    TEST_ASSERT_EQUAL(ERR_OK,flow_channel_register(sbb_Frame_firmware_begin_tag,staged_handler));
    TEST_ASSERT_EQUAL(ERR_OK,flow_channel_register(sbb_Frame_firmware_chunk_tag,staged_handler));
    TEST_ASSERT_EQUAL(ERR_OK,flow_channel_register(sbb_Frame_firmware_end_tag,staged_handler));
    memset(&tx,0,sizeof tx);tx.request_id=20;tx.target_board=111;tx.which_body=sbb_Frame_firmware_begin_tag;
    tx.body.firmware_begin.total_size=1;send_request();TEST_ASSERT_TRUE(next_reply());
    TEST_ASSERT_EQUAL(sbb_Frame_result_tag,rx.which_body);TEST_ASSERT_EQUAL_UINT64(111,staged_target);TEST_ASSERT_EQUAL(1,calls);TEST_ASSERT_EQUAL(0,forwards);
    send_request();TEST_ASSERT_TRUE(next_reply());TEST_ASSERT_EQUAL(1,calls);
    memset(&tx,0,sizeof tx);tx.request_id=21;tx.target_board=111;tx.which_body=sbb_Frame_firmware_chunk_tag;
    tx.body.firmware_chunk.data.size=1;tx.body.firmware_chunk.data.bytes[0]=42;
    tx.body.firmware_chunk.crc32=crc32_update(0,tx.body.firmware_chunk.data.bytes,1);
    send_request();TEST_ASSERT_TRUE(next_reply());TEST_ASSERT_EQUAL(sbb_Frame_ack_tag,rx.which_body);
    TEST_ASSERT_EQUAL_UINT64(111,staged_target);TEST_ASSERT_EQUAL(0,forwards);
    memset(&tx,0,sizeof tx);tx.request_id=22;tx.target_board=111;tx.which_body=sbb_Frame_firmware_end_tag;
    send_request();TEST_ASSERT_TRUE(next_reply());TEST_ASSERT_EQUAL(sbb_Frame_result_tag,rx.which_body);TEST_ASSERT_EQUAL(3,calls);
    memset(&tx,0,sizeof tx);tx.request_id=23;tx.target_board=222;tx.which_body=sbb_Frame_ping_tag;
    send_request();TEST_ASSERT_EQUAL(1,forwards);TEST_ASSERT_EQUAL_UINT64(222,forwarded_board);
}
static void test_explicit_firmware_board_plan_survives_local_dispatch(void)
{
    hello();TEST_ASSERT_EQUAL(ERR_OK,flow_channel_register(sbb_Frame_firmware_begin_tag,staged_handler));
    memset(&tx,0,sizeof tx);tx.request_id=20;tx.which_body=sbb_Frame_firmware_begin_tag;
    tx.body.firmware_begin.boards_count=3;tx.body.firmware_begin.boards[0]=100;
    tx.body.firmware_begin.boards[1]=200;tx.body.firmware_begin.boards[2]=300;
    send_request();TEST_ASSERT_TRUE(next_reply());TEST_ASSERT_EQUAL(3,staged_boards);TEST_ASSERT_EQUAL_UINT64(0,staged_target);
}
static void test_shared_frame_lease_copies_bytes_and_releases_on_every_outcome(void)
{
    hello();uint32_t epoch=flow_channel_epoch();sbb_Frame *frame=flow_channel_frame_acquire();TEST_ASSERT_NOT_NULL(frame);
    frame->request_id=1001;frame->which_body=sbb_Frame_result_tag;frame->body.result.ok=1;
    TEST_ASSERT_EQUAL(ERR_OK,flow_channel_send_acquired(CHANNEL_USB,PRIORITY_REPLY,epoch,0));
    frame=flow_channel_frame_acquire();TEST_ASSERT_NOT_NULL(frame);TEST_ASSERT_EQUAL(0,frame->request_id);
    TEST_ASSERT_EQUAL(0,frame->which_body);frame->request_id=1002;frame->which_body=sbb_Frame_result_tag;
    TEST_ASSERT_NOT_EQUAL(ERR_OK,flow_channel_send_acquired(CHANNEL_USB,PRIORITY_REPLY,epoch+1,0));
    frame=flow_channel_frame_acquire();TEST_ASSERT_NOT_NULL(frame);frame->request_id=1003;flow_channel_frame_release();
    frame=flow_channel_frame_acquire();TEST_ASSERT_NOT_NULL(frame);TEST_ASSERT_EQUAL(0,frame->request_id);
    frame->request_id=1004;frame->which_body=sbb_Frame_result_tag;frame->body.result.error=SYS_INVALID_VALUE;
    TEST_ASSERT_EQUAL(ERR_OK,flow_channel_send_acquired(CHANNEL_USB,PRIORITY_REPLY,epoch,0));pump();
    TEST_ASSERT_TRUE(next_reply());TEST_ASSERT_EQUAL(1001,rx.request_id);TEST_ASSERT_TRUE(rx.body.result.ok);
    TEST_ASSERT_TRUE(next_reply());TEST_ASSERT_EQUAL(1004,rx.request_id);TEST_ASSERT_EQUAL(SYS_INVALID_VALUE,rx.body.result.error);
    TEST_ASSERT_FALSE(next_reply());
}
#if defined(SBB_EXPERIMENT_FLOW_FRAMES_PSRAM) && SBB_EXPERIMENT_FLOW_FRAMES_PSRAM
static void test_psram_frames_fail_closed_and_retry_after_startup_failure(void)
{
    test_reset_all();
    TEST_ASSERT_EQUAL(ERR_OK,diagnostics_init(0));
    TEST_ASSERT_EQUAL(ERR_OK,internal_bus_init());
    TEST_ASSERT_EQUAL(ERR_OK,hal_queue_create(32,sizeof(UsbEvent),&queue));
    uint32_t before,after;sim_big_memory_usage(&before,NULL);
    sim_set_big_memory_limit(before+2u*sizeof(sbb_Frame)-1u);
    TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY,flow_channel_init(queue));
    TEST_ASSERT_NULL(flow_channel_frame_acquire());
    TEST_ASSERT_EQUAL(HAL_BUSY,flow_channel_round());
    sim_big_memory_usage(&after,NULL);TEST_ASSERT_EQUAL(before,after);
    sim_set_big_memory_limit(2u*1024u*1024u);
    TEST_ASSERT_EQUAL(ERR_OK,flow_channel_init(queue));
    sbb_Frame *frame=flow_channel_frame_acquire();TEST_ASSERT_NOT_NULL(frame);
    flow_channel_frame_release();
    hello();
}
#endif
#if defined(SBB_EXPERIMENT_FLOW_REPLY_CACHE_PSRAM) && SBB_EXPERIMENT_FLOW_REPLY_CACHE_PSRAM
static void test_psram_reply_cache_keeps_eight_records_and_clear_keeps_reservation(void)
{
 hello();
 for(uint32_t id=2000;id<2008;++id)TEST_ASSERT_EQUAL(ERR_OK,flow_channel_reply_result(CHANNEL_USB,id,SYS_INVALID_VALUE,0));
 ErrorCode status;
 for(uint32_t id=2000;id<2008;++id){TEST_ASSERT_EQUAL(ERR_OK,flow_tx_reply_status(CHANNEL_USB,id,&status));TEST_ASSERT_EQUAL(SYS_INVALID_VALUE,status);}
 TEST_ASSERT_EQUAL(ERR_OK,flow_channel_reply_result(CHANNEL_USB,2008,ERR_OK,0));
 TEST_ASSERT_EQUAL(BUS_EMPTY,flow_tx_reply_status(CHANNEL_USB,2000,&status));
 for(uint32_t id=2001;id<=2008;++id)TEST_ASSERT_EQUAL(ERR_OK,flow_tx_reply_status(CHANNEL_USB,id,&status));
 uint32_t before,after;sim_big_memory_usage(&before,NULL);flow_tx_clear();sim_big_memory_usage(&after,NULL);TEST_ASSERT_EQUAL(before,after);
 TEST_ASSERT_EQUAL(BUS_EMPTY,flow_tx_reply_status(CHANNEL_USB,2008,&status));
 TEST_ASSERT_EQUAL(ERR_OK,flow_channel_init(queue));sim_big_memory_usage(&after,NULL);TEST_ASSERT_EQUAL(before,after);
}
static void test_psram_reply_cache_refuses_partial_startup_and_retries_without_leak(void)
{
 test_reset_all();TEST_ASSERT_EQUAL(ERR_OK,diagnostics_init(0));TEST_ASSERT_EQUAL(ERR_OK,internal_bus_init());TEST_ASSERT_EQUAL(ERR_OK,hal_queue_create(32,sizeof(UsbEvent),&queue));
 uint32_t before,after;sim_big_memory_usage(&before,NULL);
#if defined(SBB_EXPERIMENT_FLOW_FRAMES_PSRAM) && SBB_EXPERIMENT_FLOW_FRAMES_PSRAM
 sim_set_big_memory_limit(before+2u*sizeof(sbb_Frame));
#else
 TEST_ASSERT_GREATER_THAN(0,before);sim_set_big_memory_limit(before);
#endif
 TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY,flow_channel_init(queue));TEST_ASSERT_NULL(flow_channel_frame_acquire());TEST_ASSERT_EQUAL(HAL_BUSY,flow_channel_round());
 ErrorCode status;TEST_ASSERT_EQUAL(HAL_BUSY,flow_tx_reply_status(CHANNEL_USB,2,&status));TEST_ASSERT_EQUAL(HAL_BUSY,flow_tx_begin_target(CHANNEL_USB,2,0));flow_tx_clear();
 sim_big_memory_usage(&after,NULL);TEST_ASSERT_EQUAL(before,after);sim_set_big_memory_limit(2u*1024u*1024u);TEST_ASSERT_EQUAL(ERR_OK,flow_channel_init(queue));hello();
}
static void test_psram_reply_cache_rolls_back_after_tx_lock_failure(void)
{
 test_reset_all();TEST_ASSERT_EQUAL(ERR_OK,diagnostics_init(0));TEST_ASSERT_EQUAL(ERR_OK,internal_bus_init());TEST_ASSERT_EQUAL(ERR_OK,hal_queue_create(32,sizeof(UsbEvent),&queue));
 HalLock *extra=NULL;unsigned count=0;while(hal_lock_create(&extra)==ERR_OK){++count;TEST_ASSERT_LESS_THAN(256,count);}TEST_ASSERT_GREATER_THAN(0,count);
 uint32_t before,after;sim_big_memory_usage(&before,NULL);TEST_ASSERT_EQUAL(SYS_OUT_OF_MEMORY,flow_channel_init(queue));sim_big_memory_usage(&after,NULL);TEST_ASSERT_EQUAL(before,after);TEST_ASSERT_NULL(flow_channel_frame_acquire());
}
#endif
int main(void)
{
    UNITY_BEGIN();
#if defined(SBB_EXPERIMENT_FLOW_REPLY_CACHE_PSRAM) && SBB_EXPERIMENT_FLOW_REPLY_CACHE_PSRAM
    RUN_TEST(test_psram_reply_cache_keeps_eight_records_and_clear_keeps_reservation);
    RUN_TEST(test_psram_reply_cache_refuses_partial_startup_and_retries_without_leak);
    RUN_TEST(test_psram_reply_cache_rolls_back_after_tx_lock_failure);
#endif
#if defined(SBB_EXPERIMENT_FLOW_FRAMES_PSRAM) && SBB_EXPERIMENT_FLOW_FRAMES_PSRAM
    RUN_TEST(test_psram_frames_fail_closed_and_retry_after_startup_failure);
#endif
    RUN_TEST(test_shared_frame_lease_copies_bytes_and_releases_on_every_outcome);
    RUN_TEST(test_firmware_targets_are_staged_locally_without_changing_other_routing);
    RUN_TEST(test_explicit_firmware_board_plan_survives_local_dispatch);
    RUN_TEST(test_new_local_hello_resets_a_logical_session_without_physical_usb_detach);
    RUN_TEST(test_foreign_hello_cannot_take_over_an_active_can_controller);
    RUN_TEST(test_reverse_notification_receipts_survive_partial_delivery_and_do_not_ack_local_debug);
    RUN_TEST(test_reverse_notification_receipts_are_bounded_and_report_queue_eviction);
    RUN_TEST(test_foreign_admission_pressure_cannot_release_local_deferred_request);
    RUN_TEST(test_blocked_usb_and_preserved_resync_delimiter_do_not_stall_tunnel);
    RUN_TEST(test_virtual_controller_owns_upload_sequence_and_reset_discards_it);
    RUN_TEST(test_foreign_requests_preserve_bytes_and_scope_dedup_by_destination);
    RUN_TEST(test_tunnel_transport_failures_are_retryable_and_old_epoch_replies_are_rejected);
    RUN_TEST(test_virtual_controller_dispatch_dedup_and_owner_reset);
    RUN_TEST(test_virtual_controller_validation_and_explicit_usb_takeover);
    RUN_TEST(test_tunnel_notification_delivery_is_acknowledged_and_source_labelled);
    RUN_TEST(test_link_quality_stays_fresh_during_pings);
    RUN_TEST(test_duplicate_while_reply_is_pending);
    RUN_TEST(test_disconnect_after_partial_output_resynchronizes);
    RUN_TEST(test_cached_reply_survives_queue_rejection);
    RUN_TEST(test_hello_info_and_split_stream);
    RUN_TEST(test_bad_packet_and_overflow_resynchronize);
    RUN_TEST(test_handshake_required_and_wrong_version);
    RUN_TEST(test_handler_duplicate_and_remote_target);
    RUN_TEST(test_unknown_handler);
    RUN_TEST(test_ping_and_link_timeout);
    RUN_TEST(test_physical_disconnect_clears_reply_cache);
    RUN_TEST(test_full_notification_queue_delivers_reply_and_drops_exactly_one);RUN_TEST(test_priority_and_partial_write);
    RUN_TEST(test_partial_packet_is_not_preempted);
    RUN_TEST(test_chunks_missing_crc_and_repeated_ack);
    RUN_TEST(test_chunk_handler_failure_does_not_advance);
    RUN_TEST(test_values_batches_events_and_unsubscribe);
    RUN_TEST(test_subscription_limit_and_owned_write);
    RUN_TEST(test_safety_fault_is_automatically_forwarded_and_session_scoped);
    RUN_TEST(test_optional_hardware_info_distinguishes_unknown_absent_present);
    return UNITY_END();
}
