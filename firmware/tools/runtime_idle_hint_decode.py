"""Decode Runtime idle-hint counters from original16-byte records, without hardware access."""

import struct


def decode(raw, start_us, end_us, boot, expected, require_idle=True):
    assert len(raw) % 16 == 0
    start = (start_us // 1000) & 0xFFFFFFFF
    end = (end_us // 1000) & 0xFFFFFFFF
    span = (end - start) & 0xFFFFFFFF
    groups = []
    pending = None
    other_info = 0
    for stamp, code, source, lb, a, b in struct.iter_unpack("<IHBBii", raw):
        delta = (stamp - start) & 0xFFFFFFFF
        if delta >= 0x80000000 or delta > span:
            continue
        if source == 10 and lb & 3 == 2:
            other_info += 1
        if code not in range(0xF08F, 0xF094):
            continue
        assert source == 20 and lb & 3 == 2 and lb >> 2 == boot % 64
        if code == 0xF08F:
            assert pending is None, "Incomplete hint group"
            assert a == expected and b >= 0 and (expected or b == 0)
            pending = {"time_ms": stamp, "mode": a, "extended_rounds": b, "next": 0xF090}
        elif pending is not None:
            assert code == pending["next"] and ((stamp - pending["time_ms"]) & 0xFFFFFFFF) <= 10
            assert a >= 0 and b >= 0, "Invalid counters"
            if code == 0xF090:
                pending.update(timeouts=a, events=b)
            if code == 0xF091:
                pending.update(timers=a, notices=b)
            if code == 0xF092:
                pending.update(owner_tagged=a, untagged=b)
            if code == 0xF093:
                pending.update(validations=a, reuses=b)
                n = pending["timeouts"] + pending["events"]
                assert n > 0
                assert pending["events"] == sum(
                    pending[k] for k in ("timers", "notices", "owner_tagged", "untagged")
                )
                assert (
                    pending["reuses"] == pending["extended_rounds"] <= n
                    and pending["validations"] <= n + 1
                )
                if not expected:
                    assert (
                        pending["validations"] == pending["reuses"] == 0
                    ), "Original branch executed idle work"
                del pending["next"]
                groups.append(pending)
                pending = None
                continue
            pending["next"] += 1
    groups = groups[1:]
    assert (
        len(groups) >= 24 and ((groups[-1]["time_ms"] - groups[0]["time_ms"]) & 0xFFFFFFFF) >= 50000
    )
    assert all(
        1900 <= ((v["time_ms"] - u["time_ms"]) & 0xFFFFFFFF) <= 4000
        for u, v in zip(groups, groups[1:])
    )
    totals = {
        k: sum(g[k] for g in groups)
        for k in (
            "extended_rounds",
            "timeouts",
            "events",
            "timers",
            "notices",
            "owner_tagged",
            "untagged",
            "validations",
            "reuses",
        )
    }
    n = totals["timeouts"] + totals["events"]
    totals["timeout_percent"] = 100 * totals["timeouts"] / n
    totals["validation_fraction"] = totals["validations"] / n
    totals["extended_fraction"] = totals["extended_rounds"] / n
    if expected and require_idle:
        assert totals["extended_fraction"] >= 0.95, "Hint did not cover the idle bench"
    return {
        "expected": expected,
        "records": groups,
        "other_bus_info_records": other_info,
        "totals": totals,
    }


def read_records(path):
    import json, hashlib

    data = path.read_bytes()
    if path.suffix == ".json":
        obj = json.loads(data)
        data = bytes.fromhex("".join(obj["lines"]))
        if len(data) != obj["bytes"] or hashlib.sha256(data).hexdigest() != obj["sha256"]:
            raise ValueError("record length/hash mismatch")
    return data


if __name__ == "__main__":
    import argparse, json, sys
    from pathlib import Path

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("records", type=Path, help="raw.bin or losslesshex evidence JSON")
    parser.add_argument("--start-us", type=int, required=True)
    parser.add_argument("--end-us", type=int, required=True)
    parser.add_argument("--boot", type=int, required=True)
    parser.add_argument("--mode", choices=("original", "hint"), required=True)
    parser.add_argument(
        "--allow-mixed",
        action="store_true",
        help="decode active workloads without requiring95percent idle extensions; never use for empty-bench qualification",
    )
    args = parser.parse_args()
    try:
        print(
            json.dumps(
                decode(
                    read_records(args.records),
                    args.start_us,
                    args.end_us,
                    args.boot,
                    int(args.mode == "hint"),
                    not args.allow_mixed,
                ),
                indent=2,
            )
        )
    except (AssertionError, ValueError, KeyError) as error:
        parser.exit(1, "Invalid Runtime hint records: " + str(error) + "\n")
