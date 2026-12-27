#!/usr/bin/env python3
"""Tests of gen_definitions.py on broken YAML files. Backlog: FND-02.

Each case copies definitions/ to a temporary folder, applies one change and
checks that the generator stops with the expected message.
Run: python3 -m unittest tools/gen/test_gen.py
"""
import re
import yaml
import contextlib
import io
import pathlib
import shutil
import sys
import tempfile
import unittest
from unittest import mock
from concurrent.futures import ThreadPoolExecutor
import threading
import types

HERE = pathlib.Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(HERE))
import gen_definitions  # noqa: E402


class GeneratorCases(unittest.TestCase):
    def run_case(self, filename, old, new, lock_lines=None):
        with tempfile.TemporaryDirectory() as tmp:
            defs = pathlib.Path(tmp) / "definitions"
            shutil.copytree(ROOT / "definitions", defs)
            path = defs / filename
            text = path.read_text()
            self.assertIn(old, text)
            path.write_text(text.replace(old, new, 1))
            if lock_lines is not None:
                (defs / "published.lock").write_text("\n".join(lock_lines) + "\n")
            out = io.StringIO()
            with contextlib.redirect_stdout(out):
                rc = gen_definitions.main(
                    ["--defs", str(defs), "--out", str(pathlib.Path(tmp) / "gen"), "--no-nanopb"]
                )
            return rc, out.getvalue()

    def test_valid_definitions(self):
        rc, out = self.run_case("errors.yaml", "ROW_UNKNOWN", "ROW_UNKNOWN")
        self.assertEqual(rc, 0, out)

    def test_every_catalogue_entry_matches_generated_name_code_and_severity(self):
        # FND-02 requires every entry, not only representative lookups/count.
        catalogue = yaml.safe_load((ROOT / "definitions/errors.yaml").read_text())["errors"]
        severity = {"info": 0, "error": 1, "fault": 2}
        expected = {int(e["code"]): (e["name"], severity[e["severity"]]) for e in catalogue}
        self.assertEqual(len(expected), len(catalogue))
        with tempfile.TemporaryDirectory() as tmp:
            out = pathlib.Path(tmp)
            with contextlib.redirect_stdout(io.StringIO()):
                self.assertEqual(0, gen_definitions.main(["--out", str(out), "--no-nanopb"]))
            c = (out / "error_codes.c").read_text()
            rows = re.findall(r'\{0x([0-9A-Fa-f]+), "([A-Z0-9_]+)", ([0-2])\}', c)
            actual = {int(code, 16): (name, int(level)) for code, name, level in rows}
            self.assertEqual(len(catalogue), len(rows))
            self.assertEqual(expected, actual)
            header = (out / "include/error_codes.h").read_text()
            macros = {
                name: int(code, 16)
                for name, code in re.findall(
                    r"#define ([A-Z0-9_]+) \(\(ErrorCode\)0x([0-9A-Fa-f]+)\)", header
                )
            }
            for code, (name, _) in expected.items():
                self.assertEqual(code, macros[name])

    def test_bad_palette_default_is_rejected(self):
        for invalid in ("BAD", "X" * 42, "AA" * 20):
            rc, out = self.run_case(
                "system.yaml", "202020FF00000000FF00FF00FFFF00FF00FFFF8000", invalid
            )
            self.assertEqual(rc, 1)
            self.assertIn("invalid default_bytes", out)

    def test_duplicate_error_code(self):
        rc, out = self.run_case("errors.yaml", "code: 0x0102", "code: 0x0101")
        self.assertEqual(rc, 1)
        self.assertIn("ROW_UNKNOWN", out)
        self.assertIn("ROW_FORBIDDEN", out)
        self.assertIn("errors.yaml:", out)

    def test_published_service_changed(self):
        rc, out = self.run_case(
            "services.yaml", "id: 0x0200, name: bus_transfer", "id: 0x0205, name: bus_transfer"
        )
        self.assertEqual(rc, 1)
        self.assertIn("compatibility", out)
        self.assertIn("bus_transfer", out)

    def test_default_outside_range(self):
        rc, out = self.run_case("system.yaml", "default: 300", "default: 3000")
        self.assertEqual(rc, 1)
        self.assertIn("user_current_limit_ma", out)

    def test_invalid_yaml(self):
        rc, out = self.run_case("decisions.yaml", "decisions:", "decisions: [")
        self.assertEqual(rc, 1)
        self.assertIn("decisions.yaml:", out)

    def test_invalid_firmware_hardware_identity(self):
        rc, out = self.run_case(
            "decisions.yaml", "hardware: backbone", "hardware: invalid hardware"
        )
        self.assertEqual(rc, 1)
        self.assertIn("hardware must be", out)

    def test_decision_constant_cites_id(self):
        with tempfile.TemporaryDirectory() as tmp:
            out = pathlib.Path(tmp)
            with contextlib.redirect_stdout(io.StringIO()):
                rc = gen_definitions.main(["--out", str(out), "--no-nanopb"])
            self.assertEqual(rc, 0)
            self.assertIn(
                '#define FIRMWARE_HARDWARE "backbone"',
                (out / "include" / "decisions.h").read_text(),
            )
            self.assertIn(
                "#define D15_BUS_TIMEOUT_MS 100", (out / "include" / "decisions.h").read_text()
            )


class ParallelGeneration(unittest.TestCase):
    def test_nanopb_invocations_have_isolated_temporary_files(self):
        """PRG-02/FND-02: force simultaneous output publication."""
        barrier = threading.Barrier(2)

        def fake_generator(cmd, **kwargs):
            target = pathlib.Path(cmd[cmd.index("-D") + 1])
            (target / "flow.pb.h").write_text("header\n")
            (target / "flow.pb.c").write_text("source\n")
            barrier.wait(timeout=5)
            return types.SimpleNamespace(returncode=0, stderr="")

        with tempfile.TemporaryDirectory() as name:
            out = pathlib.Path(name)
            (out / "include").mkdir()
            with (
                mock.patch.object(gen_definitions.shutil, "which", return_value="generator"),
                mock.patch.object(gen_definitions.subprocess, "run", side_effect=fake_generator),
            ):
                with ThreadPoolExecutor(max_workers=2) as pool:
                    list(
                        pool.map(
                            lambda _: gen_definitions.run_nanopb(ROOT / "definitions", out),
                            range(2),
                        )
                    )
            self.assertEqual((out / "include" / "flow.pb.h").read_text(), "header\n")
            self.assertEqual((out / "flow.pb.c").read_text(), "source\n")
            self.assertFalse(list(out.glob("nanopb_*")))


if __name__ == "__main__":
    unittest.main()
