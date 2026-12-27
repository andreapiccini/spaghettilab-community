#include <string.h>
#include "radio_pairing.h"
#include "hal_platform_services.h"
#include "hal_system.h"
#include "hmac_sha256.h"
#include "error_codes.h"

enum
{
    PAIR_PENDING = 1,
    PAIR_AUTHENTICATED = 2,
    PAIR_FAILED = 3
};

static int equal32(const uint8_t *a, const uint8_t *b);

static void le64(uint8_t *p, uint64_t n)
{
    for (unsigned i = 0; i < 8; i++)
    {
        p[i] = (uint8_t)n;
        n >>= 8;
    }
}

static uint64_t rd64(const uint8_t *p)
{
    uint64_t n = 0;

    for (unsigned i = 0; i < 8; i++)
    {
        n |= (uint64_t)p[i] << (8 * i);
    }
    return n;
}

static int valid(RadioTransport t)
{
    return (unsigned)t < RADIO_TRANSPORT_COUNT;
}

void radio_pairing_init(RadioPairing *pair)
{
    if (pair)
    {
        crypto_wipe(pair, sizeof *pair);
    }
}

void radio_pairing_derive(const uint8_t code[16], uint64_t uid, uint8_t psk[32])
{
    const uint8_t domain[] = "SBB-RADIO-PAIRING-v1";
    uint8_t id[8];
    le64(id, uid);
    HmacSha256 h;
    hmac_sha256_init(&h, code, 16);
    hmac_sha256_update(&h, domain, sizeof domain - 1);
    hmac_sha256_update(&h, id, sizeof id);
    hmac_sha256_final(&h, psk);
}

ErrorCode radio_pairing_revoke(RadioPairing *pair)
{
    if (!pair)
    {
        return COM_INVALID_MESSAGE;
    }
    crypto_wipe(pair->links, sizeof pair->links);
    pair->blocked = 1;
    ErrorCode err = hal_radio_secret_erase();
    if (err == ERR_OK)
    {
        pair->blocked = 0;
    }
    return err;
}

ErrorCode radio_pairing_generate(RadioPairing *pair, uint8_t code[16])
{
    if (!code)
    {
        return COM_INVALID_MESSAGE;
    }
    crypto_wipe(code, 16);
    if (!pair)
    {
        return COM_INVALID_MESSAGE;
    }
    ErrorCode err = radio_pairing_revoke(pair);
    if (err != ERR_OK)
    {
        return err;
    }
    uint8_t candidate[16] = {0};
    uint8_t psk[32] = {0};
    uint8_t verified[32] = {0};
    uint64_t uid = 0;
    err = hal_unique_id(&uid);
    if (err == ERR_OK && !uid)
    {
        err = HAL_IO;
    }
    if (err == ERR_OK)
    {
        err = hal_radio_random(candidate, sizeof candidate);
    }
    if (err == ERR_OK)
    {
        radio_pairing_derive(candidate, uid, psk);
        err = hal_radio_secret_set(psk);
    }
    if (err == ERR_OK)
    {
        err = hal_radio_secret_get(verified);
    }
    if (err == ERR_OK && !equal32(psk, verified))
    {
        err = HAL_IO;
    }
    if (err == ERR_OK)
    {
        memcpy(code, candidate, 16);
    }
    else
    {
        (void)radio_pairing_revoke(pair); /* blocked remains latched if revoke fails */
    }
    crypto_wipe(candidate, sizeof candidate);
    crypto_wipe(psk, sizeof psk);
    crypto_wipe(verified, sizeof verified);
    return err;
}

void radio_pairing_proof(const uint8_t psk[32], const RadioChallenge *challenge, uint8_t phase,
                         uint8_t out[32])
{
    /* phase0 board challenge,1 client authentication,2 board acceptance. */
    const uint8_t domain[] = "SBB-RADIO-HANDSHAKE-v1";
    uint8_t metadata[18];
    metadata[0] = phase;
    metadata[1] = challenge->transport;
    le64(metadata + 2, challenge->uid);
    le64(metadata + 10, challenge->session);
    HmacSha256 h;
    hmac_sha256_init(&h, psk, 32);
    hmac_sha256_update(&h, domain, sizeof domain - 1);
    hmac_sha256_update(&h, metadata, sizeof metadata);
    hmac_sha256_update(&h, challenge->client_nonce, 32);
    hmac_sha256_update(&h, challenge->nonce, 32);
    hmac_sha256_final(&h, out);
}

void radio_pairing_session_nonce(const RadioChallenge *challenge, uint8_t out[32])
{
    const uint8_t domain[] = "SBB-RADIO-SESSION-v1";
    Sha256 h;
    sha256_init(&h);
    sha256_update(&h, domain, sizeof domain - 1);
    sha256_update(&h, &challenge->transport, 1);
    sha256_update(&h, challenge->client_nonce, 32);
    sha256_update(&h, challenge->nonce, 32);
    sha256_final(&h, out);
    crypto_wipe(&h, sizeof h);
}

static void reject(RadioHandshake *link)
{
    uint32_t generation = link->generation;
    crypto_wipe(link, sizeof *link);
    link->generation = generation;
    link->state = PAIR_FAILED;
}

static int equal32(const uint8_t *a, const uint8_t *b)
{
    unsigned different = 0;

    for (unsigned i = 0; i < 32; i++)
    {
        different |= a[i] ^ b[i];
    }
    return !different;
}

ErrorCode radio_pairing_begin(RadioPairing *pair, RadioTransport transport, uint32_t generation,
                              const uint8_t client_nonce[32], RadioChallenge *out)
{
    if (!out)
    {
        return COM_INVALID_MESSAGE;
    }
    memset(out, 0, sizeof *out);
    if (!pair || !valid(transport) || !generation || !client_nonce)
    {
        return COM_INVALID_MESSAGE;
    }
    if (pair->blocked)
    {
        return HAL_IO;
    }
    RadioHandshake *link = &pair->links[transport];
    RadioStatus status;
    ErrorCode err = hal_radio_link_status(transport, &status);
    if (err != ERR_OK || !status.connected || status.generation != generation)
    {
        return HAL_UNKNOWN_ID;
    }
    /* CONNECTED may supersede an unread DISCONNECTED event. Only the HAL's
     * actual new generation can replace old state; a late wire packet cannot. */
    if (link->generation && link->generation != generation)
    {
        crypto_wipe(link, sizeof *link);
    }
    if (link->state)
    {
        return HAL_BUSY;
    }
    uint8_t psk[32] = {0};
    uint8_t random[40] = {0};
    uint64_t uid = 0;
    err = hal_radio_secret_get(psk);
    if (err == ERR_OK)
    {
        err = hal_unique_id(&uid);
    }
    if (err == ERR_OK && !uid)
    {
        err = HAL_IO;
    }
    if (err == ERR_OK)
    {
        err = hal_radio_random(random, sizeof random);
    }
    if (err == ERR_OK && !rd64(random))
    {
        err = HAL_IO;
    }
    uint64_t now = hal_time_us();
    if (err == ERR_OK && now > UINT64_MAX - 5000000u)
    {
        err = HAL_IO;
    }
    if (err == ERR_OK)
    {
        link->challenge.uid = uid;
        link->challenge.session = rd64(random);
        link->challenge.transport = (uint8_t)transport;
        memcpy(link->challenge.client_nonce, client_nonce, 32);
        memcpy(link->challenge.nonce, random + 8, 32);
        radio_pairing_proof(psk, &link->challenge, 0, link->challenge.proof);
        link->generation = generation;
        link->deadline = now + 5000000u;
        link->state = PAIR_PENDING;
        *out = link->challenge;
    }
    crypto_wipe(psk, sizeof psk);
    crypto_wipe(random, sizeof random);
    return err;
}

ErrorCode radio_pairing_accept(RadioPairing *pair, RadioTransport transport, uint32_t generation,
                               uint64_t session, const uint8_t client_proof[32],
                               uint8_t acceptProof[32])
{
    if (!acceptProof)
    {
        return COM_INVALID_MESSAGE;
    }
    crypto_wipe(acceptProof, 32);
    if (!pair || !valid(transport) || !generation || !client_proof)
    {
        return COM_INVALID_MESSAGE;
    }
    RadioHandshake *link = &pair->links[transport];
    /* A late old-peer packet never destroys a newer challenge/session. */
    if (link->generation != generation)
    {
        return HAL_UNKNOWN_ID;
    }
    /* Replaying a completed handshake never restarts or destroys live Frame
     * keys/counters. Pending authentication failures still fail closed. */
    if (!pair->blocked && link->state == PAIR_AUTHENTICATED)
    {
        return COM_INTEGRITY;
    }
    RadioStatus status;
    ErrorCode err = hal_radio_link_status(transport, &status);
    if (pair->blocked || link->state != PAIR_PENDING || link->challenge.session != session ||
        hal_time_us() >= link->deadline || err != ERR_OK || !status.connected ||
        status.generation != generation)
    {
        reject(link);
        return COM_INTEGRITY;
    }
    uint8_t psk[32] = {0};
    uint8_t expected[32] = {0};
    err = hal_radio_secret_get(psk);
    if (err == ERR_OK)
    {
        radio_pairing_proof(psk, &link->challenge, 1, expected);
        if (!equal32(expected, client_proof))
        {
            err = COM_INTEGRITY;
        }
    }
    if (err == ERR_OK)
    {
        uint8_t nonce[32];
        radio_pairing_session_nonce(&link->challenge, nonce);
        err = radio_security_start(&link->security, psk, link->challenge.uid, session, nonce, 1);
        crypto_wipe(nonce, sizeof nonce);
    }
    if (err == ERR_OK)
    {
        radio_pairing_proof(psk, &link->challenge, 2, acceptProof);
        link->state = PAIR_AUTHENTICATED;
        link->deadline = 0;
    }
    else
    {
        reject(link);
    }
    crypto_wipe(psk, sizeof psk);
    crypto_wipe(expected, sizeof expected);
    return err;
}

RadioSecurity *radio_pairing_session(RadioPairing *pair, RadioTransport transport,
                                     uint32_t generation)
{
    if (!pair || pair->blocked || !valid(transport) || !generation)
    {
        return NULL;
    }
    RadioHandshake *link = &pair->links[transport];
    RadioStatus status;
    if (link->state != PAIR_AUTHENTICATED || link->generation != generation)
    {
        return NULL;
    }
    if (hal_radio_link_status(transport, &status) != ERR_OK || !status.connected ||
        status.generation != generation)
    {
        crypto_wipe(link, sizeof *link);
        return NULL;
    }
    return &link->security;
}

void radio_pairing_disconnect(RadioPairing *pair, RadioTransport transport, uint32_t generation)
{
    if (pair && valid(transport) && generation && pair->links[transport].generation == generation)
    {
        crypto_wipe(&pair->links[transport], sizeof pair->links[transport]);
    }
}
