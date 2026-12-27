import struct, unittest
from comm_phase_decode import decode, HEADER, COUNTS, WALL, RATE


def records(sequence=1, boot=3, rounds=209, samples=14):
    return [
        (5000, HEADER, 14, 2 | (boot << 2), sequence, 2000000),
        (5000, RATE, 14, 2 | (boot << 2), sequence, 16),
        (5000, COUNTS, 14, 2 | (boot << 2), rounds, samples),
    ] + [(5000, WALL, 14, 2 | (boot << 2), sequence * 8 + i, i + 1) for i in range(7)]


def run(rows, **kw):
    return decode(b"".join(struct.pack("<IHBBii", *r) for r in rows), expected_boot=3, **kw)


class Contract(unittest.TestCase):
    def test_complete(self):
        d = run(records())
        self.assertFalse(d["issues"])
        self.assertEqual(1, len(d["windows"]))
        self.assertEqual(7, len(d["windows"][0]["phases"]))

    def test_missing(self):
        self.assertTrue(run(records()[:-1])["issues"])

    def test_duplicate(self):
        self.assertTrue(run(records() + [records()[-1]])["issues"])

    def test_stride(self):
        r = records()
        r[1] = (*r[1][:-1], 32)
        self.assertTrue(run(r)["issues"])

    def test_counts(self):
        self.assertTrue(run(records(samples=13))["issues"])

    def test_boot(self):
        self.assertTrue(run(records(boot=4))["issues"])

    def test_negative_sum(self):
        r = records()
        r[-1] = (*r[-1][:-1], -1)
        self.assertTrue(run(r)["issues"])

    def test_disabled(self):
        self.assertTrue(run(records(), expected=False)["issues"])

    def test_foreign_records(self):
        self.assertFalse(run([(4000, 0xF081, 20, 14, 1, 1)] + records())["issues"])

    def test_sequence_gap(self):
        self.assertTrue(run(records() + records(sequence=3))["issues"])

    def test_before_anchor(self):
        self.assertFalse(run(records(), anchor_us=6000000)["windows"])


if __name__ == "__main__":
    unittest.main()
