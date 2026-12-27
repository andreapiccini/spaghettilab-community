#!/usr/bin/env python3
"""Decode the approved temporary profile's existing 16-byte log records.

This never opens USB or touches firmware. Missing/corrupt windows are issues,
not interpolated samples. Counts and Power wall time are not task CPU time.
"""
import argparse
import json
from pathlib import Path
import struct

HEADER = 0xF070
PAYLOAD = {0: (0xF071, 0xF072), 1: (0xF073, 0xF074), 2: (0xF075,)}
OWNER_BY_SOURCE = {4: 0, 5: 1, 16: 2}
OWNER_BY_PAYLOAD = {code: owner for owner, codes in PAYLOAD.items() for code in codes}
TASK_PAYLOAD = 0xF078
TASK_NAMES = (
    "safety",
    "runtime",
    "comm",
    "can_app",
    "system",
    "usb",
    "can_hal",
    "i2c_internal",
    "led",
    "esp_timer",
    "timer_service",
    "fw_finalize",
)
SEQ_MASK = 0x0FFFFFFF


class Decoder:
    def __init__(self, require_tasks=False):
        self.required_owners = {0, 1, 2, 3} if require_tasks else {0, 1, 2}
        self.source_owner = {}
        self.active = {}
        self.previous = {}
        self.boot = None
        self.windows = []
        self.issues = []
        self.warmup = []
        self.records = 0

    def _issue(self, reason, owner=None):
        self.issues.append({"reason": reason, "owner": owner, "record": self.records})

    def lost(self, count):
        if count:
            self._issue(f"log transport lost {count} records")
            self.active.clear()

    def feed(self, raw):
        if len(raw) % 16:
            raise ValueError("incomplete 16-byte log record")
        for t, code, source, level, a, b in struct.iter_unpack("<IHBBii", raw):
            self.records += 1
            if code == 0xF005:
                self.lost(max(1, a))
                continue
            if not HEADER <= code <= 0xF078:
                continue
            boot = level >> 2
            if self.boot is not None and boot != self.boot:
                self._issue("boot changed during profile")
                self.active.clear()
                self.previous.clear()
            self.boot = boot
            owner = self.source_owner.get(source, OWNER_BY_SOURCE.get(source))
            if owner is None:
                self._issue("unknown profile source")
                continue
            if code == HEADER:
                proposed = a & 3
                if source == 16 and proposed in (2, 3):
                    owner = proposed
                if a < 0 or a & 3 != owner or b <= 0:
                    self._issue("invalid profile header", owner)
                    self.active.pop(owner, None)
                    continue
                self.source_owner[source] = owner
                sequence = a >> 2
                if owner in self.active:
                    self._issue("unfinished previous window", owner)
                prior = self.previous.get(owner)
                if prior is not None and sequence != ((prior + 1) & SEQ_MASK):
                    self._issue("window sequence gap or duplicate", owner)
                self.previous[owner] = sequence
                self.active[owner] = {
                    "owner": owner,
                    "sequence": sequence,
                    "time_ms": t,
                    "elapsed_us": b,
                    "payload": {},
                }
                continue
            window = self.active.get(owner)
            if window is None:
                self._issue("payload without header", owner)
                continue
            if ((t - window["time_ms"]) & 0xFFFFFFFF) > 100:
                self._issue("payload outside header time fence", owner)
                self.active.pop(owner)
                continue
            if code in (0xF076, 0xF077):
                if (
                    code == 0xF076
                    and owner in (2, 3)
                    and a == 0x0F02
                    and not any(w["owner"] == owner for w in self.windows)
                    and not any(w["owner"] == owner for w in self.warmup)
                ):
                    self.warmup.append({**window, "error": a})
                else:
                    self._issue(f"diagnostic error {a:#x}, detail {b}", owner)
                self.active.pop(owner)
                continue
            if owner == 3 and code == TASK_PAYLOAD:
                task_id = a & 255
                state = (a >> 8) & 255
                core_tag = (a >> 16) & 255
                if (
                    a < 0
                    or b < 0
                    or a >> 24
                    or task_id >= 12
                    or state > 2
                    or core_tag > 2
                    or task_id in window["payload"]
                    or (state != 2 and b)
                    or b > window["elapsed_us"]
                ):
                    self._issue("invalid/duplicate task payload", owner)
                    self.active.pop(owner)
                    continue
                window["payload"][task_id] = {
                    "id": task_id,
                    "name": TASK_NAMES[task_id],
                    "state": ("absent", "priming", "valid")[state],
                    "core": core_tag - 1 if core_tag else None,
                    "cpu_us": b if state == 2 else None,
                    "busy_percent": 100 * b / window["elapsed_us"] if state == 2 else None,
                }
                if len(window["payload"]) == 12:
                    window["tasks"] = [window["payload"][i] for i in range(12)]
                    window.pop("payload")
                    self.windows.append(window)
                    self.active.pop(owner)
                continue
            if OWNER_BY_PAYLOAD.get(code) != owner or code in window["payload"] or a < 0 or b < 0:
                self._issue("wrong/duplicate/negative payload", owner)
                self.active.pop(owner)
                continue
            window["payload"][code] = (a, b)
            if len(window["payload"]) != len(PAYLOAD[owner]):
                continue
            values = window.pop("payload")
            span = window["elapsed_us"]
            valid = True
            if owner == 0:
                timers, power = values[0xF071]
                other, timeouts = values[0xF072]
                counts = {
                    "timers": timers,
                    "power_completions": power,
                    "other_events": other,
                    "timeouts": timeouts,
                }
                counts["loops"] = sum(counts.values())
                counts["safety_round_calls"] = timers + power + other
                # Legacy JSON alias: counts calls, not distinct-sample thresholds.
                counts["safety_evaluations"] = counts["safety_round_calls"]
                window["counts"] = counts
                window["per_second"] = {
                    key: value * 1000000 / span for key, value in counts.items()
                }
            elif owner == 1:
                pairs, errors = values[0xF073]
                total, maximum = values[0xF074]
                valid = (not pairs and not total and not maximum) or (
                    pairs > 0 and maximum <= total <= pairs * maximum
                )
                window.update(
                    pairs=pairs,
                    errors=errors,
                    pairs_per_second=pairs * 1000000 / span,
                    wall_sum_us=total,
                    wall_max_us=maximum,
                    wall_mean_us=total / pairs if pairs else None,
                )
            else:
                idle0, idle1 = values[0xF075]
                valid = idle0 <= span and idle1 <= span
                window["idle_us"] = [idle0, idle1]
                if valid:
                    window["busy_percent"] = [100 * (span - x) / span for x in (idle0, idle1)]
            if valid:
                self.windows.append(window)
            else:
                self._issue("incoherent profile values", owner)
            self.active.pop(owner)

    def finish(self):
        for owner in list(self.active):
            self._issue("truncated final window", owner)
        self.active.clear()
        owners = {w["owner"] for w in self.windows}
        return {
            "scope": "Temporary diagnostic windows; Power wall time is not CPU time",
            "windows": self.windows,
            "warmup": self.warmup,
            "issues": self.issues,
            "all_owners_present": self.required_owners.issubset(owners),
            "complete": not self.issues and self.required_owners.issubset(owners),
        }


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("records", type=Path)
    p.add_argument("--output", type=Path)
    args = p.parse_args()
    d = Decoder()
    d.feed(args.records.read_bytes())
    result = d.finish()
    text = json.dumps(result, indent=2)
    if args.output:
        args.output.write_text(text + "\n")
    else:
        print(text)
    raise SystemExit(0 if result["complete"] else 1)
