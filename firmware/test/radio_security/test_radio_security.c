#include <string.h>
#include "unity.h"
#include "test_support.h"
#include "radio_security.h"
#include "error_codes.h"
static RadioSecurity host;
static RadioSecurity board;
static sbb_Frame sendFrame;
static sbb_Frame received;
static uint8_t raw[600];
static uint8_t saved[600];
static uint8_t psk[32];
static uint8_t nonce[32];
static uint16_t len;

void setUp(void)
{
    test_reset_all();

    for (unsigned i = 0; i < 32; i++)
    {
        psk[i] = (uint8_t)i;
        nonce[i] = (uint8_t)(i + 32);
    }
    TEST_ASSERT_EQUAL(ERR_OK, radio_security_start(&host, psk, 0x12345678, 17, nonce, 0));
    TEST_ASSERT_EQUAL(ERR_OK, radio_security_start(&board, psk, 0x12345678, 17, nonce, 1));
    memset(&sendFrame, 0, sizeof sendFrame);
    sendFrame.request_id = 7;
    sendFrame.which_body = sbb_Frame_hello_tag;
    sendFrame.body.hello.protocol_version = 1;
}

void tearDown(void)
{
    radioSecurityClear(&host);
    radioSecurityClear(&board);
}

static void seal(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, radioSecuritySeal(&host, &sendFrame, raw, sizeof raw, &len));
}

static void test_independent_python_vector_and_replay(void)
{
    const uint8_t expected[] = {
        0x08, 0x07, 0x1a, 0x20, 0x11, 0,    0,    0,    0,    0,    0,    0,    1,    0,
        0,    0,    0,    0,    0,    0,    0x64, 0xa6, 0xea, 0x58, 0x95, 0x31, 0x01, 0x33,
        0x96, 0xe0, 0x4a, 0x19, 0x34, 0x88, 0x93, 0x5f, 0x52, 2,    8,    1,
    };
    seal();
    TEST_ASSERT_EQUAL(sizeof expected, len);
    TEST_ASSERT_EQUAL_MEMORY(expected, raw, len);
    TEST_ASSERT_EQUAL(ERR_OK, radio_security_open(&board, raw, len, &received));
    TEST_ASSERT_EQUAL(1, board.rx);
    TEST_ASSERT_EQUAL(COM_INTEGRITY, radio_security_open(&board, raw, len, &received));
    TEST_ASSERT_EQUAL(0, received.which_body);
}

static void test_tamper_no_counter_commit_and_direction(void)
{
    seal();
    memcpy(saved, raw, len);

    for (unsigned i = 0; i < len; i++)
    {
        raw[i] ^= 1;
        TEST_ASSERT_EQUAL(COM_INTEGRITY, radio_security_open(&board, raw, len, &received));
        TEST_ASSERT_EQUAL(0, board.rx);
        raw[i] ^= 1;
    }
    TEST_ASSERT_EQUAL(COM_INTEGRITY, radio_security_open(&host, raw, len, &received));
    TEST_ASSERT_EQUAL(ERR_OK, radio_security_open(&board, raw, len, &received));
    received.security.size = 0;
    uint16_t out;
    TEST_ASSERT_EQUAL(ERR_OK, radioSecuritySeal(&board, &received, raw, sizeof raw, &out));
    TEST_ASSERT_EQUAL(ERR_OK, radio_security_open(&host, raw, out, &received));
    TEST_ASSERT_EQUAL(COM_INTEGRITY, radio_security_open(&host, saved, len, &received));
}

static void test_canonical_rejection_unknown_duplicate_overlong(void)
{
    seal();
    memcpy(saved, raw, len);
    raw[len] = 0xa0;
    raw[len + 1] = 6;
    raw[len + 2] = 0; /* unknown field100 */
    TEST_ASSERT_EQUAL(COM_INTEGRITY, radio_security_open(&board, raw, len + 3, &received));
    memcpy(raw, saved, len);
    raw[len] = 8;
    raw[len + 1] = 7; /* duplicate id */
    TEST_ASSERT_EQUAL(COM_INTEGRITY, radio_security_open(&board, raw, len + 2, &received));
    memmove(raw + 3, saved + 2, len - 2);
    raw[0] = 8;
    raw[1] = 0x87;
    raw[2] = 0;
    TEST_ASSERT_EQUAL(COM_INTEGRITY, radio_security_open(&board, raw, len + 1, &received));
    TEST_ASSERT_EQUAL(0, board.rx);
    TEST_ASSERT_EQUAL(ERR_OK, radio_security_open(&board, saved, len, &received));
}

static void test_freshness_counter_exhaustion_and_encode_failure(void)
{
    uint16_t n = 99;
    TEST_ASSERT_EQUAL(COM_INVALID_MESSAGE, radioSecuritySeal(&host, &sendFrame, raw, 2, &n));
    TEST_ASSERT_EQUAL(0, n);
    TEST_ASSERT_EQUAL(0, host.tx);
    TEST_ASSERT_EQUAL(0, sendFrame.security.size);
    seal();
    memcpy(saved, raw, len);
    nonce[0] ^= 1;
    TEST_ASSERT_EQUAL(ERR_OK, radio_security_start(&board, psk, 0x12345678, 17, nonce, 1));
    TEST_ASSERT_EQUAL(COM_INTEGRITY, radio_security_open(&board, raw, len, &received));
    nonce[0] ^= 1;
    TEST_ASSERT_EQUAL(ERR_OK, radio_security_start(&board, psk, 0x12345678, 18, nonce, 1));
    TEST_ASSERT_EQUAL(COM_INTEGRITY, radio_security_open(&board, raw, len, &received));
    host.tx = UINT64_MAX;
    sendFrame.security.size = 0;
    TEST_ASSERT_EQUAL(COM_INVALID_MESSAGE,
                      radioSecuritySeal(&host, &sendFrame, raw, sizeof raw, &n));
    radioSecurityClear(&host);

    for (unsigned i = 0; i < sizeof host; i++)
    {
        TEST_ASSERT_EQUAL_UINT8(0, ((uint8_t *)&host)[i]);
    }
    TEST_ASSERT_EQUAL(COM_INTEGRITY, radio_security_open(&host, saved, len, &received));
}

static void test_last_counter_and_truncation(void)
{
    host.tx = UINT64_MAX - 1;
    seal();
    TEST_ASSERT_EQUAL_UINT64(UINT64_MAX, host.tx);

    for (unsigned n = 0; n < len; n++)
    {
        TEST_ASSERT_EQUAL(COM_INTEGRITY, radio_security_open(&board, raw, (uint16_t)n, &received));
        TEST_ASSERT_EQUAL_UINT64(0, board.rx);
    }
    TEST_ASSERT_EQUAL(ERR_OK, radio_security_open(&board, raw, len, &received));
    TEST_ASSERT_EQUAL_UINT64(UINT64_MAX, board.rx);
    TEST_ASSERT_EQUAL(COM_INTEGRITY, radio_security_open(&board, raw, len, &received));
    sendFrame.security.size = 0;
    uint16_t n;
    TEST_ASSERT_EQUAL(COM_INVALID_MESSAGE,
                      radioSecuritySeal(&host, &sendFrame, raw, sizeof raw, &n));
}

static void test_identity_and_key_binding(void)
{
    seal();
    TEST_ASSERT_EQUAL(ERR_OK, radio_security_start(&board, psk, 0x12345679, 17, nonce, 1));
    TEST_ASSERT_EQUAL(COM_INTEGRITY, radio_security_open(&board, raw, len, &received));
    psk[0] ^= 1;
    TEST_ASSERT_EQUAL(ERR_OK, radio_security_start(&board, psk, 0x12345678, 17, nonce, 1));
    TEST_ASSERT_EQUAL(COM_INTEGRITY, radio_security_open(&board, raw, len, &received));
}

static void test_out_of_order_new_counter_and_invalid_start(void)
{
    seal();
    memcpy(saved, raw, len);
    uint16_t first = len;
    sendFrame.security.size = 0;
    seal();
    TEST_ASSERT_EQUAL(ERR_OK, radio_security_open(&board, raw, len, &received));
    TEST_ASSERT_EQUAL(2, board.rx);
    TEST_ASSERT_EQUAL(COM_INTEGRITY, radio_security_open(&board, saved, first, &received));
    TEST_ASSERT_EQUAL(COM_INVALID_MESSAGE, radio_security_start(&board, psk, 0, 17, nonce, 1));
    TEST_ASSERT_EQUAL(0, board.active);
}

static void test_raw_seal_matches_canonical_frame_for_cache_and_const_producers(void)
{
    uint8_t unsignedRaw[600];
    uint8_t copy[600];
    uint16_t unsignedLen;
    uint16_t out_len;
    sendFrame.request_id = UINT32_MAX;
    sendFrame.target_board = UINT64_MAX;
    TEST_ASSERT_EQUAL(
        ERR_OK, message_codec_encode(&sendFrame, unsignedRaw, sizeof unsignedRaw, &unsignedLen));
    memcpy(copy, unsignedRaw, unsignedLen);
    RadioSecurity alternate = host;
    seal();
    TEST_ASSERT_EQUAL(ERR_OK,
                      radio_security_seal_raw(
                          &alternate, unsignedRaw, unsignedLen, saved, sizeof saved, &out_len));
    TEST_ASSERT_EQUAL(len, out_len);
    TEST_ASSERT_EQUAL_MEMORY(raw, saved, len);
    TEST_ASSERT_EQUAL_MEMORY(copy, unsignedRaw, unsignedLen);
    TEST_ASSERT_EQUAL(ERR_OK, radio_security_open(&board, saved, out_len, &received));
    /* Cached unsigned reply gets another counter only when it is selected. */
    TEST_ASSERT_EQUAL(ERR_OK,
                      radio_security_seal_raw(
                          &alternate, unsignedRaw, unsignedLen, saved, sizeof saved, &out_len));
    TEST_ASSERT_EQUAL(ERR_OK, radio_security_open(&board, saved, out_len, &received));
    TEST_ASSERT_EQUAL_UINT64(2, board.rx);
}

static void test_raw_seal_rejects_bad_envelope_capacity_overlap_and_existing_security(void)
{
    uint8_t unsignedRaw[600];
    uint16_t n;
    uint16_t out_len = 99;
    TEST_ASSERT_EQUAL(ERR_OK,
                      message_codec_encode(&sendFrame, unsignedRaw, sizeof unsignedRaw, &n));
    TEST_ASSERT_EQUAL(COM_INVALID_MESSAGE,
                      radio_security_seal_raw(&host, unsignedRaw, n, saved, 2, &out_len));
    TEST_ASSERT_EQUAL(0, out_len);
    TEST_ASSERT_EQUAL_UINT64(0, host.tx);
    TEST_ASSERT_EQUAL(
        COM_INVALID_MESSAGE,
        radio_security_seal_raw(&host, unsignedRaw, n, unsignedRaw, sizeof unsignedRaw, &out_len));
    uint8_t bad[] = {
        8,
        0x87,
        0,
        0x52,
        2,
        8,
        1,
    };
    TEST_ASSERT_EQUAL(
        COM_INVALID_MESSAGE,
        radio_security_seal_raw(&host, bad, sizeof bad, saved, sizeof saved, &out_len));
    unsignedRaw[n] = 0;
    TEST_ASSERT_EQUAL(
        COM_INVALID_MESSAGE,
        radio_security_seal_raw(&host, unsignedRaw, n + 1, saved, sizeof saved, &out_len));
    seal();
    RadioSecurity fresh = board;
    TEST_ASSERT_EQUAL(COM_INVALID_MESSAGE,
                      radio_security_seal_raw(&fresh, raw, len, saved, sizeof saved, &out_len));
    TEST_ASSERT_EQUAL_UINT64(0, fresh.tx);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_raw_seal_matches_canonical_frame_for_cache_and_const_producers);
    RUN_TEST(test_raw_seal_rejects_bad_envelope_capacity_overlap_and_existing_security);
    RUN_TEST(test_independent_python_vector_and_replay);
    RUN_TEST(test_tamper_no_counter_commit_and_direction);
    RUN_TEST(test_canonical_rejection_unknown_duplicate_overlong);
    RUN_TEST(test_last_counter_and_truncation);
    RUN_TEST(test_identity_and_key_binding);
    RUN_TEST(test_freshness_counter_exhaustion_and_encode_failure);
    RUN_TEST(test_out_of_order_new_counter_and_invalid_start);
    return UNITY_END();
}
