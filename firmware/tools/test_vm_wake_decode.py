import struct, unittest
from vm_wake_decode import decode, CODES


def packet(seq=1, due=1000, t=(900, 950, 980, 990, 1100, 1200), meta=0, stamp=5000):
    values = [((seq << 15) | meta, due), *zip(t[::2], t[1::2])]
    return [(stamp, c, 20, 2 | (3 << 2), a, b) for c, (a, b) in zip(CODES, values)]


def run(rows, **kw):
    raw = b"".join(struct.pack("<IHBBII", *r) for r in rows)
    return decode(raw, expected_boot=3, **kw)


class Contract(unittest.TestCase):
    def test_complete(self):
        d = run(packet())
        self.assertFalse(d["issues"])
        w = d["windows"][0]
        self.assertEqual(100, w["before_vm_lateness_us"])
        self.assertEqual("scheduler_before_turn", w["deadline_interval"])

    def test_wrap(self):
        d = run(packet(due=0xFFFFFFF0, t=(0xFFFFFFE0, 0xFFFFFFE8, 0xFFFFFFF0, 0xFFFFFFF5, 4, 50)))
        self.assertFalse(d["issues"])
        self.assertEqual(20, d["windows"][0]["before_vm_lateness_us"])

    def test_missing(self):
        self.assertTrue(run(packet()[:-1])["issues"])

    def test_reorder(self):
        p = packet()
        p[1], p[2] = p[2], p[1]
        self.assertTrue(run(p)["issues"])

    def test_sequence_loss(self):
        self.assertTrue(run(packet() + packet(seq=3))["issues"])

    def test_sequence_wrap(self):
        self.assertFalse(run(packet(seq=0x1FFFF) + packet(seq=0))["issues"])

    def test_disabled(self):
        self.assertTrue(run(packet(), expected=False)["issues"])

    def test_transport_loss(self):
        self.assertTrue(run(packet(), lost=1)["issues"])

    def test_epoch_missing_marker(self):
        d = run(packet(meta=(1 << 14) | 3))
        self.assertFalse(d["issues"])
        self.assertFalse(d["windows"][0]["valid"])
        self.assertTrue(d["windows"][0]["missing_observations"])

    def test_boot(self):
        p = packet()
        p[0] = (*p[0][:3], 2 | (4 << 2), *p[0][4:])
        self.assertTrue(run(p)["issues"])

    def test_old(self):
        self.assertFalse(run(packet(), anchor_us=6000000)["windows"])

    def test_time_reversal(self):
        self.assertTrue(run(packet(t=(900, 800, 980, 990, 1100, 1200)))["issues"])


if __name__ == "__main__":
    unittest.main()
