#!/usr/bin/env python3
"""Decode an aggregate publish trace joined to its exact critical wait window."""
import argparse
import json
from pathlib import Path

PHASES = (
    "validation",
    "lock_wait",
    "locked_body",
    "callbacks_post_unlock",
    "remote_hooks",
    "wake_overflow",
    "service_return",
    "reserved",
)


def decode(readout):
    trace = readout["publish_cost"]
    window = readout["critical_window"]
    sample = trace["worst"]
    selected = window["worst"]
    uint = lambda x: type(x) is int and 0 <= x <= 0xFFFFFFFF
    for k in ("version", "current_epoch", "invalid", "canceled"):
        if not uint(trace[k]):
            raise ValueError("invalid publish header: " + k)
    for k in ("version", "current_epoch"):
        if not uint(window[k]):
            raise ValueError("invalid critical header")
    for k in (
        "id",
        "program_epoch",
        "deadline_us",
        "resume_us",
        "flags",
        "syscall_pre_us",
        "syscall_post_us",
    ):
        if not uint(selected[k]):
            raise ValueError("invalid critical sample")
    if trace["version"] != 1 or window["version"] != 1:
        raise ValueError("unsupported trace version")
    if trace["current_epoch"] != window["current_epoch"]:
        raise ValueError("inconsistent current epoch")
    for k, v in sample.items():
        if k == "phase_us":
            if len(v) != 8 or any(type(x) is not int or not 0 <= x <= 65535 for x in v):
                raise ValueError("invalid phase bins")
        elif not uint(v):
            raise ValueError("invalid uint32: " + k)
    if not selected["id"] or selected["flags"] & 3 != 3:
        raise ValueError("no completed critical window")
    if sample["wait_id"] != selected["id"] or sample["program_epoch"] != selected["program_epoch"]:
        raise ValueError("publish belongs to another wait or program")
    flags = sample["flags"]
    if flags & ~15:
        raise ValueError("unknown publish flags")
    result = dict(
        scope="Wall times nested within the same syscall and critical window; never add to those totals",
        image_sha256=readout.get("image_sha256"),
        wait_id=sample["wait_id"],
        program_epoch=sample["program_epoch"],
        retired_for_current_program=sample["program_epoch"] != trace["current_epoch"],
        invalid=trace["invalid"],
        canceled=trace["canceled"],
        flags=flags,
        present=bool(flags & 1),
    )
    if not flags & 1:
        if (
            flags
            or any(sample[k] for k in ("context_meta", "vm_pc", "begin_us", "end_us"))
            or any(sample["phase_us"])
        ):
            raise ValueError("inconsistent absent publish")
        return result
    delta = lambda end, begin: (end - begin) & 0xFFFFFFFF
    total = delta(selected["resume_us"], selected["deadline_us"])
    begin = delta(sample["begin_us"], selected["deadline_us"])
    end = delta(sample["end_us"], selected["deadline_us"])
    if total >= 0x80000000 or not 0 <= begin < end <= total:
        raise ValueError("publish outside selected window")
    duration = end - begin
    limited = bool(flags & 12)
    phases = sum(sample["phase_us"])
    if not limited and (
        phases != duration
        or sample["phase_us"][7]
        or duration > selected["syscall_pre_us"] + selected["syscall_post_us"]
    ):
        raise ValueError("incomplete or overlapping attribution")
    pt = (sample["context_meta"] >> 16) - 1
    service = sample["context_meta"] & 65535
    if not 0 <= pt < 32 or service != 0x400:
        raise ValueError("unexpected syscall identity")
    result.update(
        pt=pt,
        service="publish",
        service_id=service,
        pc=sample["vm_pc"],
        begin_us=sample["begin_us"],
        end_us=sample["end_us"],
        duration_us=duration,
        nested_bus_publish=bool(flags & 2),
        limited=limited,
        phases_us=dict(zip(PHASES, sample["phase_us"])),
    )
    return result


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("readout", type=Path)
    p.add_argument("--output", type=Path)
    args = p.parse_args()
    result = json.dumps(decode(json.loads(args.readout.read_text())), indent=2) + "\n"
    if args.output:
        args.output.write_text(result)
    else:
        print(result, end="")


if __name__ == "__main__":
    main()
