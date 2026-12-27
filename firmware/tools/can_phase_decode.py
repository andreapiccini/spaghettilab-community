#!/usr/bin/env python3
"""Decode sampled CAN elapsed times. These include waits/IRQ, not pure CPU.

Groups are nested: never add the Entry and Bridge totals together.
Missing, duplicate or corrupt records remain issues; no interpolation.
"""
import argparse
import json
from pathlib import Path
import struct

HEADER, COUNTS, WALL, RATE = 0xF07D, 0xF07E, 0xF07F, 0xF080
SOURCE = 12
MASK = 0x07FFFFFF
PHASES = {
    0: ("can_bridge_round", "topology_discovery_round", "power_can_round"),
    1: ("clock", "receive", "signals", "identity", "pending", "tx"),
}


class Decoder:
    def __init__(self, required_groups=(0, 1)):
        self.required_groups = set(required_groups)
        if not self.required_groups or not self.required_groups.issubset(PHASES):
            raise ValueError("invalid required timing groups")
        self.active = {}
        self.receiving = None
        self.previous = {}
        self.seen = set()
        self.boot = None
        self.records = 0
        self.windows = []
        self.issues = []
        self.warmup = []

    def _issue(self, reason, group=None):
        self.issues.append(dict(reason=reason, group=group, record=self.records))

    def lost(self, count):
        if count:
            self._issue(f"log transport lost {count} records")
            self.active.clear()
            self.receiving = None

    def feed(self, raw):
        if len(raw) % 16:
            raise ValueError("incomplete 16-byte log record")
        for timestamp, code, source, level, a, b in struct.iter_unpack("<IHBBii", raw):
            self.records += 1
            if code == 0xF005:
                self.lost(max(1, a))
                continue
            if code not in (HEADER, COUNTS, WALL, RATE):
                continue
            if source != SOURCE or level & 3 != 2:
                self._issue("wrong CAN timing source or level")
                continue
            boot = level >> 2
            if self.boot is not None and boot != self.boot:
                self._issue("boot changed")
                self.active.clear()
                self.receiving = None
                self.previous.clear()
            self.boot = boot
            if code == HEADER:
                if a < 0 or a >> 1 > MASK or b <= 0:
                    self._issue("invalid window header")
                    continue
                group, sequence = a & 1, a >> 1
                if self.active:
                    self._issue("new header before previous window completed", group)
                    self.active.clear()
                if group in self.previous and sequence != ((self.previous[group] + 1) & MASK):
                    self._issue("missing or out-of-order window", group)
                self.active[group] = dict(
                    group=group,
                    sequence=sequence,
                    time_ms=timestamp,
                    elapsed_us=b,
                    boot=boot,
                    record=self.records,
                    values={},
                    counts=None,
                    stride=32,
                    rate_seen=False,
                )
                self.receiving = group
                self.seen.add(group)
                continue
            if code == RATE:
                group, sequence = a & 1, a >> 1
                window = self.active.get(group)
                if (
                    a < 0
                    or window is None
                    or sequence != window["sequence"]
                    or window["rate_seen"]
                    or window["counts"] is not None
                    or b not in (32, 128)
                ):
                    self._issue("invalid or uncorrelated sampling rate", group)
                    continue
                window["stride"] = b
                window["rate_seen"] = True
                continue
            if code == COUNTS:
                group = self.receiving
                if group not in self.active:
                    if self.seen:
                        self._issue("orphan counts")
                    else:
                        self.warmup.append(
                            dict(record=self.records, reason="initial partial counts")
                        )
                    continue
                window = self.active[group]
                stride = window["stride"]
                if (
                    window["counts"] is not None
                    or a < 1
                    or b < 1
                    or b != (a + stride - 1) // stride
                    or (a - 1) % stride
                ):
                    self._issue("invalid or duplicate sampling counts", group)
                    continue
                window["counts"] = (a, b)
                continue
            if a < 0:
                self._issue("negative phase tag")
                continue
            group, phase, sequence = (a >> 3) & 1, a & 7, a >> 4
            if group not in self.active:
                if group in self.seen:
                    self._issue("orphan phase", group)
                else:
                    self.warmup.append(dict(record=self.records, reason="initial partial phase"))
                continue
            window = self.active[group]
            if (
                sequence != window["sequence"]
                or phase >= len(PHASES[group])
                or phase in window["values"]
                or b < 0
                or window["counts"] is None
            ):
                self._issue("invalid, duplicate or uncorrelated phase", group)
                continue
            window["values"][phase] = b
            if len(window["values"]) != len(PHASES[group]):
                continue
            rounds, samples = window.pop("counts")
            window.pop("rate_seen")
            values = window.pop("values")
            if sum(values.values()) > window["elapsed_us"]:
                self._issue("sampled elapsed sums exceed the window", group)
            else:
                window.update(
                    rounds=rounds,
                    samples=samples,
                    rounds_per_second=rounds * 1e6 / window["elapsed_us"],
                    phases=[
                        dict(name=name, sampled_wall_us=values[i], mean_wall_us=values[i] / samples)
                        for i, name in enumerate(PHASES[group])
                    ],
                )
                self.windows.append(window)
            self.previous[group] = sequence
            self.active.pop(group)
            self.receiving = None

    def finish(self):
        for group in self.active:
            self._issue("truncated final window", group)
        self.active.clear()
        self.receiving = None
        present = {window["group"] for window in self.windows}
        return dict(
            scope="Sampled elapsed times include waits and interruptions; nested groups are not additive or pure CPU",
            windows=self.windows,
            issues=self.issues,
            warmup=self.warmup,
            groups_present=sorted(present),
            required_groups=sorted(self.required_groups),
            complete=not self.issues and self.required_groups.issubset(present),
        )


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("records", type=Path)
    parser.add_argument("--output", type=Path)
    parser.add_argument("--groups", type=int, nargs="+", choices=(0, 1), default=(0, 1))
    args = parser.parse_args()
    decoder = Decoder(required_groups=args.groups)
    decoder.feed(args.records.read_bytes())
    result = decoder.finish()
    rendered = json.dumps(result, indent=2) + "\n"
    if args.output:
        args.output.write_text(rendered)
    else:
        print(rendered, end="")
    raise SystemExit(0 if result["complete"] else 1)
