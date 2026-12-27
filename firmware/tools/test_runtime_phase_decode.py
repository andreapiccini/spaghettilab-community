import struct, unittest
from runtime_phase_decode import decode, HEADER, COUNTS, WALL, RATE, WAIT, WAKES


def records(sequence=1, boot=3, rounds=209, samples=14):
    return (
        [
            (5000, HEADER, 9, 2 | (boot << 2), sequence, 2000000),
            (5000, RATE, 9, 2 | (boot << 2), sequence, 16),
            (5000, COUNTS, 9, 2 | (boot << 2), rounds, samples),
        ]
        + [
            (5000, WAIT, 9, 2 | (boot << 2), sequence, samples * 1000),
            (5000, WAKES, 9, 2 | (boot << 2), sequence, 0),
        ]
        + [(5000, WALL, 9, 2 | (boot << 2), sequence * 16 + i, i + 1) for i in range(12)]
    )


def run(rows, **kw):
    return decode(b"".join(struct.pack("<IHBBii", *r) for r in rows), expected_boot=3, **kw)


class Contract(unittest.TestCase):
    def test_complete(self):
        d = run(records())
        self.assertFalse(d["issues"])
        self.assertEqual(1, len(d["windows"]))
        self.assertEqual(12, len(d["windows"][0]["phases"]))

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
        self.assertFalse(run([(4000, 0xF081, 20, 9, 1, 1)] + records())["issues"])

    def test_sequence_gap(self):
        self.assertTrue(run(records() + records(sequence=3))["issues"])

    def test_before_anchor(self):
        self.assertFalse(run(records(), anchor_us=6000000)["windows"])

    def test_bad_wakes(self):
        r = records()
        r[4] = (*r[4][:-1], 99)
        self.assertTrue(run(r)["issues"])

    def test_missing_wait(self):
        r = records()
        del r[3]
        self.assertTrue(run(r)["issues"])

    def test_order(self):
        r = records()
        r[1], r[2] = r[2], r[1]
        self.assertTrue(run(r)["issues"])


if __name__ == "__main__":
    unittest.main()
