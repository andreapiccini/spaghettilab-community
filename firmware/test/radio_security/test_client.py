"""Independent Python implementation agrees with the C golden wire vector."""

import sys
import unittest
from pathlib import Path

sys.path.insert(0, sys.argv.pop(1))
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))
import flow_pb2
from radio_auth import RadioAuth, MAX_COUNTER


class ClientTests(unittest.TestCase):
    def setUp(self):
        args = (flow_pb2.Frame, bytes(range(32)), 0x12345678, 17, bytes(range(32, 64)))
        self.host = RadioAuth(*args)
        self.board = RadioAuth(*args, direction=1)
        self.frame = flow_pb2.Frame(request_id=7)
        self.frame.hello.protocol_version = 1

    def test_wire_and_bidirectional(self):
        raw = self.host.seal(self.frame)
        self.assertEqual(
            raw.hex(),
            "08071a201100000000000000010000000000000064a6ea589531013396e04a193488935f52020801",
        )
        self.assertFalse(self.frame.security)
        reply = self.board.open(raw)
        reply.security = b""
        self.assertEqual(self.host.open(self.board.seal(reply)).request_id, 7)
        with self.assertRaises(ValueError):
            self.board.open(raw)

    def test_tampering_and_noncanonical(self):
        raw = self.host.seal(self.frame)
        for i in range(len(raw)):
            damaged = bytearray(raw)
            damaged[i] ^= 1
            with self.assertRaises(ValueError):
                self.board.open(bytes(damaged))
            self.assertEqual(self.board.rx, 0)
        for damaged in (raw + b"\xa0\x06\0", raw + b"\x08\x07", b"\x08\x87\0" + raw[2:]):
            with self.assertRaises(ValueError):
                self.board.open(damaged)
        self.board.open(raw)

    def test_exhaustion_and_close(self):
        self.host.tx = MAX_COUNTER - 1
        self.board.open(self.host.seal(self.frame))
        self.assertEqual(self.board.rx, MAX_COUNTER)
        with self.assertRaises(ValueError):
            self.host.seal(self.frame)
        self.host.close()
        with self.assertRaises(ValueError):
            self.host.seal(self.frame)


if __name__ == "__main__":
    unittest.main()
