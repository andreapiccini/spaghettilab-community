# Radio authentication profile v1

This file specifies the implemented `radio_security.c` primitive. Production
Comm integrates it through radio_flow.c after the mutual handshake described in
RADIO_PAIRING.md; ownership, queues and teardown are documented in RADIO_FLOW.md.
Radio is disabled at boot and starts only through physical USB management.
Comm owns the Frame and session state. USB/CAN keep empty security. Secrets must come from protected provisioning/storage; a UID
or static firmware constant is never a pairing key.

Inputs are a 32-byte PSK, nonzero board UID, nonzero random session ID and fresh
32-byte board challenge. UID/session/counters are unsigned LE64. Host direction
is 0, board direction 1. Each direction key is HMAC-SHA-256 of PSK over ASCII
`SBB-RADIO-KDF-v1` (no NUL), UID, session ID, one direction byte, then challenge.
A new random challenge is mandatory on every connection and reboot, including
when a session ID happens to repeat. Generating and authenticating this fresh
challenge is the handshake's responsibility, not this stateless primitive.

Frame.security is exactly 32 bytes: session ID, counter, first 16 MAC bytes.
Counters begin at 1 independently in each direction and strictly increase.
UINT64_MAX may be used once; no wrap. A failed MAC, encoding or decode does not
advance state. An accepted message advances RX before any handler; a legitimate
retry must use a fresh counter with its original request_id. Flow deduplication
can then return the retained reply without repeating the action.

MAC input is ASCII `SBB-RADIO-FRAME-v1` (no NUL), direction byte, UID, then the
complete canonical nanopb Frame with security length32, session/counter retained
and its final16 security bytes set to zero. This preserves the RAD-01 proposal.
Streaming nanopb encoding feeds HMAC directly, so no additional full Frame or
600-byte canonical copy is needed. The receiver first compares re-encoding to
the entire incoming raw protobuf, rejecting unknown/duplicate fields, reordered
fields, explicit defaults and overlong varints. It then verifies the MAC using
a fixed16-byte comparison before committing RX. Bad decoded output is cleared.
Limit is the same600-byte raw packet bound. CRC/COBS remain outer framing.

An encoded outgoing packet is immutable across partial writes. Seal once after
admission to a TX slot; keep the bytes until delivered or the session closes.
Re-sealing fragments would advance counters incorrectly. Disconnection, USB
preemption, reset and pairing revocation must wipe session keys and discard old
queued bytes. A stored PSK alone does not authorize an incoming message or
refresh a KeepAlive. Authentication does not encrypt the application body.

Tests use standard HMAC vectors from https://www.rfc-editor.org/rfc/rfc4231
(short and long keys, split updates), and an independent Python hmac + protobuf
golden Frame. Tampering every byte, every truncation, duplicate/unknown fields,
overlong encoding, wrong key/UID/direction/challenge/session, out-of-order and
replayed counters, exhaustion, disabled session and failed TX encoding are
covered. Pairing, protected persistence, RF lifetime fencing and actual Flow
ownership are integrated and tested separately; physical encryption, entropy,
provisioning and RF interoperability remain final hardware gates.

The integrated pairing profile is specified in RADIO_PAIRING.md. Its effective
KDF challenge binds BOTH fresh peer nonces and transport. Raw cached replies can
be signed with radio_security_seal_raw AFTER actual priority selection; do not
cache/retransmit old sealed counters or decode another full Frame under TX lock.
The raw signer validates only the envelope and requires trusted canonical codec
bytes, so it must never be used as an untrusted receive validator.
