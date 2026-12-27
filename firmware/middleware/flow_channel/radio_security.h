/** Comm-owned authentication only; never opens a Flow session by itself.
 * Start only after a physical-owner-approved pairing and authenticated handshake.
 * nonce must be a fresh 32-byte hardware challenge, never reused with this PSK.
 * Each endpoint uses opposite txDirection (host=0, board=1).
 * No heap/Frame copy; caller owns Frame exclusively for each call. */
#pragma once
#include "message_codec.h"

typedef struct
{
    uint8_t keys[2][32];
    uint64_t uid;
    uint64_t session;
    uint64_t tx;
    uint64_t rx;
    uint8_t active;
    uint8_t txDirection;
} RadioSecurity;

ErrorCode radio_security_start(RadioSecurity *s, const uint8_t psk[32], uint64_t uid,
                               uint64_t session, const uint8_t nonce[32], uint8_t txDirection);
void radioSecurityClear(RadioSecurity *s);
/** Fills 32B security and returns canonical raw protobuf. Counter commits only
 * on successful encoding. Once sealed, retain these immutable bytes for a
 * partial physical TX; never call seal again for the same queued fragment. */
ErrorCode radioSecuritySeal(RadioSecurity *s, sbb_Frame *frame, uint8_t *raw, uint16_t max,
                            uint16_t *len);
/** Decode + strict canonical byte comparison + MAC + monotonic counter, in
 * that order, before any dispatch/keepalive/dedup. No RX counter change on
 * failure. Clears decoded output on every failure. */
ErrorCode radio_security_open(RadioSecurity *s, const uint8_t *raw, uint16_t len, sbb_Frame *frame);
/** Comm TX only: seal trusted canonical raw protobuf from codec/cache without
 * decoding into another full Frame. Validates the top-level envelope only;
 * this is NOT untrusted-input admission. Input/output must not overlap.
 * Sign only AFTER priority selection, once per pinned packet, so wire counters
 * follow delivery order and cached logical replies receive a fresh counter. */
ErrorCode radio_security_seal_raw(RadioSecurity *s, const uint8_t *raw, uint16_t len, uint8_t *out,
                                  uint16_t max, uint16_t *out_len);
