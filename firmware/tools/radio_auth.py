"""Radio profile v1 framing authentication; pairing/handshake lives above this.

The caller supplies the generated Frame class, verified pairing PSK and fresh
board challenge. This module never persists secrets or enables hardware.
"""

import hashlib
import hmac
import struct

MAX_COUNTER = (1 << 64) - 1
MAX_PACKET = 600


class RadioAuth:
    def __init__(self, frame_class, psk, uid, session, challenge, direction=0):
        if (
            len(psk) != 32
            or len(challenge) != 32
            or direction not in (0, 1)
            or not 0 < uid <= MAX_COUNTER
            or not 0 < session <= MAX_COUNTER
        ):
            raise ValueError("invalid radio session")
        self.frame_class = frame_class
        self.uid, self.session, self.direction = uid, session, direction
        self.keys = tuple(
            hmac.digest(
                psk,
                b"SBB-RADIO-KDF-v1" + struct.pack("<QQB", uid, session, d) + challenge,
                hashlib.sha256,
            )
            for d in (0, 1)
        )
        self.tx = self.rx = 0

    def close(self):
        # Python immutable byte objects cannot promise physical memory wiping.
        self.keys = None
        self.tx = self.rx = 0

    def _tag(self, frame, direction):
        return hmac.digest(
            self.keys[direction],
            b"SBB-RADIO-FRAME-v1"
            + struct.pack("<BQ", direction, self.uid)
            + frame.SerializeToString(deterministic=True),
            hashlib.sha256,
        )[:16]

    def seal(self, frame):
        if self.keys is None or self.tx == MAX_COUNTER or frame.security:
            raise ValueError("inactive/exhausted session or existing security")
        # Never modify caller's request; it may be retained for logical retry.
        out = self.frame_class()
        out.CopyFrom(frame)
        if out.WhichOneof("body") is None:
            raise ValueError("missing Frame body")
        prefix = struct.pack("<QQ", self.session, self.tx + 1)
        out.security = prefix + bytes(16)
        out.security = prefix + self._tag(out, self.direction)
        raw = out.SerializeToString(deterministic=True)
        if len(raw) > MAX_PACKET:
            raise ValueError("radio packet too large")
        self.tx += 1
        return raw

    def open(self, raw):
        if self.keys is None or not 0 < len(raw) <= MAX_PACKET:
            raise ValueError("invalid radio packet")
        frame = self.frame_class()
        try:
            frame.ParseFromString(raw)
        except Exception as exc:
            raise ValueError("malformed radio packet") from exc
        # Unknown fields must be discarded BEFORE the canonical comparison.
        frame.DiscardUnknownFields()
        if (
            frame.WhichOneof("body") is None
            or len(frame.security) != 32
            or frame.SerializeToString(deterministic=True) != raw
        ):
            raise ValueError("noncanonical radio packet")
        session, counter = struct.unpack("<QQ", frame.security[:16])
        if session != self.session or not self.rx < counter <= MAX_COUNTER:
            raise ValueError("stale radio packet")
        supplied = frame.security[16:]
        prefix = frame.security[:16]
        frame.security = prefix + bytes(16)
        expected = self._tag(frame, self.direction ^ 1)
        if not hmac.compare_digest(supplied, expected):
            raise ValueError("radio authentication failed")
        frame.security = prefix + supplied
        self.rx = counter
        return frame
