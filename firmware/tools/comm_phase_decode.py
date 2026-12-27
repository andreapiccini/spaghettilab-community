"""Strict seven-block Comm elapsed-time decoder; includes waits/IRQ, not CPU."""

import struct

HEADER, COUNTS, WALL, RATE = 0xF083, 0xF084, 0xF085, 0xF086
CODES = {HEADER, COUNTS, WALL, RATE}
PHASES = (
    "usb_dispatch",
    "safety_rows",
    "program_mode_firmware",
    "can_comm",
    "topology_status",
    "settings",
    "flow_round",
)


def decode(raw, anchor_us=0, end_us=None, expected_boot=None, expected=True):
    if len(raw) % 16:
        raise ValueError("incomplete16-byte record")
    anchor = (anchor_us // 1000) & 0xFFFFFFFF
    end = None if end_us is None else ((end_us // 1000 - anchor) & 0xFFFFFFFF)
    active = None
    seen = False
    windows = []
    issues = []
    orphans = 0
    count = 0
    other = 0
    previous = None

    def issue(reason):
        issues.append({"record": index, "reason": reason})

    def finish():
        nonlocal active, previous
        if active is None:
            return
        if active.get("outside"):
            active = None
            return
        if (
            active.get("rate") != 16
            or active.get("rounds", 0) <= 0
            or active.get("samples", 0) <= 0
            or len(active["walls"]) != 7
        ):
            issue("incomplete window")
        else:
            n = active["rounds"]
            samples = active["samples"]
            if n % 16 != 1 or samples != (n + 15) // 16:
                issue("sampling counts inconsistent")
            elif active["elapsed_us"] <= 0:
                issue("invalid elapsed")
            else:
                if previous is not None and (active["sequence"] - previous) & 0x07FFFFFF != 1:
                    issue("sequence discontinuity")
                previous = active["sequence"]
                if active["delta_ms"] * 1000 >= active["elapsed_us"]:
                    windows.append(
                        {
                            **{
                                k: v
                                for k, v in active.items()
                                if k not in ("walls", "delta_ms", "rate")
                            },
                            "stride": 16,
                            "phases": [
                                {
                                    "name": name,
                                    "sampled_wall_us": active["walls"][i],
                                    "mean_wall_us": active["walls"][i] / samples,
                                }
                                for i, name in enumerate(PHASES)
                            ],
                            "rounds_per_second": n * 1e6 / active["elapsed_us"],
                        }
                    )
        active = None

    for index, (stamp, code, source, lb, a, b) in enumerate(struct.iter_unpack("<IHBBii", raw), 1):
        delta = (stamp - anchor) & 0xFFFFFFFF
        in_time = delta < 0x80000000 and (end is None or delta <= end)
        if source == 14 and lb & 3 == 2 and code not in CODES and in_time:
            other += 1
        if code not in CODES:
            continue
        if not in_time and code == HEADER:
            finish()
            active = {"outside": True}
            continue
        if active is not None and active.get("outside") and code != HEADER:
            continue
        if not in_time and code != HEADER and active is None:
            continue
        if in_time:
            count += 1
        if (
            source != 14
            or lb & 3 != 2
            or (expected_boot is not None and lb >> 2 != expected_boot % 64)
        ):
            issue("source level or boot mismatch")
        if code == HEADER:
            finish()
            seen = True
            if a < 0 or a > 0x07FFFFFF or b <= 0:
                issue("invalid header")
                active = None
                continue
            active = {
                "sequence": a,
                "time_ms": stamp,
                "elapsed_us": b,
                "boot": lb >> 2,
                "delta_ms": delta,
                "walls": {},
            }
        elif active is None:
            if seen:
                issue("orphan record")
            else:
                orphans += 1
        elif code == RATE:
            if a != active["sequence"] or b != 16 or "rate" in active:
                issue("invalid or duplicate rate")
            active["rate"] = b
        elif code == COUNTS:
            if "rounds" in active or a < 0 or b < 0:
                issue("invalid or duplicate counts")
            active["rounds"] = a
            active["samples"] = b
        else:
            phase = a & 7
            sequence = a >> 3
            if (
                a < 0
                or sequence != active["sequence"]
                or phase >= 7
                or phase in active["walls"]
                or b < 0
            ):
                issue("invalid or duplicate phase")
            else:
                active["walls"][phase] = b
    index = len(raw) // 16
    finish()
    if not expected and count:
        issues.append({"record": index, "reason": "records while gate disabled"})
    return {
        "scope": "sampled elapsed including waits/IRQ, never pureCPU",
        "windows": windows,
        "issues": issues,
        "active_record_count": count,
        "warmup_orphans": orphans,
        "other_settings_info_records": other,
    }
