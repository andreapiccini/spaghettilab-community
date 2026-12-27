import sys
import subprocess
import unittest
from pathlib import Path

peer = sys.argv.pop(1)
sys.path.insert(0, sys.argv.pop(1))
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))
import flow_pb2
from radio_auth import RadioAuth


class WireTests(unittest.TestCase):
    def setUp(self):
        self.proc = subprocess.Popen(
            [peer], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True
        )
        self.host = RadioAuth(
            flow_pb2.Frame, bytes(range(32)), 0x12345678, 17, bytes(range(32, 64))
        )

    def tearDown(self):
        self.proc.stdin.close()
        self.assertEqual(self.proc.wait(timeout=3), 0)
        self.proc.stdout.close()

    def exchange(self, raw):
        self.proc.stdin.write(raw.hex() + "\n")
        self.proc.stdin.flush()
        line = self.proc.stdout.readline().strip()
        return None if line == "ERR" else bytes.fromhex(line)

    def test_multiple_frames_tamper_replay_and_binary_body(self):
        first = None
        for i in range(1, 21):
            frame = flow_pb2.Frame(request_id=i)
            if i % 2:
                frame.hello.protocol_version = 1
            else:
                # Exercise a 512-byte binary firmware payload, embedded zeros,
                # multibyte values and nonzero target_board under the same MAC.
                frame.target_board = 0xFEDCBA9876543210
                frame.firmware_chunk.index = i
                frame.firmware_chunk.data = bytes(range(256)) * 2
            raw = self.host.seal(frame)
            damaged = bytearray(raw)
            damaged[-1] ^= 1
            self.assertIsNone(self.exchange(bytes(damaged)))
            self.assertIsNone(self.exchange(raw + b"\x08" + bytes([i])))
            answer = self.exchange(raw)
            self.assertIsNotNone(answer)
            reply = self.host.open(answer)
            reply.security = b""
            self.assertEqual(reply, frame)
            self.assertIsNone(self.exchange(raw))
            if first is None:
                first = raw
        self.assertIsNone(self.exchange(first))


if __name__ == "__main__":
    unittest.main()
