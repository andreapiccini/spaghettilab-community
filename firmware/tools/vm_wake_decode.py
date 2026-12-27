"""PT0 worst-per-second elapsed timeline. Includes waits/IRQ, never pure CPU."""

import struct

CODES = (0xF094, 0xF095, 0xF096, 0xF097)
MASK = 0xFFFFFFFF
signed = lambda x: ((x + 0x80000000) & MASK) - 0x80000000


def decode(raw, anchor_us=0, end_us=None, expected_boot=None, expected=True, lost=0):
    if len(raw) % 16:
        raise ValueError("incomplete16-byte record")
    windows = []
    issues = []
    active = None
    previous = None
    orphans = 0
    seen = False
    count = 0
    if lost:
        issues.append("transport reports lost log records")
    anchor = (anchor_us // 1000) & MASK
    span = None if end_us is None else (end_us // 1000 - anchor) & MASK
    for stamp, code, source, lb, a, b in struct.iter_unpack("<IHBBii", raw):
        if code not in CODES:
            continue
        delta = (stamp - anchor) & MASK
        if delta >= 0x80000000 or (span is not None and delta > span):
            continue
        count += 1
        if not expected:
            issues.append("records while disabled")
        if (
            source != 20
            or lb & 3 != 2
            or (expected_boot is not None and lb >> 2 != expected_boot % 64)
        ):
            issues.append("source level or boot mismatch")
        a &= MASK
        b &= MASK
        if code == CODES[0]:
            if active is not None:
                issues.append("incomplete packet")
            meta = a
            seq = meta >> 15
            if previous is not None and (seq - previous) & 0x1FFFF != 1:
                issues.append("sequence loss or duplicate")
            previous = seq
            active = {"time_ms": stamp, "sequence": seq, "metadata": meta, "due": b, "times": []}
            seen = True
        elif active is None:
            if seen:
                issues.append("orphan payload")
            else:
                orphans += 1
        else:
            step = len(active["times"]) // 2 + 1
            if code != CODES[step] or (stamp - active["time_ms"]) & MASK > 100:
                issues.append("order or time fence mismatch")
                active = None
                continue
            active["times"] += [a, b]
            if len(active["times"]) == 6:
                t = active.pop("times")
                m = active.pop("metadata")
                due = active.pop("due")
                kind = m & 3
                w = {
                    **active,
                    "deadline_us_mod32": due,
                    "times_us_mod32": t,
                    "requested_wait_us": (m >> 2) & 4095,
                    "queue_result": ("timeout", "event", "error", "missing")[kind],
                    "missing_observations": bool(m & (1 << 14)),
                    "valid": kind != 3,
                }
                if kind != 3:
                    elapsed = [signed(y - x) for x, y in zip(t, t[1:])]
                    if any(x < 0 for x in elapsed) or signed(t[4] - due) < 0:
                        issues.append("incoherent clock timeline")
                    w["elapsed_us"] = dict(
                        zip(
                            (
                                "queue",
                                "maintenance_before",
                                "scheduler_call",
                                "scheduler_before_turn",
                                "vm_turn",
                            ),
                            elapsed,
                        )
                    )
                    w["relative_to_deadline_us"] = [signed(x - due) for x in t]
                    w["before_vm_lateness_us"] = signed(t[4] - due)
                    relative = w["relative_to_deadline_us"]
                    w["deadline_interval"] = (
                        "before_queue_begin"
                        if relative[0] >= 0
                        else next(
                            (
                                name
                                for i, name in enumerate(
                                    (
                                        "queue",
                                        "maintenance_before",
                                        "scheduler_call",
                                        "scheduler_before_turn",
                                        "vm_turn",
                                    )
                                )
                                if relative[i] <= 0 <= relative[i + 1]
                            ),
                            "after_turn",
                        )
                    )
                windows.append(w)
                active = None
    if active is not None:
        issues.append("incomplete final packet")
    return {
        "scope": "worst observed PT0 dispatch per reporting interval; elapsed includes waits/IRQs; not all events or exclusive CPU",
        "windows": windows,
        "issues": issues,
        "active_record_count": count,
        "warmup_orphans": orphans,
    }
