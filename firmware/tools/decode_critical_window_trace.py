#!/usr/bin/env python3
"""Decode version1 aggregate window records. No device access or RAM dumps."""
import argparse
import json
from pathlib import Path
import re

PHASES = [
    "queue_wait",
    "completion_irq",
    "device_registry",
    "debug",
    "scheduler",
    "phase5",
    "io_access",
    "meter",
    "generator",
    "row_manager",
    "program_manager",
    "end_round_idle_validation",
    "runtime_prologue",
    "deadline_checkpoint",
]


def decode(readout, services):
    header = readout["critical_window"]
    sample = header["worst"]
    for key in ("version", "current_epoch", "invalid", "canceled"):
        if type(header[key]) is not int or not 0 <= header[key] <= 0xFFFFFFFF:
            raise ValueError("invalid header field: " + key)
    if header["version"] != 1:
        raise ValueError("unsupported critical-window version")
    for key, value in sample.items():
        if key == "phase_us":
            if len(value) != 14 or any(type(x) is not int or not 0 <= x <= 65535 for x in value):
                raise ValueError("invalid phase bins")
        elif type(value) is not int or not 0 <= value <= 0xFFFFFFFF:
            raise ValueError("invalid uint32: " + key)
    if not sample["id"] or sample["flags"] & ~31 or sample["flags"] & 3 != 3:
        raise ValueError("missing/incomplete window")
    delta = lambda end, begin: (end - begin) & 0xFFFFFFFF
    total = delta(sample["resume_us"], sample["deadline_us"])
    pre = delta(sample["ready_us"], sample["deadline_us"])
    post = delta(sample["resume_us"], sample["ready_us"])
    if total >= 0x80000000 or pre + post != total:
        raise ValueError("invalid window boundaries")
    phase_total = sum(sample["phase_us"])
    limited = bool(sample["flags"] & 24)
    if not limited and (
        phase_total > total
        or sample["other_vm_us"] > total
        or sample["syscall_pre_us"] > pre
        or sample["syscall_post_us"] > post
        or sample["fragment_max_us"] > sample["other_vm_us"]
    ):
        raise ValueError("overlapping or inconsistent attribution")
    result = dict(
        scope="Diagnostic wall time; phases CONTAIN fragments/syscalls: never add nested groups",
        wait_id=sample["id"],
        program_epoch=sample["program_epoch"],
        retired_for_current_program=sample["program_epoch"] != header["current_epoch"],
        flags=sample["flags"],
        limited=limited,
        observed_total_us=total,
        deadline_to_ready_us=pre,
        ready_to_resume_us=post,
        phases_us=dict(zip(PHASES, sample["phase_us"])),
        phase_unattributed_us=None if limited else total - phase_total,
        other_vm_us=sample["other_vm_us"],
        outside_other_vm_us=None if limited else total - sample["other_vm_us"],
        syscall_pre_ready_us=sample["syscall_pre_us"],
        syscall_post_ready_us=sample["syscall_post_us"],
        fragments=sample["counts"] & 65535,
        syscalls=sample["counts"] >> 16,
        armed=bool(sample["flags"] & 4),
        invalid=header["invalid"],
        canceled=header["canceled"],
        image_sha256=readout.get("image_sha256"),
    )
    if sample["fragment_max_us"]:
        if not 1 <= sample["fragment_pt"] < 32:
            raise ValueError("invalid other-context identity")
        result["largest_other_fragment"] = dict(
            pt=sample["fragment_pt"],
            us=sample["fragment_max_us"],
            begin=sample["fragment_begin_us"],
            end=(sample["fragment_begin_us"] + sample["fragment_max_us"]) & 0xFFFFFFFF,
        )
    if sample["syscall_max_us"]:
        pt = (sample["syscall_meta"] >> 16) - 1
        service = sample["syscall_meta"] & 65535
        if (
            not 0 <= pt < 32
            or delta(sample["syscall_end_us"], sample["syscall_begin_us"])
            != sample["syscall_max_us"]
        ):
            raise ValueError("invalid syscall interval/identity")
        names = {
            int(a, 0): b
            for a, b in re.findall(r"id:\s*(0x[0-9A-Fa-f]+|[0-9]+),\s*name:\s*(\w+)", services)
        }
        result["largest_syscall"] = dict(
            pt=pt,
            service_id=service,
            service_name=names.get(service, "unknown"),
            pc=sample["syscall_pc"],
            us=sample["syscall_max_us"],
            begin=sample["syscall_begin_us"],
            end=sample["syscall_end_us"],
        )
    return result


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("readout", type=Path)
    p.add_argument(
        "--services",
        type=Path,
        default=Path(__file__).resolve().parents[1] / "definitions/services.yaml",
    )
    p.add_argument("--output", type=Path)
    args = p.parse_args()
    text = (
        json.dumps(
            decode(json.loads(args.readout.read_text()), args.services.read_text()), indent=2
        )
        + "\n"
    )
    if args.output:
        args.output.write_text(text)
    else:
        print(text, end="")


if __name__ == "__main__":
    main()
