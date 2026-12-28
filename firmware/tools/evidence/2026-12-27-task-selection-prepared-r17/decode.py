"""Decode the version9 frozen probe. No physical result is implied by this reader."""

import argparse
import json
from pathlib import Path


def signed(value):
    return ((value + 2**31) % 2**32) - 2**31


def decode(path):
    result = json.loads(path.read_text())
    words = result["sbb_native_timer_report"]
    assert len(words) == 706 and words[:2] == [9, 1]
    names = [
        "version",
        "frozen",
        "seen",
        "missed",
        "invalid",
        "early",
        "over10",
        "over40",
        "over80",
        "over100",
        "firstOffset",
        "minOffsetDelta",
        "maxOffsetDelta",
        "maxCalSpanCycles",
        "maxSampleAgeUs",
        "offsetJumps",
        "lastCounter",
        "calSpanOver2",
        "historyShort",
        "lastValidOffset",
        "maxKernelSpan",
        "allTickWithin40",
        "lateTickWithin40",
        "tickCopyChanged",
        "runtimeTask",
        "timerTask",
    ]
    header = dict(zip(names, words[:26]))
    for key in ["minOffsetDelta", "maxOffsetDelta"]:
        header[key] = signed(header[key])
    peaks = []
    for index in range(8):
        record = words[26 + index * 85 : 26 + (index + 1) * 85]
        fields = [
            "extra",
            "due",
            "value",
            "valueCycles",
            "dueCycles",
            "phaseAtDue",
            "calBefore",
            "calAfter",
            "calTime",
            "peerPcAtCollection",
            "count",
            "flags",
            "kernelBegin",
            "kernelEnd",
            "kernelYield",
            "kernelGenerationCycles",
            "switchBegin",
            "switchEnd",
            "previousTask",
            "selectedTask",
            "switchGenerationCycles",
        ]
        peak = dict(zip(fields, record[:21]))
        assert peak["count"] <= 32
        peak["calibration_span_us"] = (peak["calAfter"] - peak["calBefore"]) % 2**32 / 240
        peak["kernel_span_us"] = (peak["kernelEnd"] - peak["kernelBegin"]) % 2**32 / 240
        peak["kernel_begin_vs_due_us_estimate"] = (
            signed(peak["kernelBegin"] - peak["dueCycles"]) / 240
        )
        peak["selector_span_us"] = (peak["switchEnd"] - peak["switchBegin"]) % 2**32 / 240
        peak["selector_begin_vs_due_us_estimate"] = (
            signed(peak["switchBegin"] - peak["dueCycles"]) / 240
        )
        peak["after_selector_to_vm_us_estimate"] = (
            signed(peak["valueCycles"] - peak["switchEnd"]) / 240
        )
        peak["phase_clock_valid"] = not (peak["flags"] & 63)
        peak["kernel_snapshot_valid"] = peak["phase_clock_valid"] and not (peak["flags"] & 192)
        peak["selector_snapshot_valid"] = peak["phase_clock_valid"] and not (peak["flags"] & 768)
        peak["same_task_selected"] = peak["previousTask"] == peak["selectedTask"]
        for field in ["previousTask", "selectedTask"]:
            role = "other_or_unknown"
            if header["runtimeTask"] and peak[field] == header["runtimeTask"]:
                role = "runtime"
            elif header["timerTask"] and peak[field] == header["timerTask"]:
                role = "timer_service"
            peak[field + "Role"] = role
        peak["marks"] = [
            {
                "phase": record[22 + 2 * mark],
                "relative_to_due_us_estimate": signed(record[21 + 2 * mark] - peak["dueCycles"])
                / 240,
            }
            for mark in range(peak["count"])
        ]
        peaks.append(peak)
    return {
        "scope": "Original VM clock, post-sample calibration: bracket plus1us quantization uncertainty. Selector span is original vTaskSwitchContext only; later elapsed time is inclusive. A stale/future/changed snapshot is not causal evidence. No startup or peak filtering.",
        "header": header,
        "complete_sample_coverage": header["missed"] == 0
        and header["seen"] == header["lastCounter"],
        "peaks": peaks,
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("trace", type=Path)
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    result = decode(args.trace)
    if args.output:
        args.output.write_text(json.dumps(result, indent=2) + "\n")
    print(json.dumps(result, indent=2))


if __name__ == "__main__":
    main()
