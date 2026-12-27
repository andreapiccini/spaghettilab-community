/** Protocol roundtrips and adversarial framing cases. Backlog: COM-01. */
#include <string.h>
#include "unity.h"
#include "test_support.h"
#include "message_codec.h"
#include "crc32.h"
#include "error_codes.h"
#include "codec_cases.h"
static sbb_Frame input;
static sbb_Frame output;
static uint8_t raw[CODEC_MAX_MESSAGE];
static uint8_t copy[CODEC_MAX_MESSAGE];
static uint8_t packet[CODEC_MAX_PACKET];

void setUp(void)
{
    test_reset_all();
}

void tearDown(void)
{
}

static void test_crc_vector_and_streaming(void)
{
    const uint8_t *s = (const uint8_t *)"123456789";
    TEST_ASSERT_EQUAL_HEX32(0xCBF43926u, crc32_update(0, s, 9));
    TEST_ASSERT_EQUAL_HEX32(0xCBF43926u, crc32_update(crc32_update(0, s, 4), s + 4, 5));
    TEST_ASSERT_EQUAL(0, crc32_update(0, NULL, 0));
}

static void test_every_message_and_oneof_variant(void)
{
    for (unsigned tag = sbb_Frame_hello_tag; tag <= sbb_Frame_exit_safe_mode_tag; tag++)
    {
        for (unsigned variant = 0; variant < 3; variant++)
        {
            fillCase(&input, tag, variant);
            input.request_id = 0x89abcdef;
            input.target_board = 0xFEDCBA9876543210ULL;
            input.security.size = 4;
            memcpy(input.security.bytes, "\0ABC", 4);
            uint16_t len;
            uint16_t len2;
            TEST_ASSERT_EQUAL(ERR_OK, message_codec_encode(&input, raw, sizeof raw, &len));
            TEST_ASSERT_EQUAL(ERR_OK, message_codec_decode(raw, len, &output));
            TEST_ASSERT_EQUAL(tag, output.which_body);
            TEST_ASSERT_EQUAL_HEX32(input.request_id, output.request_id);
            TEST_ASSERT_EQUAL_UINT64(input.target_board, output.target_board);
            TEST_ASSERT_EQUAL(4, output.security.size);
            TEST_ASSERT_EQUAL_UINT8_ARRAY(input.security.bytes, output.security.bytes, 4);
            assertCase(&input, &output, tag, variant);
            TEST_ASSERT_EQUAL(ERR_OK, message_codec_encode(&output, copy, sizeof copy, &len2));
            TEST_ASSERT_EQUAL(len, len2);
            TEST_ASSERT_EQUAL_UINT8_ARRAY(raw, copy, len);
        }
    }
}

/* Current Frame extends the original10..62 table with topology transfer and
 * authenticated radio envelopes. Check every new union arm and enum action;
 * these are codec fixtures, not semantically valid authenticated requests. */
static void extensionRoundtrip(void)
{
    input.request_id = 0x89abcdef;
    input.target_board = 0xfedcba9876543210ULL;
    input.security.size = 4;
    memcpy(input.security.bytes, "A\0BC", 4);
    uint16_t len;
    uint16_t len2;
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_encode(&input, raw, sizeof raw, &len));
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_decode(raw, len, &output));
    TEST_ASSERT_EQUAL(input.which_body, output.which_body);
    TEST_ASSERT_EQUAL_HEX32(input.request_id, output.request_id);
    TEST_ASSERT_EQUAL_UINT64(input.target_board, output.target_board);
    TEST_ASSERT_EQUAL(4, output.security.size);
    TEST_ASSERT_EQUAL_MEMORY(input.security.bytes, output.security.bytes, 4);
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_encode(&output, copy, sizeof copy, &len2));
    TEST_ASSERT_EQUAL(len, len2);
    TEST_ASSERT_EQUAL_MEMORY(raw, copy, len);
}

static void test_current_topology_and_radio_message_variants_roundtrip(void)
{
    for (unsigned action = 0; action <= 4; action++)
    {
        for (unsigned arm = 10; arm <= 13; arm++)
        {
            memset(&input, 0, sizeof input);
            input.which_body = sbb_Frame_topology_transfer_tag;
            sbb_TopologyTransfer *t = &input.body.topology_transfer;
            t->action = (sbb_TopologyTransfer_Action)action;
            t->transaction = UINT32_MAX;
            t->index = 127;
            t->version = 128;
            t->board_count = 3;
            t->device_count = 192;
            t->shared_count = 256;
            t->item_count = 301;
            t->checksum = 0xaabbccddu;
            t->state = sbb_TopologyTransfer_State_FAILED;
            t->next_index = 129;
            t->error = COM_INTEGRITY;
            t->which_item = (pb_size_t)arm;
            if (arm == sbb_TopologyTransfer_board_tag)
            {
                t->item.board.unique_id = 0xfedcba9876543210ULL;
                strcpy(t->item.board.name, "board-test");
            }
            else if (arm == sbb_TopologyTransfer_device_tag)
            {
                sbb_TopologyDeviceRange *range = &t->item.device;
                range->first_topic = 65000;
                range->topic_count = 8;
                range->device.device_id = 191;
                range->device.class_id = 257;
                range->device.board = UINT64_MAX;
                range->device.driver_chapter = 31;
                range->device.bus = 255;
                range->device.address = 127;
                range->device.rows_count = 3;
                range->device.rows[0] = 0;
                range->device.rows[1] = 7;
                range->device.rows[2] = 15;
                range->device.topics_count = 2;
                range->device.topics[0] = 400;
                range->device.topics[1] = 401;
            }
            else if (arm == sbb_TopologyTransfer_shared_tag)
            {
                t->item.shared.network = 65000;
                t->item.shared.owner_board = UINT64_MAX;
                t->item.shared.subscribers_count = 2;
                t->item.shared.subscribers[0] = 1;
                t->item.shared.subscribers[1] = UINT64_MAX;
                t->item.shared.can_channel = 15;
            }
            else
            {
                t->item.subscribers.network = 65001;
                t->item.subscribers.boards_count = 2;
                t->item.subscribers.boards[0] = 0x123456789abcdef0ULL;
                t->item.subscribers.boards[1] = UINT64_MAX;
            }
            extensionRoundtrip();
            TEST_ASSERT_EQUAL(arm, output.body.topology_transfer.which_item);
            TEST_ASSERT_EQUAL(action, output.body.topology_transfer.action);
        }
    }

    for (unsigned action = 0; action <= 5; action++)
    {
        memset(&input, 0, sizeof input);
        input.which_body = sbb_Frame_radio_control_tag;
        sbb_RadioControl *r = &input.body.radio_control;
        r->action = (sbb_RadioControl_Action)action;
        r->station = true;
        strcpy(r->ssid, "codec-test");
        strcpy(r->password, "non-secret-fixture");
        r->port = 65535;
        r->enabled = true;
        r->wifi_state = sbb_RadioControl_LinkState_CONNECTED;
        r->ble_state = sbb_RadioControl_LinkState_ERROR;
        r->paired = true;
        r->pairing_code.size = 16;

        for (unsigned i = 0; i < 16; i++)
        {
            r->pairing_code.bytes[i] = (uint8_t)(i * 17);
        }
        r->board = UINT64_MAX;
        r->error = COM_INTEGRITY;
        extensionRoundtrip();
        TEST_ASSERT_EQUAL(action, output.body.radio_control.action);
        TEST_ASSERT_EQUAL(16, output.body.radio_control.pairing_code.size);
        TEST_ASSERT_EQUAL_MEMORY(
            r->pairing_code.bytes, output.body.radio_control.pairing_code.bytes, 16);
    }

    for (unsigned stage = 0; stage <= 3; stage++)
    {
        memset(&input, 0, sizeof input);
        input.which_body = sbb_Frame_radio_handshake_tag;
        sbb_RadioHandshake *h = &input.body.radio_handshake;
        h->stage = (sbb_RadioHandshake_Stage)stage;
        h->client_nonce.size = h->nonce.size = h->proof.size = 32;

        for (unsigned i = 0; i < 32; i++)
        {
            h->client_nonce.bytes[i] = (uint8_t)i;
            h->nonce.bytes[i] = (uint8_t)(i + 32);
            h->proof.bytes[i] = (uint8_t)(i + 64);
        }
        h->session = UINT64_MAX;
        h->board = 0xfedcba9876543210ULL;
        h->transport = stage & 1u;
        extensionRoundtrip();
        TEST_ASSERT_EQUAL(stage, output.body.radio_handshake.stage);
        TEST_ASSERT_EQUAL_MEMORY(h->proof.bytes, output.body.radio_handshake.proof.bytes, 32);
    }
}

static void roundtrip(uint16_t size)
{
    uint16_t framed;
    uint16_t decoded;
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_frame(raw, size, packet, sizeof packet, &framed));
    TEST_ASSERT_EQUAL(0, packet[framed - 1]);

    for (unsigned i = 0; i + 1 < framed; i++)
    {
        TEST_ASSERT_NOT_EQUAL(0, packet[i]);
    }
    TEST_ASSERT_EQUAL(ERR_OK,
                      message_codec_unframe(packet, framed - 1, copy, sizeof copy, &decoded));
    TEST_ASSERT_EQUAL(size, decoded);
    if (size)
    {
        TEST_ASSERT_EQUAL_UINT8_ARRAY(raw, copy, size);
    }
}

static void test_cobs_boundaries(void)
{
    const unsigned sizes[] = {
        0,
        1,
        253,
        254,
        255,
        508,
        512,
    };

    for (unsigned i = 0; i < sizeof sizes / sizeof sizes[0]; i++)
    {
        memset(raw, 0, sizeof raw);
        roundtrip(sizes[i]);
        memset(raw, 0xff, sizeof raw);
        roundtrip(sizes[i]);

        for (unsigned j = 0; j < sizeof raw; j++)
        {
            raw[j] = (uint8_t)j;
        }
        roundtrip(sizes[i]);
    }
}

static void test_bitflips_and_truncations_are_rejected(void)
{
    memset(raw, 0xab, 512);
    uint16_t framed;
    uint16_t decoded;
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_frame(raw, 512, packet, sizeof packet, &framed));

    for (unsigned i = 0; i + 1 < framed; i++)
    {
        packet[i] ^= 0x01;
        TEST_ASSERT_EQUAL(COM_INTEGRITY,
                          message_codec_unframe(packet, framed - 1, copy, sizeof copy, &decoded));
        TEST_ASSERT_EQUAL(0, decoded);
        packet[i] ^= 0x01;
    }

    for (unsigned i = 0; i + 1 < framed; i++)
    {
        TEST_ASSERT_EQUAL(COM_INTEGRITY,
                          message_codec_unframe(packet, i, copy, sizeof copy, &decoded));
    }
}

static void test_limits_and_malformed_messages(void)
{
    memset(&input, 0, sizeof input);
    uint16_t len = 42;
    TEST_ASSERT_EQUAL(COM_INVALID_MESSAGE, message_codec_encode(&input, raw, sizeof raw, &len));
    TEST_ASSERT_EQUAL(0, len);
    input.which_body = sbb_Frame_load_chunk_tag;
    input.body.load_chunk.data.size = 512;
    memset(input.body.load_chunk.data.bytes, 0xf0, 512);
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_encode(&input, raw, sizeof raw, &len));
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_decode(raw, len, &output));
    TEST_ASSERT_EQUAL(512, output.body.load_chunk.data.size);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(
        input.body.load_chunk.data.bytes, output.body.load_chunk.data.bytes, 512);
    TEST_ASSERT_EQUAL(COM_INVALID_MESSAGE, message_codec_encode(&input, raw, 1, &len));
    const uint8_t invalid[] = {
        0x52,
        0xff,
        0xff,
    };
    TEST_ASSERT_EQUAL(COM_INVALID_MESSAGE, message_codec_decode(invalid, sizeof invalid, &output));
    TEST_ASSERT_EQUAL(0, output.which_body);
    memset(raw, 0xaa, 512);
    TEST_ASSERT_EQUAL(COM_INTEGRITY, message_codec_frame(raw, 512, packet, 10, &len));
    TEST_ASSERT_EQUAL(0, len);
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_frame(raw, 512, packet, sizeof packet, &len));
    uint16_t result;
    TEST_ASSERT_EQUAL(COM_INTEGRITY, message_codec_unframe(packet, len - 1, copy, 1, &result));
    TEST_ASSERT_EQUAL(0, result);
}

static void test_radio_messages_canonical_and_ambiguous_envelopes(void)
{
    memset(&input, 0, sizeof input);
    input.request_id = 1;
    input.which_body = sbb_Frame_radio_control_tag;
    input.body.radio_control.action = sbb_RadioControl_Action_PAIR;
    input.body.radio_control.pairing_code.size = 16;
    memset(input.body.radio_control.pairing_code.bytes, 0xa7, 16);
    uint16_t len;
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_encode(&input, raw, sizeof raw, &len));
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_decode(raw, len, &output));
    TEST_ASSERT_EQUAL(16, output.body.radio_control.pairing_code.size);
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_canonical(&output, raw, len));
    memset(&input, 0, sizeof input);
    input.request_id = 1;
    input.which_body = sbb_Frame_radio_handshake_tag;
    sbb_RadioHandshake *w = &input.body.radio_handshake;
    w->stage = sbb_RadioHandshake_Stage_CHALLENGE;
    w->client_nonce.size = w->nonce.size = w->proof.size = 32;
    w->session = w->board = UINT64_MAX;
    w->transport = 1;

    for (unsigned i = 0; i < 32; i++)
    {
        w->client_nonce.bytes[i] = (uint8_t)i;
        w->nonce.bytes[i] = (uint8_t)(i + 32);
        w->proof.bytes[i] = (uint8_t)(i + 64);
    }
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_encode(&input, raw, sizeof raw, &len));
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_decode(raw, len, &output));
    TEST_ASSERT_EQUAL(sbb_Frame_radio_handshake_tag, output.which_body);
    TEST_ASSERT_EQUAL_MEMORY(w->proof.bytes, output.body.radio_handshake.proof.bytes, 32);
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_canonical(&output, raw, len));
    raw[len] = 8;
    raw[len + 1] = 1;
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_decode(raw, len + 2, &output));
    TEST_ASSERT_EQUAL(COM_INTEGRITY, message_codec_canonical(&output, raw, len + 2));
    raw[len] = 0xa0;
    raw[len + 1] = 6;
    raw[len + 2] = 0;
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_decode(raw, len + 3, &output));
    TEST_ASSERT_EQUAL(COM_INTEGRITY, message_codec_canonical(&output, raw, len + 3));
    memmove(raw + 3, raw + 2, len - 2);
    raw[0] = 8;
    raw[1] = 0x81;
    raw[2] = 0;
    TEST_ASSERT_EQUAL(ERR_OK, message_codec_decode(raw, len + 1, &output));
    TEST_ASSERT_EQUAL(COM_INTEGRITY, message_codec_canonical(&output, raw, len + 1));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_current_topology_and_radio_message_variants_roundtrip);
    RUN_TEST(test_radio_messages_canonical_and_ambiguous_envelopes);
    RUN_TEST(test_crc_vector_and_streaming);
    RUN_TEST(test_every_message_and_oneof_variant);
    RUN_TEST(test_cobs_boundaries);
    RUN_TEST(test_bitflips_and_truncations_are_rejected);
    RUN_TEST(test_limits_and_malformed_messages);
    return UNITY_END();
}
