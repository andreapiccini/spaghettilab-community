"""Record-contract checks for sampled CAN timing evidence."""

import struct
import unittest

from can_phase_decode import Decoder, HEADER, COUNTS, WALL, RATE, MASK


def record(code, a, b, boot=4):
    return struct.pack("<IHBBii", 4000, code, 12, boot * 4 + 2, a, b)


def window(sequence=1, group=1, stride=128, explicit=True, boot=4):
    rows = [record(HEADER, sequence * 2 + group, 2000000, boot)]
    if explicit:
        rows.append(record(RATE, sequence * 2 + group, stride, boot))
    rows.append(record(COUNTS, stride + 1, 2, boot))
    rows.extend(
        record(WALL, sequence * 16 + group * 8 + phase, 100 + phase, boot)
        for phase in range(3 if group == 0 else 6)
    )
    return rows


class EvidenceContract(unittest.TestCase):
    def decode(self, rows, groups=(1,)):
        decoder = Decoder(required_groups=groups)
        for row in rows:
            decoder.feed(row)
        return decoder.finish()

    def test_r1_without_rate_keeps_both_groups_and_stride32(self):
        result = self.decode(
            window(group=0, stride=32, explicit=False) + window(stride=32, explicit=False),
            groups=(0, 1),
        )
        self.assertTrue(result["complete"])
        self.assertEqual([32, 32], [w["stride"] for w in result["windows"]])

    def test_r2_explicit_rate_has_correlated_sample_mean(self):
        result = self.decode(window())
        self.assertTrue(result["complete"])
        value = result["windows"][0]
        self.assertEqual((129, 2, 128), (value["rounds"], value["samples"], value["stride"]))
        self.assertEqual(50, value["phases"][0]["mean_wall_us"])

    def test_missing_phase_is_not_filled_by_next_window(self):
        rows = window()
        del rows[-2]
        result = self.decode(rows + window(sequence=2))
        self.assertFalse(result["complete"])
        self.assertEqual([2], [w["sequence"] for w in result["windows"]])

    def test_missing_whole_window_is_detected(self):
        result = self.decode(window() + window(sequence=3))
        self.assertFalse(result["complete"])
        self.assertTrue(any("out-of-order" in i["reason"] for i in result["issues"]))

    def test_duplicate_phase_invalidates_evidence(self):
        rows = window()
        rows.insert(4, rows[3])
        self.assertFalse(self.decode(rows)["complete"])

    def test_counts_must_match_declared_stride(self):
        rows = window()
        rows[2] = record(COUNTS, 33, 2)
        self.assertFalse(self.decode(rows)["complete"])

    def test_rate_must_match_sequence_and_supported_stride(self):
        for tag, stride in [(5, 128), (3, 64)]:
            rows = window()
            rows[1] = record(RATE, tag, stride)
            self.assertFalse(self.decode(rows)["complete"])

    def test_boot_change_is_not_a_continuous_measurement(self):
        self.assertFalse(self.decode(window() + window(sequence=2, boot=5))["complete"])

    def test_transport_loss_is_not_erased_by_later_valid_windows(self):
        decoder = Decoder(required_groups=(1,))
        decoder.feed(b"".join(window()))
        decoder.lost(1)
        decoder.feed(b"".join(window(sequence=2)))
        self.assertFalse(decoder.finish()["complete"])

    def test_sequence_rollover_is_valid(self):
        self.assertTrue(self.decode(window(sequence=MASK) + window(sequence=0))["complete"])

    def test_overflow_payload_and_partial_record_are_rejected(self):
        rows = window()
        rows[-1] = record(WALL, 16 + 8 + 5, -1)
        self.assertFalse(self.decode(rows)["complete"])
        with self.assertRaises(ValueError):
            Decoder().feed(rows[0][:-1])


if __name__ == "__main__":
    unittest.main()
