"""Regression cases from the interrupted 18 December PC observer."""

import unittest
from diagnostic_reset_fence import DiagnosticRestart, ResetFence

RANGES = ((0x403C8700, 0x403C9424), (0x403CB700, 0x403CE648))
NORMAL_PCS = (0x42001000, 0x40375000)
INITIAL = b"Info : [esp32s3.cpu0] Core was reset.\nInfo : accepting tcl connection\n"


class ResetFenceTests(unittest.TestCase):
    def test_attachment_reset_is_outside_observation_window(self):
        ResetFence(INITIAL, RANGES).check(INITIAL + b"Target halted\n", NORMAL_PCS)

    def test_actual_late_reset_rejects_stale_tcb_window(self):
        log = INITIAL + b"Info : [esp32s3.cpu1] Core was reset.\n"
        with self.assertRaises(DiagnosticRestart):
            ResetFence(INITIAL, RANGES).check(log, NORMAL_PCS)

    def test_debug_controller_reset_also_invalidates_window(self):
        with self.assertRaises(DiagnosticRestart):
            ResetFence(INITIAL, RANGES).check(
                INITIAL + b"Debug controller was reset.\n", NORMAL_PCS
            )

    def test_reset_cause_only_message_invalidates_window(self):
        with self.assertRaises(DiagnosticRestart):
            ResetFence(INITIAL, RANGES).check(INITIAL + b"Reset cause (12)\n", NORMAL_PCS)

    def test_actual_bootloader_pc_rejected_even_without_reset_log(self):
        with self.assertRaises(DiagnosticRestart):
            ResetFence(INITIAL, RANGES).check(INITIAL, (0x403CD9B6, NORMAL_PCS[1]))

    def test_bootloader_pc_on_other_core_is_also_rejected(self):
        with self.assertRaises(DiagnosticRestart):
            ResetFence(INITIAL, RANGES).check(INITIAL, (NORMAL_PCS[0], 0x403C8700))

    def test_truncated_or_replaced_log_cannot_hide_reset(self):
        for log in (INITIAL[:-1], b"new log\n"):
            with self.subTest(log=log), self.assertRaises(DiagnosticRestart):
                ResetFence(INITIAL, RANGES).check(log, NORMAL_PCS)

    def test_invalid_or_incomplete_pcs_rejected(self):
        for pcs in ((), (1,), (1, 2, 3), (False, 1), (-1, 1), (0x100000000, 1)):
            with self.subTest(pcs=pcs), self.assertRaises(ValueError):
                ResetFence(INITIAL, RANGES).check(INITIAL, pcs)

    def test_partial_reset_message_cannot_be_accepted(self):
        with self.assertRaises(DiagnosticRestart):
            ResetFence(INITIAL, RANGES).check(INITIAL + b"Core was re", NORMAL_PCS)

    def test_cannot_arm_with_missing_or_partial_log(self):
        for log in (b"", b"Core was re"):
            with self.subTest(log=log), self.assertRaises(ValueError):
                ResetFence(log, RANGES)

    def test_invalid_ranges_rejected(self):
        for ranges in ((), ((4, 4),), ((-1, 2),), ((0, 0x100000001),)):
            with self.subTest(ranges=ranges), self.assertRaises(ValueError):
                ResetFence(INITIAL, ranges)

    def test_both_halves_of_boundary_are_explicit(self):
        fence = ResetFence(INITIAL, ((10, 20),))
        fence.check(INITIAL, (9, 20))
        with self.assertRaises(DiagnosticRestart):
            fence.check(INITIAL, (10, 19))


if __name__ == "__main__":
    unittest.main()
