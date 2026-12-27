#!/usr/bin/env python3
"""Decode only DEC-CAN-DIAG-20261219 physical 16-byte diagnostic records.

No device I/O; no interpolation of missing records or unobserved bus traffic.
Counters are cumulative modulo2^32, not a count of application transfers.
"""
import argparse
import json
from pathlib import Path
import struct

FLAGS = ("arbitration_lost", "bit_error", "form_error", "stuff_error", "missing_ack")


class Decoder:
    def __init__(self):
        self.snapshots = []
        self.issues = []
        self.active = None

    def feed(self, raw):
        if len(raw) % 16:
            raise ValueError("incomplete 16-byte record")
        for at, code, source, level, a, b in struct.iter_unpack("<IHBBii", raw):
            if not 0xF079 <= code <= 0xF07C:
                continue
            boot = level >> 2
            if source != 16:
                self.issues.append("unexpected CAN profile source")
                self.active = None
                continue
            if code == 0xF079:
                if self.active:
                    self.issues.append("incomplete CAN snapshot before next status")
                self.active = None
                if a < 0:
                    if a != -1:
                        self.issues.append("invalid negative CAN status")
                    self.snapshots.append(dict(time_ms=at, boot=boot, error=b))
                    continue
                if a not in (0, 1, 2):
                    self.issues.append("invalid controller state")
                    continue
                self.active = dict(
                    time_ms=at,
                    boot=boot,
                    state=("active", "passive", "bus_off")[a],
                    tx_errors=b & 65535,
                    rx_errors=(b & 0xFFFFFFFF) >> 16,
                    _next=0xF07A,
                )
                continue
            s = self.active
            if (
                not s
                or code != s["_next"]
                or boot != s["boot"]
                or (at - s["time_ms"]) & 0xFFFFFFFF > 1000
            ):
                self.issues.append("missing, unordered or discontinuous CAN profile")
                self.active = None
                continue
            a &= 0xFFFFFFFF
            b &= 0xFFFFFFFF
            if code == 0xF07A:
                if b & ~31:
                    self.issues.append("unknown CAN error flag bits")
                    self.active = None
                    continue
                s.update(
                    bus_errors=a,
                    error_flags=b,
                    error_categories=[name for i, name in enumerate(FLAGS) if b & (1 << i)],
                )
            elif code == 0xF07B:
                s.update(tx_ok=a, tx_failed=b)
            else:
                s.update(rx_valid=a, rx_dropped=b)
            if code == 0xF07C:
                del s["_next"]
                self.snapshots.append(s)
                self.active = None
            else:
                s["_next"] = code + 1

    def finish(self):
        if self.active:
            self.issues.append("incomplete CAN snapshot at end")
            self.active = None
        return dict(snapshots=self.snapshots, issues=self.issues)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("records", type=Path)
    p.add_argument("--output", type=Path)
    args = p.parse_args()
    d = Decoder()
    d.feed(args.records.read_bytes())
    result = d.finish()
    value = json.dumps(result, indent=2) + "\n"
    if args.output:
        args.output.write_text(value)
    else:
        print(value, end="")
    return 1 if result["issues"] else 0


if __name__ == "__main__":
    raise SystemExit(main())
