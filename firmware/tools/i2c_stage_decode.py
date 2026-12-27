#!/usr/bin/env python3
"""Decode private post-window I2C metadata; never connects to a board."""
import argparse
import json
from pathlib import Path


def decode(record):
    words = record["stage_words"]
    layouts = {28: 6, 40: 9, 48: 11, 56: 13}
    width = layouts[len(words)]
    result = {
        "scope": "Observed snapshots, not distributions or window failure rates",
        "retry_cumulative": record.get("retry_words"),
        "calls": {},
    }
    for i, name in enumerate(("live_first", "live_second", "fault_first", "fault_second")):
        row = words[i * width : (i + 1) * width]
        begin, wait, notified, resumed, end, packed = row[:6]
        elapsed = lambda a, b: (b - a) & 0xFFFFFFFF
        call = {
            "wall_us": elapsed(begin, end),
            "sdk_status": packed & 0xFFFF,
            "flags": packed >> 16,
        }
        if call["flags"] == 3:
            call.update(
                before_wait_us=elapsed(begin, wait),
                wait_to_notification_us=elapsed(wait, notified),
                notification_to_resume_us=elapsed(notified, resumed),
                after_resume_us=elapsed(resumed, end),
            )
        if width >= 9:
            call.update(interrupted_task=row[6], scheduler_state=row[7], original_woken=row[8])
        if width >= 11:
            call.update(
                off_cpu_us=row[9],
                off_cpu_intervals=row[10],
                running_including_isr_us=call["wall_us"] - row[9],
            )
        if width >= 13:
            call.update(max_off_cpu_us=row[11], first_selected_task_in_max_interval=row[12])
        result["calls"][name] = call
    (
        result["pairs_cumulative"],
        result["faults_cumulative"],
        result["sdk_status_before_span"],
        result["fault_span_us"],
    ) = words[-4:]
    result["task_metadata_after_window"] = record.get("interrupted_tasks", [])
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("record", type=Path)
    args = parser.parse_args()
    print(json.dumps(decode(json.loads(args.record.read_text())), indent=2))


if __name__ == "__main__":
    main()
