#!/usr/bin/env python3
"""Decode only the aggregate row_lock witness read in Idle; no device access."""
import argparse
import json

MASK = (1 << 32) - 1
ROLES = {1: "Safety", 2: "Runtime", 3: "Comm", 4: "CAN", 5: "System", 6: "Services"}


def elapsed(end, begin):
    value = (end - begin) & MASK
    if value >= 1 << 31:
        raise ValueError("incoherent or ambiguous low32 timestamp interval")
    return value


def analyze(record):
    row = record["row_lock"]
    if row["version"] != 1:
        raise ValueError("unsupported row-lock trace version")
    sample = row["worst"]
    flags = sample["flags"]
    out = {
        "present": bool(sample["wait_id"] and flags & 1),
        "invalid": row["invalid"],
        "canceled": row["canceled"],
        "scope": "instrumented wall time; not exclusive CPU or OFF performance",
    }
    if not out["present"]:
        return out
    out.update(
        wait_id=sample["wait_id"],
        program_epoch=sample["program_epoch"],
        retired=sample["program_epoch"] != row["current_epoch"],
    )
    other = record.get("critical_window", {}).get("worst", {})
    out["same_as_global_worst"] = sample["wait_id"] == other.get("id") and sample[
        "program_epoch"
    ] == other.get("program_epoch")
    if flags & 16:
        raise ValueError("witness explicitly marks invalid timing")
    out["deadline_to_resume_us"] = elapsed(sample["resume_us"], sample["deadline_us"])
    out["ready_to_resume_us"] = elapsed(sample["resume_us"], sample["ready_us"])
    total = elapsed(sample["wait_end_us"], sample["wait_begin_us"])
    out["acquire_wall_us"] = total
    # A release observation is made before the actual Give/unlock. The gap
    # therefore includes Give, preemption, scheduling and diagnostic overhead.
    matched = (flags & 14) == 6
    out["holder_release_matched"] = matched
    if matched:
        held = elapsed(sample["holder_release_us"], sample["wait_begin_us"])
        gap = elapsed(sample["wait_end_us"], sample["holder_release_us"])
        elapsed(sample["wait_begin_us"], sample["holder_begin_us"])
        if held + gap != total:
            raise ValueError("release does not belong to this acquisition interval")
        meta = sample["holder_meta"]
        core = (meta >> 8) & 255
        out.update(
            holder=ROLES.get(meta & 255, "unknown"),
            holder_core=core if core in (0, 1) else None,
            holder_pc=hex(sample["holder_pc"]),
            holder_overlap_before_give_us=held,
            before_give_to_acquired_us=gap,
        )
    else:
        out["holder"] = "unattributed"
    out["waiter_pc"] = hex(sample["waiter_pc"])
    return out


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("readout", help="aggregate JSON from the guarded Idle probe")
    args = parser.parse_args()
    with open(args.readout) as source:
        print(json.dumps(analyze(json.load(source)), indent=2))
