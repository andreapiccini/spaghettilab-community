import sys
import unittest
from pathlib import Path
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))
from usb_echo import echo


class Port:
    def __init__(self):
        self.pending = bytearray()
        self.written = bytearray()
        self.zero = True

    def write(self, data):
        if self.zero:
            self.zero = False
            return 0
        n = min(13, len(data))
        self.pending += data[:n]
        self.written += data[:n]
        return n

    def read(self, n):
        n = min(7, n)
        out = self.pending[:n]
        del self.pending[:n]
        return out


class EchoTests(unittest.TestCase):
    def test_exact_ten_kib_partial_io(self):
        data = bytes(range(256)) * 40
        p = Port()
        self.assertEqual(echo(p, data), data)
        self.assertEqual(p.written, data)

    def test_corruption_rejected(self):
        p = Port()
        p.read = lambda n: b"X" * n
        with self.assertRaises(ValueError):
            echo(p, b"abc")

    def test_deadline_and_disconnect_are_terminal(self):
        p = Port()
        p.read = lambda n: b""
        with patch("usb_echo.time.monotonic", side_effect=range(100)):
            with self.assertRaises(TimeoutError):
                echo(p, b"abc", 3)
        p = Port()
        p.write = lambda data: (_ for _ in ()).throw(OSError("disconnect"))
        with self.assertRaises(OSError):
            echo(p, b"abc")

    def test_invalid_counts_and_timeouts(self):
        p = Port()
        p.write = lambda data: len(data) + 1
        with self.assertRaises(OSError):
            echo(p, b"abc")
        for timeout in [0, -1, float("nan"), float("inf")]:
            with self.assertRaises(ValueError):
                echo(Port(), b"abc", timeout)


if __name__ == "__main__":
    unittest.main()
