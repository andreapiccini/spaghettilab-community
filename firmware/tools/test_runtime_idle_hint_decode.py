"""Counter/provenance checks, not CPU simulation."""

import hashlib, json, struct, tempfile, unittest
from pathlib import Path
from runtime_idle_hint_decode import decode, read_records


def records(mode=1, start_ms=0, boot=5, reuse=1025, validations=4, notice=1, missing=False):
    rows = []
    for n in range(1, 30):
        fields = [
            (0xF08F, (mode, reuse if mode else 0)),
            (0xF090, (1024, 1)),
            (0xF091, (0, notice)),
            (0xF092, (0, 0)),
        ]
        if not missing:
            fields.append((0xF093, (validations if mode else 0, reuse if mode else 0)))
        rows.extend(
            struct.pack(
                "<IHBBii", (start_ms + n * 2000) & 0xFFFFFFFF, code, 20, (boot % 64 << 2) | 2, *args
            )
            for code, args in fields
        )
    return b"".join(rows)


class HintCounters(unittest.TestCase):
    def test_valid_hint_and_original(self):
        for mode in (0, 1):
            d = decode(records(mode), 0, 60000000, 5, mode)
            self.assertEqual(d["totals"]["events"], 28)
            self.assertEqual(d["totals"]["reuses"], 28700 if mode else 0)

    def test_boot_and_mode_must_match(self):
        for boot, mode in ((6, 1), (5, 0)):
            with self.assertRaises(AssertionError):
                decode(records(), 0, 60000000, boot, mode)

    def test_f093_is_mandatory(self):
        with self.assertRaises(AssertionError):
            decode(records(missing=True), 0, 60000000, 5, 1)

    def test_event_categories_cannot_disagree(self):
        with self.assertRaises(AssertionError):
            decode(records(notice=0), 0, 60000000, 5, 1)

    def test_negative_or_overcounted_validation_rejected(self):
        for count in (-1, 5000):
            with self.assertRaises(AssertionError):
                decode(records(validations=count), 0, 60000000, 5, 1)

    def test_timestamp_wrap_preserves_coverage(self):
        start = 0xFFFFFF00
        d = decode(records(start_ms=start), start * 1000, (start + 60000) * 1000, 5, 1)
        self.assertEqual(28, len(d["records"]))

    def test_partial_idle_is_not_empty_bench_qualification(self):
        data = records(reuse=500)
        with self.assertRaises(AssertionError):
            decode(data, 0, 60000000, 5, 1)
        self.assertLess(decode(data, 0, 60000000, 5, 1, False)["totals"]["extended_fraction"], 0.95)

    def test_lossless_archive_hash_checked(self):
        raw = records()
        obj = {"lines": [raw.hex()], "bytes": len(raw), "sha256": hashlib.sha256(raw).hexdigest()}
        with tempfile.TemporaryDirectory() as folder:
            p = Path(folder) / "records.json"
            p.write_text(json.dumps(obj))
            self.assertEqual(raw, read_records(p))
            obj["sha256"] = "0" * 64
            p.write_text(json.dumps(obj))
            with self.assertRaises(ValueError):
                read_records(p)


if __name__ == "__main__":
    unittest.main()
