#!/usr/bin/env python3
"""MEAS-03: verify linked sampler error callbacks/literals and ISR state.

Use the ordinary board or bench ELF. This proves
placement, not physical throughput or behavior during an actual cache pause.
"""
import argparse
import re
import subprocess


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("elf")
    parser.add_argument("--nm", default="xtensa-esp32s3-elf-nm")
    parser.add_argument("--objdump", default="xtensa-esp32s3-elf-objdump")
    args = parser.parse_args()
    symbols = {}
    for line in subprocess.check_output([args.nm, "-S", args.elf], text=True).splitlines():
        parts = line.split()
        if len(parts) >= 3 and re.fullmatch(r"[0-9a-fA-F]+", parts[0]):
            symbols[parts[-1]] = int(parts[0], 16)
    ranges = {"iram": [], "dram": [], "flash": []}
    for line in subprocess.check_output([args.objdump, "-h", args.elf], text=True).splitlines():
        parts = line.split()
        if len(parts) >= 4 and parts[0].isdigit():
            for kind in ranges:
                if parts[1].startswith("." + kind):
                    start, size = int(parts[3], 16), int(parts[2], 16)
                    ranges[kind].append((start, start + size))

    def inside(kind, address):
        return any(start <= address < end for start, end in ranges[kind])

    callbacks = ["sampler_descriptor_error", "sampler_adc_pool_overflow"]
    for name in callbacks:
        if name not in symbols or not inside("iram", symbols[name]):
            raise SystemExit("Sampler callback missing from IRAM: " + name)
        assembly = subprocess.check_output(
            [args.objdump, "-d", "--disassemble=" + name, args.elf], text=True
        )
        if re.search(r"\bcallx?(?:0|4|8|12)\b", assembly):
            raise SystemExit("Re-audit the changed sampler callback call graph: " + name)
        for address, target in re.findall(r"\b([0-9a-fA-F]{8})\s+<([^>]+)>", assembly):
            if inside("flash", int(address, 16)):
                raise SystemExit("Flash reference in sampler callback: " + target)
    for name in ["sampler_dma_failure", "sampler_adc_overflow"]:
        if name not in symbols or not inside("dram", symbols[name]):
            raise SystemExit("Sampler ISR state missing from internal DRAM: " + name)
    print("Sampler error callbacks, literals and shared state passed IRAM/DRAM checks")


if __name__ == "__main__":
    main()
