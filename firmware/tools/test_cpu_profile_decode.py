import struct
import unittest
from cpu_profile_decode import Decoder, SEQ_MASK


def rec(code, a, b, source=4, t=2000, boot=1):
    return struct.pack("<IHBBii", t, code, source, boot * 4 + 2, a, b)


def header(owner, sequence=1, t=2000):
    return rec(0xF070, sequence * 4 + owner, 2000000, (4, 5, 16)[owner], t)


def safety(sequence=1):
    return header(0, sequence) + rec(0xF071, 2000, 4000) + rec(0xF072, 4, 0)


def power():
    return header(1) + rec(0xF073, 2000, 0, 5) + rec(0xF074, 1000000, 600, 5)


def cpu(seq=1):
    return header(2, seq) + rec(0xF075, 20000, 1000000, 16)


class DecodeTests(unittest.TestCase):
    def test_valid_interleaved_sources(self):
        d = Decoder()
        d.feed(
            header(0)
            + header(1)
            + cpu()
            + rec(0xF073, 2000, 0, 5)
            + rec(0xF071, 2000, 4000)
            + rec(0xF074, 1000000, 600, 5)
            + rec(0xF072, 4, 0)
        )
        r = d.finish()
        self.assertTrue(r["complete"])
        self.assertEqual([99, 50], next(w for w in r["windows"] if w["owner"] == 2)["busy_percent"])
        self.assertEqual(6004, next(w for w in r["windows"] if w["owner"] == 0)["counts"]["loops"])

    def test_timeouts_are_rounds_but_not_safety_evaluations(self):
        d = Decoder()
        d.feed(header(0) + rec(0xF071, 2, 4) + rec(0xF072, 3, 1))
        counts = d.windows[0]["counts"]
        self.assertEqual(10, counts["loops"])
        self.assertEqual(9, counts["safety_round_calls"])
        self.assertEqual(counts["safety_round_calls"], counts["safety_evaluations"])

    def test_missing_header_not_invented(self):
        d = Decoder()
        d.feed(rec(0xF071, 2, 4))
        self.assertFalse(d.finish()["complete"])
        self.assertTrue(d.issues)

    def test_missing_payload_and_sequence_gap(self):
        d = Decoder()
        d.feed(header(0) + rec(0xF071, 2, 4) + safety(3))
        self.assertIn("window sequence gap or duplicate", [x["reason"] for x in d.issues])
        self.assertIn("unfinished previous window", [x["reason"] for x in d.issues])

    def test_old_payload_cannot_complete_lost_header(self):
        d = Decoder()
        d.feed(header(0) + rec(0xF071, 2, 4) + rec(0xF072, 3, 0, t=4000))
        self.assertFalse(d.windows)
        self.assertTrue(d.issues)

    def test_duplicate_payload_rejected(self):
        d = Decoder()
        d.feed(header(0) + rec(0xF071, 2, 4) * 2 + rec(0xF072, 0, 0))
        self.assertFalse(d.windows)
        self.assertTrue(d.issues)

    def test_bad_values_and_source(self):
        for data in (
            header(2) + rec(0xF075, 2000001, 0, 16),
            header(1) + rec(0xF073, 0, 0, 5) + rec(0xF074, 1, 1, 5),
            rec(0xF070, 4, 2000, 5),
        ):
            d = Decoder()
            d.feed(data)
            self.assertFalse(d.windows)
            self.assertTrue(d.issues)

    def test_initial_busy_is_explicit_warmup_only_once(self):
        d = Decoder()
        d.feed(header(2) + rec(0xF076, 0x0F02, 0, 16) + cpu(2) + safety() + power())
        r = d.finish()
        self.assertTrue(r["complete"])
        self.assertEqual(1, len(r["warmup"]))
        d.feed(header(2, 3) + rec(0xF076, 0x0F02, 0, 16))
        self.assertTrue(d.issues)

    def test_transport_loss_is_not_interpolated(self):
        d = Decoder()
        d.feed(safety() + power() + cpu())
        d.lost(1)
        self.assertFalse(d.finish()["complete"])

    def test_sequence_and_millisecond_wrap(self):
        d = Decoder()
        d.feed(safety(SEQ_MASK) + safety(0))
        self.assertFalse(d.issues)
        d = Decoder()
        d.feed(header(2, t=0xFFFFFFF0) + rec(0xF075, 0, 100, 16, t=4))
        self.assertEqual(1, len(d.windows))
        self.assertFalse(d.issues)

    def test_boot_change_and_truncated_stream(self):
        d = Decoder()
        d.feed(safety() + rec(0xF070, 8, 2000000, 4, 4000, 2))
        self.assertFalse(d.finish()["complete"])
        self.assertTrue(d.issues)

    def test_partial_record_rejected(self):
        with self.assertRaises(ValueError):
            Decoder().feed(b"x")


if __name__ == "__main__":
    unittest.main()
