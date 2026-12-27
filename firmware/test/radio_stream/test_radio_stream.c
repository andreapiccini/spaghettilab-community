/** Actual Flow -> HAL byte stream, mutual handshake, owner and TX lifecycle. */
#include <string.h>
#include "unity.h"
#include "test_support.h"
#include "settings.h"
#include "flow_channel.h"
#include "radio_pairing.h"
#include "radio_protocol.h"
#include "message_codec.h"
#include "diagnostics.h"
#include "internal_bus.h"
#include "hal_system.h"
#include "sim_control.h"
#include "error_codes.h"
static HalQueue *queue;
static sbb_Frame tx;
static sbb_Frame rx;
static sbb_Frame forwarded;
static uint8_t bytes[8192];
static uint8_t psk[32];
static unsigned size;
static unsigned at;
static unsigned calls;
static unsigned forwards;
static RadioSecurity client;
static RadioTransport kind;
static uint32_t peer;
static uint64_t uid;

static ErrorCode roundFlow(void)
{
    UsbEvent e;

    while (hal_queue_receive(queue, &e, 0) == ERR_OK)
    {
        TEST_ASSERT_EQUAL(ERR_OK, flow_channel_on_usb(&e));
    }
    return flow_channel_round();
}

static void usbSend(void)
{
    uint8_t raw[600];
    uint8_t wire[600];
    uint16_t n;
    uint16_t m;
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_encode(&tx, raw, sizeof raw, &n));
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_frame(raw, n, wire, sizeof wire, &m));
    simUsbInject(wire, m);
    (void)roundFlow();
}

static void usbReply(void)
{
    unsigned n = simUsbTake(bytes, sizeof bytes);
    TEST_ASSERT_GREATER_THAN(0, n);
    unsigned end = 0;

    while (end < n && bytes[end])
    {
        end++;
    }
    uint8_t raw[600];
    uint16_t len;
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_unframe(bytes, (uint16_t)end, raw, sizeof raw, &len));
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_decode(raw, len, &rx));
}

static void usbHello(unsigned id)
{
    memset(&tx, 0, sizeof tx);
    tx.request_id = id;
    tx.which_body = sbb_Frame_hello_tag;
    tx.body.hello.protocol_version = 1;
    usbSend();
    usbReply();
    TEST_ASSERT_EQUAL(sbb_Frame_info_tag, rx.which_body);
}

void setUp(void)
{
    test_reset_all();
    diagnostics_init(0);
    internal_bus_init();
    calls = forwards = 0;
    size = at = 0;
    peer = 0;
    kind = RADIO_WIFI;
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_create(32, sizeof(UsbEvent), &queue));
    TEST_ASSERT_EQUAL(ERR_OK, flow_channel_init(queue));
    usbHello(1);
    uid = rx.body.info.unique_id;
    memset(&tx, 0, sizeof tx);
    tx.request_id = 2;
    tx.which_body = sbb_Frame_radio_control_tag;
    tx.body.radio_control.action = sbb_RadioControl_Action_WIFI_START;
    strcpy(tx.body.radio_control.ssid, "test");
    strcpy(tx.body.radio_control.password, "temporary-test-code");
    tx.body.radio_control.port = 3333;
    usbSend();
    usbReply();
    TEST_ASSERT_EQUAL(ERR_OK, rx.body.radio_control.error);
    tx.request_id = 3;
    memset(&tx.body.radio_control, 0, sizeof tx.body.radio_control);
    tx.body.radio_control.action = sbb_RadioControl_Action_BLE_START;
    usbSend();
    usbReply();
    TEST_ASSERT_EQUAL(ERR_OK, rx.body.radio_control.error);
    tx.request_id = 4;
    tx.body.radio_control.action = sbb_RadioControl_Action_PAIR;
    usbSend();
    usbReply();
    TEST_ASSERT_EQUAL(ERR_OK, rx.body.radio_control.error);
    TEST_ASSERT_EQUAL(16, rx.body.radio_control.pairing_code.size);
    radio_pairing_derive(rx.body.radio_control.pairing_code.bytes, uid, psk);
    simUsbConnect(0);
    TEST_ASSERT_EQUAL(ERR_OK, roundFlow());
    radioSecurityClear(&client);
}

void tearDown(void)
{
}

static void take(void)
{
    size += simRadioTake(kind, peer, bytes + size, (uint16_t)(sizeof bytes - size));
}

static void radioReply(uint8_t secure)
{
    take();
    unsigned end = at;

    while (end < size && bytes[end])
    {
        end++;
    }
    TEST_ASSERT_LESS_THAN(size, end);
    uint8_t raw[600];
    uint16_t n;
    TEST_ASSERT_EQUAL(ERR_OK,
                      message_codec_unframe(bytes + at, (uint16_t)(end - at), raw, sizeof raw, &n));
    UNITY_INT selectedActual;
    if (secure)
    {
        selectedActual = radio_security_open(&client, raw, n, &rx);
    }
    else
    {
        selectedActual = message_codec_decode(raw, n, &rx);
    }
    TEST_ASSERT_EQUAL(ERR_OK, selectedActual);
    at = end + 1;
}

static void radioSend(uint8_t secure)
{
    uint8_t raw[600];
    uint8_t wire[600];
    uint16_t n;
    uint16_t m;
    UNITY_INT selectedActual2;
    if (secure)
    {
        selectedActual2 = radioSecuritySeal(&client, &tx, raw, sizeof raw, &n);
    }
    else
    {
        selectedActual2 = message_codec_encode(&tx, raw, sizeof raw, &n);
    }
    TEST_ASSERT_EQUAL(ERR_OK, selectedActual2);
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_frame(raw, n, wire, sizeof wire, &m));
    TEST_ASSERT_EQUAL(ERR_OK, simRadioInject(kind, peer, wire, m));
    (void)roundFlow();
}

static void connectPeer(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, simRadioPeer(kind, 1, &peer));
    TEST_ASSERT_EQUAL(ERR_OK, roundFlow());
    size = at = 0;
}

static void authenticate(void)
{
    connectPeer();
    memset(&tx, 0, sizeof tx);
    tx.request_id = 10;
    tx.which_body = sbb_Frame_radio_handshake_tag;
    tx.body.radio_handshake.client_nonce.size = 32;

    for (unsigned i = 0; i < 32; i++)
    {
        tx.body.radio_handshake.client_nonce.bytes[i] = (uint8_t)(i + peer);
    }
    radioSend(0);
    radioReply(0);
    TEST_ASSERT_EQUAL(sbb_Frame_radio_handshake_tag, rx.which_body);
    TEST_ASSERT_EQUAL(sbb_RadioHandshake_Stage_CHALLENGE, rx.body.radio_handshake.stage);
    RadioChallenge c = {
        .uid = uid, .session = rx.body.radio_handshake.session, .transport = (uint8_t)kind};
    memcpy(c.client_nonce, rx.body.radio_handshake.client_nonce.bytes, 32);
    memcpy(c.nonce, rx.body.radio_handshake.nonce.bytes, 32);
    uint8_t proof[32];
    uint8_t nonce[32];
    radio_pairing_proof(psk, &c, 0, proof);
    TEST_ASSERT_EQUAL_MEMORY(proof, rx.body.radio_handshake.proof.bytes, 32);
    memset(&tx, 0, sizeof tx);
    tx.request_id = 11;
    tx.which_body = sbb_Frame_radio_handshake_tag;
    tx.body.radio_handshake.stage = sbb_RadioHandshake_Stage_AUTH;
    tx.body.radio_handshake.session = c.session;
    tx.body.radio_handshake.proof.size = 32;
    radio_pairing_proof(psk, &c, 1, tx.body.radio_handshake.proof.bytes);
    radioSend(0);
    radioReply(0);
    TEST_ASSERT_EQUAL(sbb_RadioHandshake_Stage_ACCEPT, rx.body.radio_handshake.stage);
    radio_pairing_proof(psk, &c, 2, proof);
    TEST_ASSERT_EQUAL_MEMORY(proof, rx.body.radio_handshake.proof.bytes, 32);
    radio_pairing_session_nonce(&c, nonce);
    TEST_ASSERT_EQUAL(ERR_OK, radio_security_start(&client, psk, uid, c.session, nonce, 0));
    size = at = 0;
}

static void login(void)
{
    authenticate();
    uint8_t linked;
    flow_channel_linked(&linked);
    TEST_ASSERT_FALSE(linked);
    memset(&tx, 0, sizeof tx);
    tx.request_id = 20;
    tx.which_body = sbb_Frame_hello_tag;
    tx.body.hello.protocol_version = 1;
    radioSend(1);
    radioReply(1);
    TEST_ASSERT_EQUAL(sbb_Frame_info_tag, rx.which_body);
    flow_channel_linked(&linked);
    TEST_ASSERT_TRUE(linked);
    UNITY_INT selectedExpected;
    if (kind == RADIO_WIFI)
    {
        selectedExpected = CHANNEL_WIFI;
    }
    else
    {
        selectedExpected = CHANNEL_BLE;
    }
    TEST_ASSERT_EQUAL(selectedExpected, flow_channel_active_channel());
    size = at = 0;
}

static void handle(FlowChannel channel, const sbb_Frame *frame)
{
    calls++;
    TEST_ASSERT_EQUAL(0, frame->security.size);
    (void)flow_channel_reply_result(channel, frame->request_id, ERR_OK, 0);
}

static void test_authentication_before_dispatch_and_fresh_cached_reply_counter(void)
{
    connectPeer();
    memset(&tx, 0, sizeof tx);
    tx.request_id = 50;
    tx.which_body = sbb_Frame_hello_tag;
    tx.body.hello.protocol_version = 1;
    radioSend(0);
    take();
    TEST_ASSERT_EQUAL(0, size);
    uint8_t linked;
    flow_channel_linked(&linked);
    TEST_ASSERT_FALSE(linked);
    TEST_ASSERT_EQUAL(ERR_OK, simRadioPeer(kind, 0, &peer));
    (void)roundFlow();
    login();
    TEST_ASSERT_EQUAL(ERR_OK, flow_channel_register(sbb_Frame_read_rows_tag, handle));
    memset(&tx, 0, sizeof tx);
    tx.request_id = 51;
    tx.which_body = sbb_Frame_read_rows_tag;
    radioSend(1);
    radioReply(1);
    TEST_ASSERT_EQUAL(1, calls);
    uint64_t before = client.rx;
    memset(&tx.security, 0, sizeof tx.security);
    radioSend(1);
    radioReply(1);
    TEST_ASSERT_EQUAL(1, calls);
    TEST_ASSERT_GREATER_THAN(before, client.rx);
}

static void test_authentication_without_hello_never_owns_and_expires(void)
{
    authenticate();
    memset(&tx, 0, sizeof tx);
    tx.request_id = 22;
    tx.which_body = sbb_Frame_ping_tag;
    radioSend(1);
    take();
    TEST_ASSERT_EQUAL(0, size);
    uint8_t linked;
    flow_channel_linked(&linked);
    TEST_ASSERT_FALSE(linked);
    simAdvanceUs(5000001);
    (void)roundFlow();
    RadioStatus status;
    hal_radio_link_status(kind, &status);
    TEST_ASSERT_FALSE(status.connected);
}

static void test_usb_priority_and_nonlocal_hello_cannot_takeover(void)
{
    usbHello(6);
    connectPeer();
    RadioStatus status;
    hal_radio_link_status(kind, &status);
    TEST_ASSERT_FALSE(status.connected);
    simUsbConnect(0);
    (void)roundFlow();
    login();
    memset(&tx, 0, sizeof tx);
    tx.request_id = 30;
    tx.which_body = sbb_Frame_hello_tag;
    tx.body.hello.protocol_version = 1;
    tx.target_board = 999;
    usbSend();
    usbReply();
    TEST_ASSERT_EQUAL(sbb_Frame_error_tag, rx.which_body);
    TEST_ASSERT_EQUAL(CHANNEL_WIFI, flow_channel_active_channel());
    usbHello(31);
    hal_radio_link_status(kind, &status);
    TEST_ASSERT_FALSE(status.connected);
    TEST_ASSERT_EQUAL(CHANNEL_USB, flow_channel_active_channel());
}

static void fill(unsigned n)
{
    uint8_t filler[1024] = {0};
    uint16_t sent = 0;
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_send(kind, peer, filler, (uint16_t)n, &sent));
    TEST_ASSERT_EQUAL(n, sent);
}

static void logFrame(unsigned id)
{
    memset(&tx, 0, sizeof tx);
    tx.request_id = id;
    tx.which_body = sbb_Frame_log_tag;
    tx.body.log.records.size = 512;
    memset(tx.body.log.records.bytes, 0x55, 512);
}

static void urgent(unsigned id)
{
    memset(&tx, 0, sizeof tx);
    tx.request_id = id;
    tx.which_body = sbb_Frame_result_tag;
    tx.body.result.ok = 1;
    TEST_ASSERT_EQUAL(ERR_OK,
                      flow_channel_send(flow_channel_active_channel(), &tx, PRIORITY_REPLY));
}

static void test_zero_progress_can_reorder_but_partial_packet_is_pinned(void)
{
    login();
    fill(1024);
    logFrame(0);
    TEST_ASSERT_EQUAL(ERR_OK, flow_channel_send(CHANNEL_WIFI, &tx, PRIORITY_LOG));
    TEST_ASSERT_EQUAL(HAL_BUSY, roundFlow());
    urgent(71);
    uint8_t discard[1024];
    TEST_ASSERT_EQUAL(1024, simRadioTake(kind, peer, discard, sizeof discard));
    TEST_ASSERT_EQUAL(ERR_OK, roundFlow());
    radioReply(1);
    TEST_ASSERT_EQUAL(71, rx.request_id);
    radioReply(1);
    TEST_ASSERT_EQUAL(sbb_Frame_log_tag, rx.which_body);
    size = at = 0;
    fill(900);
    logFrame(0);
    TEST_ASSERT_EQUAL(ERR_OK, flow_channel_send(CHANNEL_WIFI, &tx, PRIORITY_LOG));
    TEST_ASSERT_EQUAL(HAL_BUSY, roundFlow());
    urgent(72);
    TEST_ASSERT_EQUAL(1024, simRadioTake(kind, peer, discard, sizeof discard));
    memcpy(bytes, discard + 900, 124);
    size = 124;
    TEST_ASSERT_EQUAL(ERR_OK, roundFlow());
    radioReply(1);
    TEST_ASSERT_EQUAL(sbb_Frame_log_tag, rx.which_body);
    radioReply(1);
    TEST_ASSERT_EQUAL(72, rx.request_id);
}

static void test_logical_hello_resynchronizes_partial_wire_without_resetting_keys(void)
{
    login();
    fill(900);
    logFrame(0);
    TEST_ASSERT_EQUAL(ERR_OK, flow_channel_send(CHANNEL_WIFI, &tx, PRIORITY_LOG));
    (void)roundFlow();
    uint32_t epoch = flow_channel_epoch();
    memset(&tx, 0, sizeof tx);
    tx.request_id = 90;
    tx.which_body = sbb_Frame_hello_tag;
    tx.body.hello.protocol_version = 1;
    radioSend(1);
    TEST_ASSERT_NOT_EQUAL(epoch, flow_channel_epoch());
    uint8_t discard[1024];
    TEST_ASSERT_EQUAL(1024, simRadioTake(kind, peer, discard, sizeof discard));
    TEST_ASSERT_EQUAL(ERR_OK, roundFlow());
    take();
    TEST_ASSERT_GREATER_THAN(1, size);
    TEST_ASSERT_EQUAL(0, bytes[0]);
    at = 1;
    radioReply(1);
    TEST_ASSERT_EQUAL(sbb_Frame_info_tag, rx.which_body);
    TEST_ASSERT_GREATER_THAN(1, client.rx);
}

static void test_bad_mac_and_replay_cannot_refresh_keepalive(void)
{
    login();
    memset(&tx, 0, sizeof tx);
    tx.request_id = 24;
    tx.which_body = sbb_Frame_ping_tag;
    uint8_t raw[600];
    uint8_t wire[600];
    uint16_t n;
    uint16_t m;
    TEST_ASSERT_EQUAL(ERR_OK, radioSecuritySeal(&client, &tx, raw, sizeof raw, &n));
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_frame(raw, n, wire, sizeof wire, &m));
    TEST_ASSERT_EQUAL(ERR_OK, simRadioInject(kind, peer, wire, m));
    (void)roundFlow();
    radioReply(1);
    TEST_ASSERT_EQUAL(sbb_Frame_pong_tag, rx.which_body);
    size = at = 0;
    simAdvanceUs(2900000);
    TEST_ASSERT_EQUAL(ERR_OK, simRadioInject(kind, peer, wire, m));
    (void)roundFlow();
    raw[n - 1] ^= 1;
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_frame(raw, n, wire, sizeof wire, &m));
    TEST_ASSERT_EQUAL(ERR_OK, simRadioInject(kind, peer, wire, m));
    (void)roundFlow();
    simAdvanceUs(100001);
    (void)roundFlow();
    RadioStatus status;
    hal_radio_link_status(kind, &status);
    TEST_ASSERT_FALSE(status.connected);
}

static ErrorCode forward(uint64_t board, const uint8_t *raw, uint16_t n)
{
    forwards++;
    TEST_ASSERT_EQUAL(999, board);
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_decode(raw, n, &forwarded));
    TEST_ASSERT_EQUAL(0, forwarded.security.size);
    return ERR_OK;
}

static void test_can_forward_strips_security_and_reply_notification_are_resealed(void)
{
    login();
    TEST_ASSERT_EQUAL(ERR_OK, flow_channel_set_tunnel(forward));
    memset(&tx, 0, sizeof tx);
    tx.request_id = 80;
    tx.which_body = sbb_Frame_read_rows_tag;
    tx.target_board = 999;
    radioSend(1);
    TEST_ASSERT_EQUAL(1, forwards);
    TEST_ASSERT_EQUAL(80, forwarded.request_id);
    memset(&tx, 0, sizeof tx);
    tx.request_id = 80;
    tx.which_body = sbb_Frame_result_tag;
    tx.body.result.ok = 1;
    uint8_t raw[600];
    uint16_t n;
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_encode(&tx, raw, sizeof raw, &n));
    TEST_ASSERT_EQUAL(ERR_OK, flow_channel_on_tunnel_reply(999, raw, n, flow_channel_epoch()));
    (void)roundFlow();
    radioReply(1);
    TEST_ASSERT_EQUAL(80, rx.request_id);
    size = at = 0;
    memset(&tx, 0, sizeof tx);
    tx.target_board = 999;
    tx.which_body = sbb_Frame_fault_tag;
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_encode(&tx, raw, sizeof raw, &n));
    uint64_t ticket = 0;
    TEST_ASSERT_EQUAL(
        ERR_OK, flow_channel_on_tunnel_notification(999, raw, n, flow_channel_epoch(), &ticket));
    (void)roundFlow();
    radioReply(1);
    TEST_ASSERT_EQUAL(999, rx.target_board);
    TEST_ASSERT_EQUAL(sbb_Frame_fault_tag, rx.which_body);
    FlowDelivery delivery;
    TEST_ASSERT_EQUAL(ERR_OK, flow_channel_delivery_state(flow_channel_epoch(), ticket, &delivery));
    TEST_ASSERT_EQUAL(FLOW_DELIVERY_DELIVERED, delivery);
}

static void test_authenticated_radio_cannot_revoke_and_second_transport_cannot_steal(void)
{
    login();
    memset(&tx, 0, sizeof tx);
    tx.request_id = 88;
    tx.which_body = sbb_Frame_radio_control_tag;
    tx.body.radio_control.action = sbb_RadioControl_Action_REVOKE;
    radioSend(1);
    radioReply(1);
    TEST_ASSERT_EQUAL(sbb_Frame_error_tag, rx.which_body);
    TEST_ASSERT_EQUAL(HAL_FORBIDDEN, rx.body.error.code);
    uint8_t stored[32];
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_secret_get(stored));
    TEST_ASSERT_EQUAL_MEMORY(psk, stored, 32);
    uint32_t other;
    TEST_ASSERT_EQUAL(ERR_OK, simRadioPeer(RADIO_BLE, 1, &other));
    (void)roundFlow();
    RadioStatus status;
    hal_radio_link_status(RADIO_BLE, &status);
    TEST_ASSERT_FALSE(status.connected);
    TEST_ASSERT_EQUAL(CHANNEL_WIFI, flow_channel_active_channel());
}

static void test_ble_model_uses_same_authenticated_flow_not_an_extra_owner(void)
{
    kind = RADIO_BLE;
    login();
    memset(&tx, 0, sizeof tx);
    tx.request_id = 28;
    tx.which_body = sbb_Frame_ping_tag;
    radioSend(1);
    radioReply(1);
    TEST_ASSERT_EQUAL(sbb_Frame_pong_tag, rx.which_body);
}

static void test_maximum_contract_samples_fit_authenticated_budget(void)
{
    login();
    memset(&tx, 0, sizeof tx);
    tx.which_body = sbb_Frame_samples_tag;
    tx.target_board = UINT64_MAX;
    tx.body.samples.capture_id = UINT32_MAX;
    tx.body.samples.index = 1023;
    tx.body.samples.trigger_sample = 262143;
    tx.body.samples.watchpoint = 255;
    tx.body.samples.watch_generation = UINT32_MAX;
    tx.body.samples.last = 1;
    tx.body.samples.data.size = 512;
    uint8_t raw[600];
    uint16_t n;
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_encode(&tx, raw, FLOW_RADIO_RAW_MAX, &n));
    TEST_ASSERT_EQUAL(
        ERR_OK,
        flow_channel_send_session(CHANNEL_WIFI, &tx, PRIORITY_VALUES, flow_channel_epoch(), 1));
    (void)roundFlow();
    radioReply(1);
    TEST_ASSERT_EQUAL(512, rx.body.samples.data.size);
}

static ErrorCode factory_begin(void)
{
    return ERR_OK;
}

static ErrorCode factory_poll(void)
{
    return ERR_OK;
}

static void factory_finish(ErrorCode status)
{
    TEST_ASSERT_EQUAL(ERR_OK, status);
}

static void test_factory_reset_keeps_only_final_ack_keys_and_waits_for_hal_drain(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, settings_flow_init());
    TEST_ASSERT_EQUAL(ERR_OK,
                      settings_register_factory(factory_begin, factory_poll, factory_finish));
    TEST_ASSERT_EQUAL(ERR_OK, flow_channel_register(sbb_Frame_read_rows_tag, handle));
    login();
    memset(&tx, 0, sizeof tx);
    tx.request_id = 100;
    tx.which_body = sbb_Frame_factory_reset_tag;
    tx.body.factory_reset.confirm = 1;
    radioSend(1);
    memset(&tx, 0, sizeof tx);
    tx.request_id = 101;
    tx.which_body = sbb_Frame_read_rows_tag;
    radioSend(1);
    TEST_ASSERT_EQUAL(0, calls);
    logFrame(0);
    TEST_ASSERT_EQUAL(HAL_FORBIDDEN, flow_channel_send(CHANNEL_WIFI, &tx, PRIORITY_LOG));
    TEST_ASSERT_EQUAL(ERR_OK, settings_flow_round());
    uint8_t stored[32];
    TEST_ASSERT_EQUAL(HAL_UNKNOWN_ID, hal_radio_secret_get(stored));
    simAdvanceUs(200000);
    TEST_ASSERT_EQUAL(HAL_BUSY, settings_flow_round());
    TEST_ASSERT_FALSE(simRestartRequested());
    TEST_ASSERT_TRUE(flow_channel_tx_pending(flow_channel_epoch()));
    (void)roundFlow();
    uint16_t pending = 0;
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_tx_pending(kind, peer, &pending));
    TEST_ASSERT_GREATER_THAN(0, pending);
    TEST_ASSERT_EQUAL(HAL_BUSY, settings_flow_round());
    TEST_ASSERT_FALSE(simRestartRequested());
    radioReply(1);
    TEST_ASSERT_EQUAL(100, rx.request_id);
    TEST_ASSERT_EQUAL(sbb_Frame_result_tag, rx.which_body);
    TEST_ASSERT_TRUE(rx.body.result.ok);
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_tx_pending(kind, peer, &pending));
    TEST_ASSERT_EQUAL(0, pending);
    (void)roundFlow();
    TEST_ASSERT_EQUAL(HAL_BUSY, settings_flow_round());
    TEST_ASSERT_FALSE(simRestartRequested());
    simAdvanceUs(100001);
    (void)roundFlow();
    TEST_ASSERT_EQUAL(ERR_OK, settings_flow_round());
    TEST_ASSERT_TRUE(simRestartRequested());
}

static void test_reconnect_cannot_reuse_old_keys_or_partial_input(void)
{
    login();
    memset(&tx, 0, sizeof tx);
    tx.request_id = 29;
    tx.which_body = sbb_Frame_ping_tag;
    uint8_t raw[600];
    uint8_t wire[600];
    uint16_t n;
    uint16_t m;
    TEST_ASSERT_EQUAL(ERR_OK, radioSecuritySeal(&client, &tx, raw, sizeof raw, &n));
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_frame(raw, n, wire, sizeof wire, &m));
    TEST_ASSERT_EQUAL(ERR_OK, simRadioInject(kind, peer, wire, m / 2));
    (void)roundFlow();
    uint32_t old = peer;
    TEST_ASSERT_EQUAL(ERR_OK, simRadioPeer(kind, 0, &old));
    login();
    TEST_ASSERT_NOT_EQUAL(old, peer);
    size = at = 0;
    TEST_ASSERT_EQUAL(ERR_OK, simRadioInject(kind, peer, wire, m));
    (void)roundFlow();
    take();
    TEST_ASSERT_EQUAL(0, size);
    memset(&tx, 0, sizeof tx);
    tx.request_id = 30;
    tx.which_body = sbb_Frame_ping_tag;
    radioSend(1);
    radioReply(1);
    TEST_ASSERT_EQUAL(sbb_Frame_pong_tag, rx.which_body);
}

static void test_oversized_input_discards_through_delimiter_and_recovers(void)
{
    login();
    uint8_t noise[500];
    memset(noise, 1, sizeof noise);

    for (unsigned i = 0; i < 3; i++)
    {
        TEST_ASSERT_EQUAL(ERR_OK, simRadioInject(kind, peer, noise, sizeof noise));
        (void)roundFlow();
    }
    memset(&tx, 0, sizeof tx);
    tx.request_id = 91;
    tx.which_body = sbb_Frame_ping_tag;
    radioSend(1);
    take();
    TEST_ASSERT_EQUAL(0, size);
    memset(&tx.security, 0, sizeof tx.security);
    tx.request_id = 92;
    radioSend(1);
    radioReply(1);
    TEST_ASSERT_EQUAL(sbb_Frame_pong_tag, rx.which_body);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_oversized_input_discards_through_delimiter_and_recovers);
    RUN_TEST(test_factory_reset_keeps_only_final_ack_keys_and_waits_for_hal_drain);
    RUN_TEST(test_reconnect_cannot_reuse_old_keys_or_partial_input);
    RUN_TEST(test_authentication_before_dispatch_and_fresh_cached_reply_counter);
    RUN_TEST(test_authentication_without_hello_never_owns_and_expires);
    RUN_TEST(test_usb_priority_and_nonlocal_hello_cannot_takeover);
    RUN_TEST(test_zero_progress_can_reorder_but_partial_packet_is_pinned);
    RUN_TEST(test_logical_hello_resynchronizes_partial_wire_without_resetting_keys);
    RUN_TEST(test_bad_mac_and_replay_cannot_refresh_keepalive);
    RUN_TEST(test_can_forward_strips_security_and_reply_notification_are_resealed);
    RUN_TEST(test_authenticated_radio_cannot_revoke_and_second_transport_cannot_steal);
    RUN_TEST(test_ble_model_uses_same_authenticated_flow_not_an_extra_owner);
    RUN_TEST(test_maximum_contract_samples_fit_authenticated_budget);
    return UNITY_END();
}
