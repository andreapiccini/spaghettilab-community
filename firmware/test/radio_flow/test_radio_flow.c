#include <string.h>
#include "unity.h"
#include "test_support.h"
#include "flow_channel.h"
#include "radio_pairing.h"
#include "radio_protocol.h"
#include "message_codec.h"
#include "internal_bus.h"
#include "diagnostics.h"
#include "hal_system.h"
#include "sim_control.h"
#include "error_codes.h"
static HalQueue *queue;
static sbb_Frame tx;
static sbb_Frame rx;
static uint8_t received[4096];
static unsigned size;
static unsigned at;
static unsigned tunnelCalls;

void setUp(void)
{
    test_reset_all();
    TEST_ASSERT_EQUAL(ERR_OK, diagnostics_init(0));
    TEST_ASSERT_EQUAL(ERR_OK, internal_bus_init());
    TEST_ASSERT_EQUAL(ERR_OK, hal_queue_create(32, sizeof(UsbEvent), &queue));
    TEST_ASSERT_EQUAL(ERR_OK, flow_channel_init(queue));
    memset(&tx, 0, sizeof tx);
    size = at = tunnelCalls = 0;
}

void tearDown(void)
{
}

static void roundFlow(void)
{
    UsbEvent e;

    while (hal_queue_receive(queue, &e, 0) == ERR_OK)
    {
        TEST_ASSERT_EQUAL(ERR_OK, flow_channel_on_usb(&e));
    }
    TEST_ASSERT_EQUAL(ERR_OK, flow_channel_round());
    size += simUsbTake(received + size, sizeof received - size);
}

static void sendRaw(const uint8_t *raw, uint16_t n)
{
    uint8_t packet[600];
    uint16_t wire;
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_frame(raw, n, packet, sizeof packet, &wire));
    simUsbInject(packet, wire);
    roundFlow();
}

static void sendFrame(void)
{
    uint8_t raw[600];
    uint16_t n;
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_encode(&tx, raw, sizeof raw, &n));
    sendRaw(raw, n);
}

static void reply(void)
{
    unsigned end = at;

    while (end < size && received[end])
    {
        end++;
    }
    TEST_ASSERT_LESS_THAN(size, end);
    uint8_t raw[600];
    uint16_t n;
    TEST_ASSERT_EQUAL(
        ERR_OK, message_codec_unframe(received + at, (uint16_t)(end - at), raw, sizeof raw, &n));
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_decode(raw, n, &rx));
    at = end + 1;
}

static void hello(void)
{
    memset(&tx, 0, sizeof tx);
    tx.request_id = 1;
    tx.which_body = sbb_Frame_hello_tag;
    tx.body.hello.protocol_version = 1;
    sendFrame();
    reply();
    TEST_ASSERT_EQUAL(sbb_Frame_info_tag, rx.which_body);
}

static void control(unsigned id, sbb_RadioControl_Action action)
{
    memset(&tx, 0, sizeof tx);
    tx.request_id = id;
    tx.which_body = sbb_Frame_radio_control_tag;
    tx.body.radio_control.action = action;
}

static void start(void)
{
    control(2, sbb_RadioControl_Action_WIFI_START);
    strcpy(tx.body.radio_control.ssid, "radio-test");
    strcpy(tx.body.radio_control.password, "temporary-test-code");
    tx.body.radio_control.port = 3333;
    sendFrame();
    reply();
    TEST_ASSERT_EQUAL(sbb_Frame_radio_control_tag, rx.which_body);
    TEST_ASSERT_EQUAL(ERR_OK, rx.body.radio_control.error);
}

static void test_status_default_off_allocates_no_radio_state_and_never_echoes_credentials(void)
{
    hello();
    uint32_t before;
    uint32_t after;
    simBigMemoryUsage(&before, NULL);
    control(2, sbb_RadioControl_Action_STATUS);
    sendFrame();
    reply();
    TEST_ASSERT_EQUAL(sbb_Frame_radio_control_tag, rx.which_body);
    TEST_ASSERT_EQUAL(ERR_OK, rx.body.radio_control.error);
    TEST_ASSERT_FALSE(rx.body.radio_control.enabled);
    TEST_ASSERT_FALSE(rx.body.radio_control.paired);
    TEST_ASSERT_EQUAL(0, rx.body.radio_control.pairing_code.size);
    TEST_ASSERT_EQUAL_STRING("", rx.body.radio_control.password);
    TEST_ASSERT_EQUAL_STRING("", rx.body.radio_control.ssid);
    simBigMemoryUsage(&after, NULL);
    TEST_ASSERT_EQUAL(before, after);
}

static void test_usb_start_pair_dedup_stop_revoke_crosses_actual_flow_and_storage(void)
{
    hello();
    start();
    TEST_ASSERT_TRUE(rx.body.radio_control.enabled);
    TEST_ASSERT_EQUAL(sbb_RadioControl_LinkState_LISTENING, rx.body.radio_control.wifi_state);
    TEST_ASSERT_EQUAL_STRING("", rx.body.radio_control.password);
    uint32_t peer;
    TEST_ASSERT_EQUAL(ERR_OK, simRadioPeer(RADIO_WIFI, 1, &peer));
    control(3, sbb_RadioControl_Action_PAIR);
    sendFrame();
    reply();
    TEST_ASSERT_EQUAL(ERR_OK, rx.body.radio_control.error);
    TEST_ASSERT_EQUAL(16, rx.body.radio_control.pairing_code.size);
    TEST_ASSERT_TRUE(rx.body.radio_control.paired);
    uint8_t code[16];
    uint8_t expected[32];
    uint8_t stored[32];
    memcpy(code, rx.body.radio_control.pairing_code.bytes, 16);
    radio_pairing_derive(code, rx.body.radio_control.board, expected);
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_secret_get(stored));
    TEST_ASSERT_EQUAL_MEMORY(expected, stored, 32);
    RadioStatus status;
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_link_status(RADIO_WIFI, &status));
    TEST_ASSERT_FALSE(status.connected);
    sendFrame();
    reply();
    TEST_ASSERT_EQUAL_MEMORY(
        code, rx.body.radio_control.pairing_code.bytes, 16); /* dedup never regenerates */
    control(4, sbb_RadioControl_Action_STOP);
    sendFrame();
    reply();
    TEST_ASSERT_FALSE(rx.body.radio_control.enabled);
    TEST_ASSERT_TRUE(rx.body.radio_control.paired);
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_secret_get(stored));
    TEST_ASSERT_EQUAL_MEMORY(expected, stored, 32);
    control(5, sbb_RadioControl_Action_REVOKE);
    sendFrame();
    reply();
    TEST_ASSERT_EQUAL(ERR_OK, rx.body.radio_control.error);
    TEST_ASSERT_FALSE(rx.body.radio_control.paired);
    TEST_ASSERT_EQUAL(HAL_UNKNOWN_ID, hal_radio_secret_get(stored));
}

static ErrorCode tunnel(uint64_t board, const uint8_t *raw, uint16_t n)
{
    (void)board;
    (void)raw;
    (void)n;
    tunnelCalls++;
    return ERR_OK;
}

static void test_can_and_foreign_control_cannot_pair_configure_or_open_an_owner(void)
{
    control(1, sbb_RadioControl_Action_REVOKE);
    uint8_t raw[600];
    uint16_t n;
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_encode(&tx, raw, sizeof raw, &n));
    TEST_ASSERT_EQUAL(COM_INVALID_MESSAGE, flow_channel_on_tunnel(9, raw, n));
    uint8_t linked;
    flow_channel_linked(&linked);
    TEST_ASSERT_FALSE(linked);
    hello();
    TEST_ASSERT_EQUAL(ERR_OK, flow_channel_set_tunnel(tunnel));
    control(2, sbb_RadioControl_Action_WIFI_START);
    tx.target_board = 999;
    strcpy(tx.body.radio_control.ssid, "bad-route");
    strcpy(tx.body.radio_control.password, "temporary-test-code");
    tx.body.radio_control.port = 3333;
    sendFrame();
    reply();
    TEST_ASSERT_EQUAL(sbb_Frame_error_tag, rx.which_body);
    TEST_ASSERT_EQUAL(HAL_FORBIDDEN, rx.body.error.code);
    TEST_ASSERT_EQUAL(0, tunnelCalls);
    uint8_t enabled;
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_status(&enabled));
    TEST_ASSERT_FALSE(enabled);
}

static void test_malformed_or_ambiguous_control_does_not_change_radio(void)
{
    hello();
    control(2, sbb_RadioControl_Action_WIFI_START);
    strcpy(tx.body.radio_control.ssid, "x");
    strcpy(tx.body.radio_control.password, "temporary-test-code");
    tx.body.radio_control.port = 65536;
    sendFrame();
    reply();
    TEST_ASSERT_EQUAL(COM_INVALID_MESSAGE, rx.body.radio_control.error);
    control(3, sbb_RadioControl_Action_WIFI_START);
    strcpy(tx.body.radio_control.ssid, "x");
    strcpy(tx.body.radio_control.password, "temporary-test-code");
    tx.body.radio_control.port = 3333;
    uint8_t raw[600];
    uint16_t n;
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_encode(&tx, raw, sizeof raw, &n));
    raw[n++] = 8;
    raw[n++] = 3; /* duplicate ID */
    sendRaw(raw, n);
    reply();
    TEST_ASSERT_EQUAL(sbb_Frame_error_tag, rx.which_body);
    TEST_ASSERT_EQUAL(COM_INTEGRITY, rx.body.error.code);
    uint8_t enabled;
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_status(&enabled));
    TEST_ASSERT_FALSE(enabled);
}

static void test_missing_provisioning_and_ambiguous_commit_fail_closed(void)
{
    hello();
    start();
    simRadioSecureAvailable(1, 0);
    control(3, sbb_RadioControl_Action_PAIR);
    sendFrame();
    reply();
    TEST_ASSERT_EQUAL(HAL_NOT_SUPPORTED, rx.body.radio_control.error);
    TEST_ASSERT_EQUAL(0, rx.body.radio_control.pairing_code.size);
    simRadioSecureAvailable(1, 1);
    simRadioSecretFailNext(0, 3, 0);
    control(4, sbb_RadioControl_Action_PAIR);
    sendFrame();
    reply();
    TEST_ASSERT_EQUAL(HAL_IO, rx.body.radio_control.error);
    TEST_ASSERT_FALSE(rx.body.radio_control.paired);
    TEST_ASSERT_EQUAL(0, rx.body.radio_control.pairing_code.size);
    control(5, sbb_RadioControl_Action_REVOKE);
    sendFrame();
    reply();
    TEST_ASSERT_EQUAL(ERR_OK, rx.body.radio_control.error);
}

static void test_handshake_roles_and_lengths_are_strict(void)
{
    sbb_RadioHandshake w = sbb_RadioHandshake_init_zero;
    TEST_ASSERT_EQUAL(COM_INVALID_MESSAGE, radio_protocol_handshake(&w));
    w.client_nonce.size = 32;
    TEST_ASSERT_EQUAL(ERR_OK, radio_protocol_handshake(&w));
    w.board = 1;
    TEST_ASSERT_EQUAL(COM_INVALID_MESSAGE, radio_protocol_handshake(&w));
    w.board = 0;
    w.nonce.size = 1;
    TEST_ASSERT_EQUAL(COM_INVALID_MESSAGE, radio_protocol_handshake(&w));
    memset(&w, 0, sizeof w);
    w.stage = sbb_RadioHandshake_Stage_AUTH;
    w.session = 17;
    w.proof.size = 32;
    TEST_ASSERT_EQUAL(ERR_OK, radio_protocol_handshake(&w));
    w.client_nonce.size = 32;
    TEST_ASSERT_EQUAL(COM_INVALID_MESSAGE, radio_protocol_handshake(&w));
    memset(&w, 0, sizeof w);
    w.stage = sbb_RadioHandshake_Stage_ACCEPT;
    TEST_ASSERT_EQUAL(COM_INVALID_MESSAGE, radio_protocol_handshake(&w));
}

static void test_embedded_nul_and_response_only_code_cannot_supply_credentials(void)
{
    hello();
    control(20, sbb_RadioControl_Action_WIFI_START);
    strcpy(tx.body.radio_control.ssid, "abc");
    strcpy(tx.body.radio_control.password, "temporary-test-code");
    tx.body.radio_control.port = 3333;
    uint8_t raw[600];
    uint16_t n;
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_encode(&tx, raw, sizeof raw, &n));
    unsigned found = 0;

    for (unsigned i = 0; i + 2 < n; i++)
    {
        if (raw[i] == 'a' && raw[i + 1] == 'b' && raw[i + 2] == 'c')
        {
            raw[i + 1] = 0;
            found = 1;
            break;
        }
    }
    TEST_ASSERT_TRUE(found);
    sendRaw(raw, n);
    reply();
    TEST_ASSERT_EQUAL(sbb_Frame_error_tag, rx.which_body);
    TEST_ASSERT_EQUAL(COM_INTEGRITY, rx.body.error.code);
    uint8_t on;
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_status(&on));
    TEST_ASSERT_FALSE(on);
    start();
    control(3, sbb_RadioControl_Action_PAIR);
    tx.body.radio_control.pairing_code.size = 16;
    memset(tx.body.radio_control.pairing_code.bytes, 0, 16);
    sendFrame();
    reply();
    TEST_ASSERT_EQUAL(COM_INVALID_MESSAGE, rx.body.radio_control.error);
    TEST_ASSERT_EQUAL(0, rx.body.radio_control.pairing_code.size);
    uint8_t psk[32];
    TEST_ASSERT_EQUAL(HAL_UNKNOWN_ID, hal_radio_secret_get(psk));
}

static void test_unsafe_commit_latch_survives_usb_hello_until_explicit_revoke(void)
{
    hello();
    start();
    simRadioSecretFailNext(0, 3, 0);
    control(3, sbb_RadioControl_Action_PAIR);
    sendFrame();
    reply();
    TEST_ASSERT_EQUAL(HAL_IO, rx.body.radio_control.error);
    memset(&tx, 0, sizeof tx);
    tx.request_id = 99;
    tx.which_body = sbb_Frame_hello_tag;
    tx.body.hello.protocol_version = 1;
    sendFrame();
    reply();
    TEST_ASSERT_EQUAL(sbb_Frame_info_tag, rx.which_body);
    control(100, sbb_RadioControl_Action_STATUS);
    sendFrame();
    reply();
    TEST_ASSERT_EQUAL(HAL_IO, rx.body.radio_control.error);
    TEST_ASSERT_FALSE(rx.body.radio_control.paired);
    control(101, sbb_RadioControl_Action_REVOKE);
    sendFrame();
    reply();
    TEST_ASSERT_EQUAL(ERR_OK, rx.body.radio_control.error);
    control(102, sbb_RadioControl_Action_STATUS);
    sendFrame();
    reply();
    TEST_ASSERT_EQUAL(ERR_OK, rx.body.radio_control.error);
    TEST_ASSERT_FALSE(rx.body.radio_control.paired);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_embedded_nul_and_response_only_code_cannot_supply_credentials);
    RUN_TEST(test_unsafe_commit_latch_survives_usb_hello_until_explicit_revoke);
    RUN_TEST(test_status_default_off_allocates_no_radio_state_and_never_echoes_credentials);
    RUN_TEST(test_usb_start_pair_dedup_stop_revoke_crosses_actual_flow_and_storage);
    RUN_TEST(test_can_and_foreign_control_cannot_pair_configure_or_open_an_owner);
    RUN_TEST(test_malformed_or_ambiguous_control_does_not_change_radio);
    RUN_TEST(test_missing_provisioning_and_ambiguous_commit_fail_closed);
    RUN_TEST(test_handshake_roles_and_lengths_are_strict);
    return UNITY_END();
}
