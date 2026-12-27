#!/usr/bin/env python3
"""Decode an aggregate-only version1 bench readout; never read device memory."""
import argparse
import json
from pathlib import Path
import re


def decode(readout, services, pc_map=None, source=None):
    sample = readout["syscall_trace"]
    resume = readout["resume_trace"]
    for key in (
        "version",
        "irq_us",
        "deadline_us",
        "context_meta",
        "vm_pc",
        "flags",
        "invalid_irq_samples",
    ):
        value = sample[key]
        if type(value) is not int or not 0 <= value <= 0xFFFFFFFF:
            raise ValueError(f"invalid uint32 field: {key}")
    if sample["version"] != 1 or sample["flags"] & ~3:
        raise ValueError("unsupported syscall trace version/flags")
    if (
        sample["irq_us"] != resume["worst.irq_us"]
        or sample["deadline_us"] != resume["worst.deadline_us"]
    ):
        raise ValueError("syscall record does not match the worst resume")
    signed = lambda value: (value + 0x80000000) % 0x100000000 - 0x80000000
    result = dict(
        scope="Context at the sampled IRQ only; intervening work/causality not established",
        valid=bool(sample["flags"] & 1),
        inside_syscall=bool(sample["flags"] & 2),
        pt0_wait_marked_armed=bool(resume["worst.flags"] & 2),
        irq_minus_due_us=signed(sample["irq_us"] - sample["deadline_us"]),
        ready_minus_due_us=signed(resume["worst.ready_us"] - sample["deadline_us"]),
        vm_minus_due_us=signed(resume["worst.resume_us"] - sample["deadline_us"]),
        ready_to_vm_us=signed(resume["worst.resume_us"] - resume["worst.ready_us"]),
        phase=resume["worst.phase"],
        irq_phase=resume["worst.irq_phase"],
        invalid_irq_publications_lifetime=sample["invalid_irq_samples"],
        image_sha256=readout.get("image_sha256"),
    )
    if not result["valid"]:
        if result["inside_syscall"]:
            raise ValueError("inside-syscall flag without a valid snapshot")
        result["finding"] = "No attribution: missing/incoherent IRQ publication"
    elif sample["invalid_irq_samples"] == 0xFFFFFFFF:
        raise ValueError("ambiguous/saturated publication cannot be valid")
    elif not result["inside_syscall"]:
        if sample["context_meta"] or sample["vm_pc"]:
            raise ValueError("outside-syscall record contains stale context")
        result["finding"] = "Outside syscall at IRQ; later syscall/scheduler work not excluded"
    else:
        pt = (sample["context_meta"] >> 16) - 1
        if not 0 <= pt < 32:
            raise ValueError("invalid VM context")
        service = sample["context_meta"] & 0xFFFF
        names = {
            int(number, 0): name
            for number, name in re.findall(
                r"id:\s*(0x[0-9A-Fa-f]+|[0-9]+),\s*name:\s*(\w+)", services
            )
        }
        result.update(
            protothread=pt,
            service_id=service,
            service_name=names.get(service, "unknown"),
            vm_pc=sample["vm_pc"],
        )
        if pc_map is not None:
            lines = {int(a): int(b) for a, b in (line.split() for line in pc_map.splitlines())}
            line = lines[sample["vm_pc"]]
            instruction = source.splitlines()[line - 1].strip()
            if instruction != "SYSCALL " + result["service_name"]:
                raise ValueError("source/map does not match the reported syscall")
            result.update(source_line=line, instruction=instruction)
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("readout", type=Path)
    parser.add_argument(
        "--services",
        type=Path,
        default=Path(__file__).resolve().parents[1] / "definitions/services.yaml",
    )
    parser.add_argument(
        "--pc-map", type=Path, help="assembler --map text for the exact loaded package"
    )
    parser.add_argument("--source", type=Path, help="matching .sbs; verify package hash separately")
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    if bool(args.pc_map) != bool(args.source):
        parser.error("--pc-map and --source must be provided together")
    result = decode(
        json.loads(args.readout.read_text()),
        args.services.read_text(),
        args.pc_map.read_text() if args.pc_map else None,
        args.source.read_text() if args.source else None,
    )
    text = json.dumps(result, indent=2) + "\n"
    if args.output:
        args.output.write_text(text)
    else:
        print(text, end="")


if __name__ == "__main__":
    main()
