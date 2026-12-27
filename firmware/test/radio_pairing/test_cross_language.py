"""Actual C pairing store + challenge + Frame keys, driven by Python client."""

import sys
import subprocess
import unittest
from pathlib import Path

peer = sys.argv.pop(1)
sys.path.insert(0, sys.argv.pop(1))
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))
import flow_pb2
from radio_pairing import ClientHandshake, Challenge, pairing_psk, canonical_handshake


class WireTests(unittest.TestCase):
    def setUp(self):
        self.proc = subprocess.Popen(
            [peer], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True
        )
        line = self.proc.stdout.readline().strip().split()
        self.assertEqual(line[0], "CODE")
        self.key = pairing_psk(bytes.fromhex(line[1]), 0x12345678)

    def tearDown(self):
        self.proc.stdin.close()
        self.assertEqual(self.proc.wait(timeout=3), 0)
        self.proc.stdout.close()

    def command(self, line):
        self.proc.stdin.write(line + "\n")
        self.proc.stdin.flush()
        return self.proc.stdout.readline().strip()

    def connect(self):
        host = ClientHandshake(flow_pb2.Frame, self.key, 0x12345678, 0)
        begin = host.begin_frame(100)
        line = self.command("WIRE " + begin.SerializeToString(deterministic=True).hex()).split()
        self.assertEqual(line[0], "WIRE")
        challenge = canonical_handshake(flow_pb2.Frame, bytes.fromhex(line[1]))
        answer = host.answer_frame(challenge, 101)
        c = host.pending
        line = self.command("WIRE " + answer.SerializeToString(deterministic=True).hex()).split()
        self.assertEqual(line[0], "WIRE")
        acceptance = canonical_handshake(flow_pb2.Frame, bytes.fromhex(line[1]))
        return host.accept_frame(acceptance), c

    def test_response_role_and_ambiguous_request_cannot_begin_a_session(self):
        packet = flow_pb2.Frame(request_id=7)
        packet.radio_handshake.stage = 1
        packet.radio_handshake.client_nonce = bytes(32)
        self.assertEqual(self.command("WIRE " + packet.SerializeToString().hex()), "ERR")
        packet.radio_handshake.stage = 0
        packet.radio_handshake.board = 0
        raw = packet.SerializeToString(deterministic=True)
        self.assertEqual(self.command("WIRE " + (raw + b"\x08\x07").hex()), "ERR")
        auth, _ = self.connect()
        packet = flow_pb2.Frame(request_id=7)
        packet.hello.protocol_version = 1
        response = self.command("FRAME " + auth.seal(packet).hex()).split()
        self.assertEqual(response[0], "FRAME")
        self.assertEqual(auth.open(bytes.fromhex(response[1])).request_id, 7)

    def test_pairing_reconnect_full_payload_replay_and_revoke(self):
        auth, old_challenge = self.connect()
        old_packet = None
        for i in range(1, 7):
            frame = flow_pb2.Frame(request_id=i, target_board=300)
            frame.firmware_chunk.index = i
            frame.firmware_chunk.data = bytes(range(256)) * 2
            raw = auth.seal(frame)
            if old_packet is None:
                old_packet = raw
            line = self.command("FRAME " + raw.hex()).split()
            self.assertEqual(line[0], "FRAME")
            response = auth.open(bytes.fromhex(line[1]))
            response.security = b""
            self.assertEqual(response, frame)
            self.assertEqual(self.command("FRAME " + raw.hex()), "ERR")
        self.assertEqual(self.command("DISCONNECT"), "DONE")
        fresh = ClientHandshake(flow_pb2.Frame, self.key, 0x12345678, 0)
        with self.assertRaises(ValueError):
            fresh.answer(old_challenge)
        new_auth, c = self.connect()
        self.assertNotEqual(c.nonce, old_challenge.nonce)
        self.assertEqual(self.command("FRAME " + old_packet.hex()), "ERR")
        frame = flow_pb2.Frame(request_id=99)
        frame.hello.protocol_version = 1
        packet = new_auth.seal(frame)
        line = self.command("FRAME " + packet.hex()).split()
        self.assertEqual(line[0], "FRAME")
        self.assertEqual(new_auth.open(bytes.fromhex(line[1])).request_id, 99)
        self.assertEqual(self.command("REVOKE"), "DONE")
        self.assertEqual(self.command("FRAME " + new_auth.seal(frame).hex()), "ERR")
        self.assertEqual(self.command("BEGIN " + bytes(range(32)).hex()), "ERR")


if __name__ == "__main__":
    unittest.main()
