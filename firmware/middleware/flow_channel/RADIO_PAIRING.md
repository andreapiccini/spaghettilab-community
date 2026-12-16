# Pairing and mutual authentication v1

Implemented by radio_pairing.c, with a matching tools/radio_pairing.py client.
The caller owns one RadioPairing in bounded radio PSRAM (two link states),
serializes calls in Comm, and initializes once at boot. Production radio_flow.c
invokes it from physical USB management and generation-fenced Wi-Fi/BLE receive
paths. Software integration does not replace physical RAD-01..04 acceptance.

Only an authenticated PHYSICAL USB owner may generate/revoke pairing; neither
CAN forwarding nor any wireless peer may call those operations. Generation
wipes both live sessions and revokes the old persisted key first. Sixteen true
random bytes form the128-bit code, returned only after successful storage and matching32-byte readback.
PSK = HMAC-SHA-256(code, ASCII `SBB-RADIO-PAIRING-v1` || board_UID_LE64), no NUL.
No short PIN, fixed key or UID-only derivation. Failure clears output/candidate
keys and attempts revocation. An ambiguous write followed by failed revocation
latches blocked; no challenge/session is available until explicit revoke succeeds.
The SIM models that exact double-failure scenario. RF must already be running;
no ADC entropy or automatic eFuse programming is introduced here.

For each new physical generation, the host sends an OS-random32-byte nonce.
The board reads its protected PSK, generates40 RF-random bytes (nonzero64-bit
session ID plus32-byte board nonce), and binds both nonces to its UID/transport.
A challenge expires after5seconds on the monotonic HAL clock. Duplicates cannot
replace/refresh it. After a failed pending proof the generation remains rejected
until actual disconnect/new HAL generation, preventing restart of that challenge
on the same stream. A new HAL-proven generation can supersede an unread old
DISCONNECTED event; a wire-supplied generation never authorizes replacement.

The fixed transcript is:

    phase_u8 || transport_u8 || board_UID_LE64 || session_LE64
    || client_nonce_32 || board_nonce_32

Proof = full32-byte HMAC-SHA-256(PSK, ASCII `SBB-RADIO-HANDSHAKE-v1` || transcript),
no NUL. Phase0 is the board challenge proof,1 the client proof,2 board acceptance.
Client verifies exact expected UID/transport and its own fresh nonce, then phase0,
before returning phase1. Board validates generation, deadline, session and phase1
in a fixed32-byte comparison; only then returns phase2 and publishes Frame keys.
Client publishes Frame keys only after phase2 and before its own5second deadline.
A replayed board challenge/acceptance cannot authenticate a fresh host nonce.
Reflection cannot cross the three domains. Replaying a completed handshake is
rejected without resetting existing Frame keys/counters. Late old-generation
proof/disconnect cannot destroy a newer session. PSK is reread at acceptance,
so a removed/changed/unreadable stored key cannot complete an old challenge.

The32-byte challenge input to the existing RadioSecurity KDF is the SHA-256 of
ASCII `SBB-RADIO-SESSION-v1` || transport_u8 || client_nonce_32 || board_nonce_32.
UID/session are also bound by that KDF. This supplies both peers' freshness and
transport binding; do not pass only the bare board nonce to radio_security_start
when using this handshake. Frame MAC/counters remain the canonical zero-tag
profile in RADIO_SECURITY.md. The profile authenticates; it does not add body
encryption. WPA2/BLE link encryption remains a transport acceptance requirement.

radio_security_seal_raw signs trusted canonical codec/cache bytes without
allocating/decoding a second full Frame or modifying producers' const Frames.
It checks the top-level envelope, inserts the32-byte security at canonical
field3 position and applies the same zero-tag MAC. It is not a decoder/admission
path for untrusted input. Input/output cannot overlap. Signing MUST occur in
Comm after priority selection, once for the pinned packet: assigning counters
on enqueue would let a later urgent packet invalidate older queued counters.
Keep sealed bytes immutable through partial TX. Store logical cached replies
UNSIGNED; a deduplicated request with a fresh RX counter needs a fresh outbound
counter, not replay of the previously sealed packet. Do not acquire shared
reply Frame scratch while holding TX lock (existing producers take scratch
before TX lock). Raw signing avoids that lock inversion and extra4.7KiB Frame.
Radio packet/page admission must include34-byte security plus CRC/COBS overhead.

The typed USB controls, handshake dispatcher, Flow ownership and signed
TX/cache/gateway integration are now connected; see RADIO_FLOW.md. A handshake
still grants no application ownership without a valid local Hello. Remaining
acceptance includes physical encrypted BLE GATT interoperability, SDK runtime
memory/timing and RF/ADC2 validation. The NimBLE backend and desktop TCP/BLE
adapters are implemented. The host GATT/HAL models and actual SDK-source tests
are separate evidence, not physical BLE interoperability.

Tests: independent Python golden PSK/proof/session-nonce vectors; eleven C cases
cover mutual proof + actual Frame keys, deadlines, generations, coalesced link
events, both transports, revocation, key-read failure and ambiguous commit/revoke.
Four Python cases include fresh-host replay rejection and reflection. A test-only
C peer calls the actual pairing HAL/storage model and exchanges binary512-byte
Frame payloads with the Python client, rejects replay after reconnect and rejects
traffic after revoke. This proves software interoperability, not physical RF,
encryption, entropy quality, provisioning or complete Flow dispatch.
