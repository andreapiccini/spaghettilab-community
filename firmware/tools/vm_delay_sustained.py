"""Run the reviewed60s MCU wait test on an existing, exclusively owned client.
No serial open, flash/reset, archive clear or reconnect mutation is performed.
Caller must have authority to Load/Start/Stop/Delete this known test on an empty,
USB-only board. This is end-to-end VM timing, never GPIO or host CPU evidence.
"""

import hashlib
import json
from pathlib import Path
import time


def run(client, package, output, *, expected_uid, expected_package_sha256):
    c = client
    package = Path(package)
    output = Path(output)
    if output.exists():
        raise FileExistsError(output)
    if hashlib.sha256(package.read_bytes()).hexdigest() != expected_package_sha256:
        raise ValueError("Unreviewed test package")
    v = {
        "completed": False,
        "scope": "Physical60s sustained1ms absolute-target-per-call waits, local VM aggregates, continuous original math compute; no recorder, no GPIO accuracy or CPU-free claim",
        "package_sha256": expected_package_sha256,
        "criterion_passed": False,
    }
    loaded = False
    original = None
    validated = False
    u32 = lambda x: x & 0xFFFFFFFF
    signed = lambda x: (x + 0x80000000) % 0x100000000 - 0x80000000

    def save():
        output.write_text(json.dumps(v, indent=2) + "\n")

    def safe():
        s = c.status()
        rows = c.read_rows()
        assert s["program_state"] == 0 and s["board_mode"] == 1 and not s["running"], s
        assert len(rows) == 16 and all(
            x["mode"] == 0 and x["state"] == 0 and not x["last_error"] for x in rows
        )
        return s

    def archive():
        try:
            a = c.black_box()
            raw = a.pop("data")
            a["data_sha256"] = hashlib.sha256(raw).hexdigest()
            return a
        except RuntimeError as err:
            if "error 0x0f09" not in str(err):
                raise
            return {"empty": True, "error": "HAL_EMPTY 0x0F09"}

    try:
        assert str(c.hello().unique_id) == str(expected_uid)
        v["initial_status"] = safe()
        validated = True
        v["boot_before"] = int.from_bytes(c.read_setting(2), "little")
        v["archive_before"] = archive()
        v["crash_counter_before"] = int.from_bytes(c.read_setting(3), "little")
        original = c.read_setting(0x30)
        assert original == bytes([2] * 32), "Reference INFO levels required"
        levels = bytearray(original)
        levels[7] = 1
        c.set_log_levels(levels)
        c.load(package)
        loaded = True
        c.request("start", timeout=12)
        v["running_status"] = c.status()
        assert v["running_status"]["program_state"] == 4
        started = time.monotonic()
        save()
        print(
            {"sustained1ms": "started", "mcu_duration_us": 60000000, "host_guard_s": 62}, flush=True
        )
        while time.monotonic() < started + 62:
            c.keepalive()
            c.receive()
        v["host_guard_elapsed_s"] = time.monotonic() - started
        snap = c.read_variables(0)
        assert snap["state"] == 5 and not snap["error_code"], snap
        v["timed_snapshot"] = {k: x for k, x in snap.items() if k != "globals"}
        a = snap["locals"]
        count = u32(a[0])
        minimum = signed(a[4])
        maximum = signed(a[5])
        total = signed(a[6])
        elapsed = u32(a[11])
        assert count > 0 and elapsed >= 60000000
        assert elapsed == u32(a[10] - a[1]) and 0 <= u32(a[9] - a[1]) <= elapsed
        assert 0 <= a[7] <= a[12] <= a[13] <= count and 0 <= a[8] <= count and 0 <= a[14] <= count
        assert minimum <= total / count <= maximum and count * 1000 + total <= elapsed
        stats = dict(
            samples=count,
            min_extra_us=minimum,
            mean_extra_us=total / count,
            max_extra_us=maximum,
            sum_extra_us=total,
            early_count=a[8],
            over_10us=a[13],
            over_100us=a[12],
            over_1000us=a[7],
            already_due_before_wait=a[14],
            mcu_window_us=elapsed,
            max_at_us_mod32=u32(a[9]),
            max_at_from_start_us=u32(a[9] - a[1]),
        )
        v["timing"] = stats
        v["criterion_passed"] = a[8] == 0 and a[7] == 0
        reply = c.debug_control("pause", 1)
        v["compute_pause"] = c.wait_stopped(1, after=reply.position, timeout=5, reason=2)
        work = c.read_variables(1)
        assert work["locals"][1] > 0 and not work["error_code"]
        v["compute_progress"] = {k: x for k, x in work.items() if k != "globals"}
        v["crash_counter_after"] = int.from_bytes(c.read_setting(3), "little")
        v["completed"] = True
        save()
        print(stats, flush=True)
    except BaseException as e:
        v["error"] = repr(e)
        save()
        raise
    finally:
        try:
            if loaded:
                c.request("stop", timeout=12)
                c.request("delete", confirm=True, timeout=12)
            if original is not None:
                c.set_log_levels(original)
            if validated:
                v["final_status"] = safe()
                v["boot_after"] = int.from_bytes(c.read_setting(2), "little")
                if "boot_before" in v:
                    assert v["boot_after"] == v["boot_before"]
                v["archive_after"] = archive()
                if "archive_before" in v:
                    assert v["archive_after"] == v["archive_before"]
                assert original is None or c.read_setting(0x30) == original
                v["cleanup_completed"] = True
                v["levels_restored"] = True
        except BaseException as e:
            v["cleanup_error"] = repr(e)
            raise
        finally:
            save()
    return v
