#include <string.h>
#include "unity.h"
#include "sim_control.h"
#include "radio_pairing.h"
#include "hal_system.h"
#include "error_codes.h"
static RadioPairing pair;
static RadioChallenge challenge;
static RadioSecurity client;
static sbb_Frame frame, decoded;
static uint8_t code[16], psk[32], client_nonce[32], proof[32], ack[32], raw[600];
static uint32_t generation;

void setUp(void)
{
    simReset();
    radio_pairing_init(&pair);
    memset(code, 0xcc, sizeof code);
    for (unsigned i = 0; i < 32; i++)
    {
        client_nonce[i] = (uint8_t)(i + 64);
    }
    RadioConfig cfg = {.port = 3333};
    strcpy(cfg.ssid, "pairing-test");
    strcpy(cfg.password, "temporary-test-code");
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_enable(1));
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_connect(RADIO_WIFI, &cfg));
    TEST_ASSERT_EQUAL(ERR_OK, simRadioPeer(RADIO_WIFI, 1, &generation));
}

void tearDown(void)
{
    radio_pairing_init(&pair);
    radioSecurityClear(&client);
}

static void zero(const uint8_t *p, unsigned n)
{
    for (unsigned i = 0; i < n; i++)
    {
        TEST_ASSERT_EQUAL_UINT8(0, p[i]);
    }
}

static void generate(void)
{
    TEST_ASSERT_EQUAL(ERR_OK, radio_pairing_generate(&pair, code));
    uint64_t uid;
    TEST_ASSERT_EQUAL(ERR_OK, hal_unique_id(&uid));
    radio_pairing_derive(code, uid, psk);
    uint8_t saved[32];
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_secret_get(saved));
    TEST_ASSERT_EQUAL_MEMORY(psk, saved, 32);
}

static void begin(RadioTransport t, uint32_t gen, RadioChallenge *out)
{
    TEST_ASSERT_EQUAL(ERR_OK, radio_pairing_begin(&pair, t, gen, client_nonce, out));
}

static void accept(RadioTransport t, uint32_t gen, RadioChallenge *c)
{
    radio_pairing_proof(psk, c, 1, proof);
    TEST_ASSERT_EQUAL(ERR_OK, radio_pairing_accept(&pair, t, gen, c->session, proof, ack));
    uint8_t expected[32];
    radio_pairing_proof(psk, c, 2, expected);
    TEST_ASSERT_EQUAL_MEMORY(expected, ack, 32);
}

static void test_generate_mutual_auth_and_real_frame_keys(void)
{
    generate();
    begin(RADIO_WIFI, generation, &challenge);
    uint8_t expected[32];
    radio_pairing_proof(psk, &challenge, 0, expected);
    TEST_ASSERT_EQUAL_MEMORY(expected, challenge.proof, 32);
    TEST_ASSERT_NULL(radio_pairing_session(&pair, RADIO_WIFI, generation));
    accept(RADIO_WIFI, generation, &challenge);
    TEST_ASSERT_EQUAL(COM_INTEGRITY, radio_pairing_accept(&pair, RADIO_WIFI, generation,
                                                          challenge.session, proof, ack));
    zero(ack, 32);
    TEST_ASSERT_NOT_NULL(radio_pairing_session(&pair, RADIO_WIFI, generation));
    uint8_t nonce[32];
    radio_pairing_session_nonce(&challenge, nonce);
    TEST_ASSERT_EQUAL(
        ERR_OK, radio_security_start(&client, psk, challenge.uid, challenge.session, nonce, 0));
    memset(&frame, 0, sizeof frame);
    frame.request_id = 7;
    frame.which_body = sbb_Frame_hello_tag;
    frame.body.hello.protocol_version = 1;
    uint16_t len;
    TEST_ASSERT_EQUAL(ERR_OK, radioSecuritySeal(&client, &frame, raw, sizeof raw, &len));
    RadioSecurity *server = radio_pairing_session(&pair, RADIO_WIFI, generation);
    TEST_ASSERT_NOT_NULL(server);
    TEST_ASSERT_EQUAL(ERR_OK, radio_security_open(server, raw, len, &decoded));
    TEST_ASSERT_EQUAL(7, decoded.request_id);
    TEST_ASSERT_EQUAL(COM_INTEGRITY, radio_pairing_accept(&pair, RADIO_WIFI, generation,
                                                          challenge.session, proof, ack));
    TEST_ASSERT_EQUAL_UINT64(1, server->rx); /* old handshake cannot reset anti-replay */
    TEST_ASSERT_EQUAL(COM_INTEGRITY, radio_security_open(server, raw, len, &decoded));
}

static void test_reflection_and_failure_cannot_refresh_same_generation(void)
{
    generate();
    begin(RADIO_WIFI, generation, &challenge);
    RadioChallenge duplicate;
    uint64_t deadline = pair.links[RADIO_WIFI].deadline;
    TEST_ASSERT_EQUAL(HAL_BUSY,
                      radio_pairing_begin(&pair, RADIO_WIFI, generation, client_nonce, &duplicate));
    TEST_ASSERT_EQUAL_UINT64(deadline, pair.links[RADIO_WIFI].deadline);
    TEST_ASSERT_EQUAL(COM_INTEGRITY, radio_pairing_accept(&pair, RADIO_WIFI, generation,
                                                          challenge.session, challenge.proof, ack));
    zero(ack, 32);
    TEST_ASSERT_NULL(radio_pairing_session(&pair, RADIO_WIFI, generation));
    TEST_ASSERT_EQUAL(HAL_BUSY,
                      radio_pairing_begin(&pair, RADIO_WIFI, generation, client_nonce, &duplicate));
}

static void test_deadline_and_late_generation_do_not_resurrect_keys(void)
{
    generate();
    begin(RADIO_WIFI, generation, &challenge);
    radio_pairing_proof(psk, &challenge, 1, proof);
    simAdvanceUs(5000000);
    TEST_ASSERT_EQUAL(COM_INTEGRITY, radio_pairing_accept(&pair, RADIO_WIFI, generation,
                                                          challenge.session, proof, ack));
    zero(ack, 32);
    uint32_t old = generation;
    TEST_ASSERT_EQUAL(ERR_OK, simRadioPeer(RADIO_WIFI, 0, &old));
    radio_pairing_disconnect(&pair, RADIO_WIFI, old);
    TEST_ASSERT_EQUAL(ERR_OK, simRadioPeer(RADIO_WIFI, 1, &generation));
    begin(RADIO_WIFI, generation, &challenge);
    radio_pairing_disconnect(&pair, RADIO_WIFI, old);
    TEST_ASSERT_EQUAL(HAL_UNKNOWN_ID,
                      radio_pairing_accept(&pair, RADIO_WIFI, old, challenge.session, proof, ack));
    accept(RADIO_WIFI, generation, &challenge);
    TEST_ASSERT_NOT_NULL(radio_pairing_session(&pair, RADIO_WIFI, generation));
}

static void test_both_transports_repair_and_revocation(void)
{
    generate();
    begin(RADIO_WIFI, generation, &challenge);
    accept(RADIO_WIFI, generation, &challenge);
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_connect(RADIO_BLE, NULL));
    uint32_t ble;
    TEST_ASSERT_EQUAL(ERR_OK, simRadioPeer(RADIO_BLE, 1, &ble));
    RadioChallenge bc;
    begin(RADIO_BLE, ble, &bc);
    accept(RADIO_BLE, ble, &bc);
    radio_pairing_disconnect(&pair, RADIO_WIFI, generation);
    TEST_ASSERT_NOT_NULL(radio_pairing_session(&pair, RADIO_BLE, ble));
    uint8_t old[32];
    memcpy(old, psk, 32);
    generate();
    TEST_ASSERT_TRUE(memcmp(old, psk, 32));
    TEST_ASSERT_NULL(radio_pairing_session(&pair, RADIO_WIFI, generation));
    TEST_ASSERT_NULL(radio_pairing_session(&pair, RADIO_BLE, ble));
    TEST_ASSERT_EQUAL(ERR_OK, radio_pairing_revoke(&pair));
    TEST_ASSERT_EQUAL(HAL_UNKNOWN_ID, hal_radio_secret_get(ack));
    zero(ack, 32);
}

static void test_ambiguous_persistence_never_releases_code_or_session(void)
{
    generate();
    begin(RADIO_WIFI, generation, &challenge);
    accept(RADIO_WIFI, generation, &challenge);
    simRadioSecretFailNext(0, 2, 0);
    TEST_ASSERT_EQUAL(HAL_IO, radio_pairing_generate(&pair, code));
    zero(code, 16);
    TEST_ASSERT_EQUAL(HAL_UNKNOWN_ID, hal_radio_secret_get(ack));
    TEST_ASSERT_NULL(radio_pairing_session(&pair, RADIO_WIFI, generation));
    simRadioSecretFailNext(0, 3, 0);
    TEST_ASSERT_EQUAL(HAL_IO, radio_pairing_generate(&pair, code));
    zero(code, 16);
    TEST_ASSERT_TRUE(pair.blocked);
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_secret_get(ack));
    TEST_ASSERT_EQUAL(HAL_IO,
                      radio_pairing_begin(&pair, RADIO_WIFI, generation, client_nonce, &challenge));
    TEST_ASSERT_EQUAL(ERR_OK, radio_pairing_revoke(&pair));
    TEST_ASSERT_FALSE(pair.blocked);
    TEST_ASSERT_EQUAL(HAL_UNKNOWN_ID, hal_radio_secret_get(ack));
}

static void test_read_failure_and_removed_key_during_handshake(void)
{
    generate();
    begin(RADIO_WIFI, generation, &challenge);
    radio_pairing_proof(psk, &challenge, 1, proof);
    simRadioSecretFailNext(1, 0, 0);
    TEST_ASSERT_EQUAL(
        HAL_IO, radio_pairing_accept(&pair, RADIO_WIFI, generation, challenge.session, proof, ack));
    zero(ack, 32);
    radio_pairing_disconnect(&pair, RADIO_WIFI, generation);
    begin(RADIO_WIFI, generation, &challenge);
    radio_pairing_proof(psk, &challenge, 1, proof);
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_secret_erase());
    TEST_ASSERT_EQUAL(HAL_UNKNOWN_ID, radio_pairing_accept(&pair, RADIO_WIFI, generation,
                                                           challenge.session, proof, ack));
    zero(ack, 32);
}

static void test_nonce_transport_and_phase_domains_are_distinct(void)
{
    generate();
    begin(RADIO_WIFI, generation, &challenge);
    uint8_t a[32], b[32], n[32];
    radio_pairing_proof(psk, &challenge, 0, a);
    radio_pairing_proof(psk, &challenge, 1, b);
    TEST_ASSERT_TRUE(memcmp(a, b, 32));
    RadioChallenge other = challenge;
    other.client_nonce[0] ^= 1;
    radio_pairing_proof(psk, &other, 0, b);
    TEST_ASSERT_TRUE(memcmp(a, b, 32));
    radio_pairing_session_nonce(&challenge, n);
    radio_pairing_session_nonce(&other, b);
    TEST_ASSERT_TRUE(memcmp(n, b, 32));
    other = challenge;
    other.transport = RADIO_BLE;
    radio_pairing_proof(psk, &other, 0, b);
    TEST_ASSERT_TRUE(memcmp(a, b, 32));
}

static void test_random_or_provisioning_failure_revokes_old_pair(void)
{
    generate();
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_enable(0));
    TEST_ASSERT_EQUAL(HAL_BUSY, radio_pairing_generate(&pair, code));
    zero(code, 16);
    TEST_ASSERT_EQUAL(HAL_UNKNOWN_ID, hal_radio_secret_get(ack));
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_enable(1));
    RadioConfig cfg = {.port = 3333};
    strcpy(cfg.ssid, "test");
    strcpy(cfg.password, "temporary-test-code");
    TEST_ASSERT_EQUAL(ERR_OK, hal_radio_connect(RADIO_WIFI, &cfg));
    simRadioSecureAvailable(1, 0);
    TEST_ASSERT_EQUAL(HAL_NOT_SUPPORTED, radio_pairing_generate(&pair, code));
    zero(code, 16);
}

static void expectHex(const uint8_t bytes[32], const char *hex)
{
    const char digits[] = "0123456789abcdef";
    for (unsigned i = 0; i < 32; i++)
    {
        TEST_ASSERT_EQUAL(hex[2 * i], digits[bytes[i] >> 4]);
        TEST_ASSERT_EQUAL(hex[2 * i + 1], digits[bytes[i] & 15]);
    }
}

static void test_independent_python_transcript_vectors(void)
{
    uint8_t token[16], key[32], out[32];
    for (unsigned i = 0; i < 16; i++)
    {
        token[i] = (uint8_t)i;
    }
    radio_pairing_derive(token, 0x12345678, key);
    expectHex(key, "6d56f96b9fe567def99659c33934efcd7d6ed3ceebce1f277bf2145bf3ae5f73");
    RadioChallenge c = {.uid = 0x12345678, .session = 17, .transport = RADIO_WIFI};
    for (unsigned i = 0; i < 32; i++)
    {
        c.client_nonce[i] = (uint8_t)(i + 64);
        c.nonce[i] = (uint8_t)(i + 32);
    }
    radio_pairing_proof(key, &c, 0, out);
    expectHex(out, "02201c92ee0ee0750b7a5dee0abc188ea64040b3ebcfa5affd19facfa6195b5f");
    radio_pairing_session_nonce(&c, out);
    expectHex(out, "647f474270be741d70e34b76c699723ed19b5ec402d3db57c10827dea3096c1a");
}

static void test_new_hal_generation_supersedes_unread_disconnect_without_replay(void)
{
    generate();
    begin(RADIO_WIFI, generation, &challenge);
    uint32_t old = generation;
    TEST_ASSERT_EQUAL(ERR_OK, simRadioPeer(RADIO_WIFI, 0, &old));
    TEST_ASSERT_EQUAL(ERR_OK, simRadioPeer(RADIO_WIFI, 1, &generation));
    RadioChallenge next;
    begin(RADIO_WIFI, generation, &next);
    RadioChallenge ignored;
    TEST_ASSERT_EQUAL(HAL_UNKNOWN_ID,
                      radio_pairing_begin(&pair, RADIO_WIFI, old, client_nonce, &ignored));
    radio_pairing_disconnect(&pair, RADIO_WIFI, old);
    accept(RADIO_WIFI, generation, &next);
    TEST_ASSERT_NOT_NULL(radio_pairing_session(&pair, RADIO_WIFI, generation));
}

static void test_failed_or_corrupt_readback_revokes_unpublished_code(void)
{
    generate();
    simRadioSecretFailNext(1, 0, 0);
    TEST_ASSERT_EQUAL(HAL_IO, radio_pairing_generate(&pair, code));
    zero(code, 16);
    TEST_ASSERT_FALSE(pair.blocked);
    TEST_ASSERT_EQUAL(HAL_UNKNOWN_ID, hal_radio_secret_get(ack));
    simRadioSecretFailNext(0, 4, 0);
    TEST_ASSERT_EQUAL(HAL_IO, radio_pairing_generate(&pair, code));
    zero(code, 16);
    TEST_ASSERT_FALSE(pair.blocked);
    TEST_ASSERT_EQUAL(HAL_UNKNOWN_ID, hal_radio_secret_get(ack));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_failed_or_corrupt_readback_revokes_unpublished_code);
    RUN_TEST(test_new_hal_generation_supersedes_unread_disconnect_without_replay);
    RUN_TEST(test_independent_python_transcript_vectors);
    RUN_TEST(test_generate_mutual_auth_and_real_frame_keys);
    RUN_TEST(test_reflection_and_failure_cannot_refresh_same_generation);
    RUN_TEST(test_deadline_and_late_generation_do_not_resurrect_keys);
    RUN_TEST(test_both_transports_repair_and_revocation);
    RUN_TEST(test_ambiguous_persistence_never_releases_code_or_session);
    RUN_TEST(test_read_failure_and_removed_key_during_handshake);
    RUN_TEST(test_nonce_transport_and_phase_domains_are_distinct);
    RUN_TEST(test_random_or_provisioning_failure_revokes_old_pair);
    return UNITY_END();
}
