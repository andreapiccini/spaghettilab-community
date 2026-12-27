/** Comm-owned RAD-04 pairing/handshake. Caller-owned state belongs in radio
 * PSRAM, not a task stack. Init once at boot. Only the physical USB owner may
 * generate/revoke a pairing; these functions do not grant that permission.
 * Transport generation must come from the HAL event, never from wire input. */
#pragma once
#include "radio_security.h"
#include "hal_radio.h"

typedef struct
{
    uint64_t uid;
    uint64_t session;
    uint8_t nonce[32];
    uint8_t client_nonce[32];
    uint8_t proof[32];
    uint8_t transport;
} RadioChallenge;

typedef struct
{
    RadioSecurity security;
    RadioChallenge challenge;
    uint64_t deadline;
    uint32_t generation;
    uint8_t state;
} RadioHandshake;

typedef struct
{
    RadioHandshake links[RADIO_TRANSPORT_COUNT];
    uint8_t blocked;
} RadioPairing;

void radio_pairing_init(RadioPairing *pair);
/** Revokes old stored key and both in-RAM sessions BEFORE generating code.
 * Returns16 random bytes exactly once after successful persistence and matching readback; host uses
 * radio_pairing_derive. Output is wiped on failure, including ambiguous commit.
 * RF must already be running. Never expose this over an untrusted radio. */
ErrorCode radio_pairing_generate(RadioPairing *pair, uint8_t code[16]);
ErrorCode radio_pairing_revoke(RadioPairing *pair);
void radio_pairing_derive(const uint8_t code[16], uint64_t uid, uint8_t psk[32]);
/** One challenge per connected generation, expires after5seconds. Client must
 * supply a fresh OS-random32-byte nonce to prevent replay against the host. A duplicate
 * call cannot refresh it. A proven new HAL generation supersedes old state,
 * including when CONNECTED replaced an unread disconnect event. */
ErrorCode radio_pairing_begin(RadioPairing *pair, RadioTransport transport, uint32_t generation,
                              const uint8_t client_nonce[32], RadioChallenge *out);
/** Client proof has a distinct domain from challenge/accept proofs. It is
 * single-use; a failed pending proof expires only that link. Replaying a
 * completed handshake is rejected without disturbing live Frame counters. */
ErrorCode radio_pairing_accept(RadioPairing *pair, RadioTransport transport, uint32_t generation,
                               uint64_t session, const uint8_t client_proof[32],
                               uint8_t acceptProof[32]);
/** Helpers for clients/tests. Production host must verify challenge proof and
 * then acceptance proof before sending application Frames. */
void radio_pairing_session_nonce(const RadioChallenge *challenge, uint8_t out[32]);
void radio_pairing_proof(const uint8_t psk[32], const RadioChallenge *challenge, uint8_t phase,
                         uint8_t out[32]);
/** Only an authenticated exact-generation connection exposes its Frame keys.
 * This does not claim Flow ownership; USB priority/one owner is a separate gate. */
RadioSecurity *radio_pairing_session(RadioPairing *pair, RadioTransport transport,
                                     uint32_t generation);
void radio_pairing_disconnect(RadioPairing *pair, RadioTransport transport, uint32_t generation);
