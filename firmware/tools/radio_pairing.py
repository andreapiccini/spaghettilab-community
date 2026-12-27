"""Radio pairing profile v1. Pairing code is delivered through trusted USB.

Every connection must create a NEW ClientHandshake with OS-random client nonce.
The device challenge also contributes fresh entropy. No credentials are written
by this module. This handshake is not a replacement for Flow ownership gates.
"""

from dataclasses import dataclass
import hashlib
import hmac
import os
import struct
import time
from radio_auth import RadioAuth, MAX_COUNTER


@dataclass(frozen=True)
class Challenge:
    uid: int
    session: int
    transport: int
    client_nonce: bytes
    nonce: bytes
    proof: bytes


def pairing_psk(code, uid):
    if len(code) != 16 or not 0 < uid <= MAX_COUNTER:
        raise ValueError("invalid pairing code or board")
    return hmac.digest(code, b"SBB-RADIO-PAIRING-v1" + struct.pack("<Q", uid), "sha256")


def handshake_proof(psk, challenge, phase):
    if (
        len(psk) != 32
        or phase not in (0, 1, 2)
        or challenge.transport not in (0, 1)
        or not 0 < challenge.uid <= MAX_COUNTER
        or not 0 < challenge.session <= MAX_COUNTER
        or len(challenge.client_nonce) != 32
        or len(challenge.nonce) != 32
    ):
        raise ValueError("invalid radio challenge")
    return hmac.digest(
        psk,
        b"SBB-RADIO-HANDSHAKE-v1"
        + struct.pack("<BBQQ", phase, challenge.transport, challenge.uid, challenge.session)
        + challenge.client_nonce
        + challenge.nonce,
        "sha256",
    )


def session_nonce(challenge):
    return hashlib.sha256(
        b"SBB-RADIO-SESSION-v1"
        + bytes([challenge.transport])
        + challenge.client_nonce
        + challenge.nonce
    ).digest()


class ClientHandshake:
    def __init__(
        self, frame_class, psk, uid, transport, *, random_bytes=os.urandom, clock=time.monotonic
    ):
        if len(psk) != 32 or not 0 < uid <= MAX_COUNTER or transport not in (0, 1):
            raise ValueError("invalid radio pairing")
        self.frame_class, self.psk, self.uid, self.transport = (
            frame_class,
            bytes(psk),
            uid,
            transport,
        )
        # Injection is for deterministic tests; production uses OS randomness.
        self.client_nonce = bytes(random_bytes(32))
        if len(self.client_nonce) != 32:
            raise ValueError("invalid randomness")
        self.clock, self.deadline = clock, clock() + 5.0
        self.pending, self.finished = None, False

    def close(self):
        self.psk, self.pending, self.finished = None, None, True

    def answer(self, challenge):
        if (
            self.finished
            or self.pending is not None
            or self.clock() >= self.deadline
            or challenge.uid != self.uid
            or challenge.transport != self.transport
            or challenge.client_nonce != self.client_nonce
            or len(challenge.proof) != 32
            or not 0 < challenge.session <= MAX_COUNTER
            or len(challenge.nonce) != 32
        ):
            self.close()
            raise ValueError("unexpected radio challenge")
        expected = handshake_proof(self.psk, challenge, 0)
        if not hmac.compare_digest(challenge.proof, expected):
            self.close()
            raise ValueError("board authentication failed")
        self.pending = challenge
        return handshake_proof(self.psk, challenge, 1)

    def begin_frame(self, request_id):
        if (
            self.finished
            or self.clock() >= self.deadline
            or hasattr(self, "_begin_id")
            or type(request_id) is not int
            or not 0 < request_id <= 0xFFFFFFFF
        ):
            self.close()
            raise ValueError("invalid handshake begin")
        self._begin_id = request_id
        frame = self.frame_class(request_id=request_id)
        frame.radio_handshake.client_nonce = self.client_nonce
        return frame

    def answer_frame(self, frame, request_id):
        if (
            not hasattr(self, "_begin_id")
            or self.finished
            or frame.request_id != self._begin_id
            or frame.target_board
            or frame.security
            or frame.WhichOneof("body") != "radio_handshake"
            or type(request_id) is not int
            or not 0 < request_id <= 0xFFFFFFFF
        ):
            self.close()
            raise ValueError("invalid board challenge envelope")
        wire = frame.radio_handshake
        if wire.stage != 1:
            self.close()
            raise ValueError("invalid board challenge role")
        challenge = Challenge(
            wire.board,
            wire.session,
            wire.transport,
            bytes(wire.client_nonce),
            bytes(wire.nonce),
            bytes(wire.proof),
        )
        proof = self.answer(challenge)
        self._auth_id = request_id
        result = self.frame_class(request_id=request_id)
        result.radio_handshake.stage = 2
        result.radio_handshake.session = challenge.session
        result.radio_handshake.proof = proof
        return result

    def accept_frame(self, frame):
        wire = frame.radio_handshake
        if (
            not hasattr(self, "_auth_id")
            or self.finished
            or self.pending is None
            or frame.request_id != self._auth_id
            or frame.target_board
            or frame.security
            or frame.WhichOneof("body") != "radio_handshake"
            or wire.stage != 3
            or wire.session != self.pending.session
            or wire.board != self.uid
            or wire.transport != self.transport
            or wire.client_nonce
            or wire.nonce
        ):
            self.close()
            raise ValueError("invalid board acceptance envelope")
        return self.accept(bytes(wire.proof))

    def accept(self, proof):
        if (
            self.finished
            or self.pending is None
            or self.clock() >= self.deadline
            or len(proof) != 32
        ):
            self.close()
            raise ValueError("unexpected radio acceptance")
        challenge = self.pending
        if not hmac.compare_digest(proof, handshake_proof(self.psk, challenge, 2)):
            self.close()
            raise ValueError("board acceptance authentication failed")
        auth = RadioAuth(
            self.frame_class, self.psk, self.uid, challenge.session, session_nonce(challenge)
        )
        self.close()
        return auth


def canonical_handshake(frame_class, raw):
    if not 0 < len(raw) <= 600:
        raise ValueError("invalid handshake packet")
    message = frame_class()
    try:
        message.ParseFromString(raw)
    except Exception as exc:
        raise ValueError("malformed handshake packet") from exc
    message.DiscardUnknownFields()
    if (
        message.SerializeToString(deterministic=True) != raw
        or message.security
        or message.target_board
        or message.WhichOneof("body") != "radio_handshake"
    ):
        raise ValueError("noncanonical handshake packet")
    return message


def ble_passkey(code, uid):
    """Six-digit authenticated SMP PIN, distinct from the128-bit Flow code."""
    psk = pairing_psk(code, uid)
    digest = hmac.digest(psk, b"SBB-RADIO-BLE-PASSKEY-v1" + struct.pack("<Q", uid), "sha256")
    return f'{int.from_bytes(digest[:4],"little")%1000000:06d}'
