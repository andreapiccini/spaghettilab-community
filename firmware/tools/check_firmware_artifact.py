#!/usr/bin/env python3
"""Bind an explicit simulated Flow transfer audit to a compiled ESP image.

This never selects a serial port or flashes a board. Validate the image format
with --validate-image while running with the SDK Python environment.
"""
import argparse
import datetime
import hashlib
import json
from pathlib import Path
import re
import subprocess
import sys


def digest(path):
    sha = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(65536), b""):
            sha.update(block)
    return sha.hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("runner", type=Path)
    parser.add_argument("image", type=Path)
    parser.add_argument("--output", type=Path)
    parser.add_argument(
        "--validate-image",
        action="store_true",
        help="require SDK esptool checksum and appended hash validation",
    )
    args = parser.parse_args()
    try:
        runner = args.runner.resolve(strict=True)
        image = args.image.resolve(strict=True)
        size = image.stat().st_size
        if not 24 <= size <= 1536 * 1024:
            raise ValueError("image must fit the existing 1536 KiB slot")
        expected = digest(image)
        validation = {"performed": False}
        if args.validate_image:
            info = subprocess.run(
                [sys.executable, "-m", "esptool", "--chip", "esp32s3", "image_info", str(image)],
                capture_output=True,
                text=True,
                timeout=30,
            )
            sys.stdout.write(info.stdout)
            sys.stderr.write(info.stderr)
            checksum = re.search(
                r"^Checksum:\s*[0-9a-f]{2} \(valid\)\s*$", info.stdout, re.MULTILINE | re.IGNORECASE
            )
            internal_hash = re.search(
                r"^Validation Hash:\s*[0-9a-f]{64} \(valid\)\s*$",
                info.stdout,
                re.MULTILINE | re.IGNORECASE,
            )
            if info.returncode or not checksum or not internal_hash:
                raise ValueError("SDK image checksum/appended hash validation failed")
            validation = {
                "performed": True,
                "tool": "esptool image_info",
                "checksum_valid": True,
                "appended_hash_valid": True,
                "stdout_sha256": hashlib.sha256(info.stdout.encode()).hexdigest(),
            }
        run = subprocess.run([str(runner), str(image)], capture_output=True, text=True, timeout=120)
        sys.stdout.write(run.stdout)
        sys.stderr.write(run.stderr)
        if run.returncode:
            raise ValueError(f"simulated transfer audit exited {run.returncode}")
        matches = re.findall(
            r"^ARTIFACT_TRANSFER_OK bytes=(\d+) chunks=(\d+) requests=(\d+) "
            r"readback_sha256=([0-9a-f]{64}) physical_boot=not_tested$",
            run.stdout,
            re.MULTILINE,
        )
        cases = re.findall(r"^(\d+) Tests 0 Failures 0 Ignored\s*$", run.stdout, re.MULTILINE)
        if len(matches) != 1 or len(cases) != 1 or int(cases[0]) != 3:
            raise ValueError("missing or ambiguous transfer/case evidence")
        stored_size, chunks, requests, stored_digest = matches[0]
        if (
            int(stored_size) != size
            or int(chunks) != (size + 511) // 512
            or int(requests) != int(chunks) + 3
            or stored_digest != expected
        ):
            raise ValueError("transfer counters or readback differ from input")
        if image.stat().st_size != size or digest(image) != expected:
            raise ValueError("input image changed during verification")
        report = {
            "generated_at_utc": datetime.datetime.now(datetime.timezone.utc).isoformat(),
            "image": str(image),
            "image_bytes": size,
            "image_sha256": expected,
            "sdk_image_validation": validation,
            "runner": str(runner),
            "runner_sha256": digest(runner),
            "chunks_512_max": int(chunks),
            "flow_requests": int(requests),
            "stored_readback_sha256": stored_digest,
            "cases_passed": 3,
            "cases": [
                "full_transfer_readback_trial_selection",
                "wrong_hardware_manifest_no_erase",
                "halfway_disconnect_preserves_original_boot",
            ],
            "transport": "actual Flow codec/handlers with SIM USB/storage",
            "physical_boot_proven": False,
            "new_version_executed": False,
        }
        if args.output:
            args.output.parent.mkdir(parents=True, exist_ok=True)
            args.output.write_text(json.dumps(report, indent=2) + "\n")
        print(json.dumps(report, indent=2))
        return 0
    except (OSError, ValueError, subprocess.TimeoutExpired) as exc:
        print(f"Firmware artifact audit failed: {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
