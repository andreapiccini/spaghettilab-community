#!/usr/bin/env python3
"""SAF-02: inspect actual ESP32-S3 ELF placement of the immediate alert path.

Checks our handler/literals/state and the kernel entry points it calls.
This does not replace cache-pause and oscilloscope tests on the board.
"""
import argparse
import re
import subprocess


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("elf")
    p.add_argument("--nm", default="xtensa-esp32s3-elf-nm")
    p.add_argument("--objdump", default="xtensa-esp32s3-elf-objdump")
    args = p.parse_args()
    symbols = {}
    for line in subprocess.check_output([args.nm, "-S", args.elf], text=True).splitlines():
        parts = line.split()
        if len(parts) >= 3 and re.fullmatch(r"[0-9a-fA-F]+", parts[0]):
            symbols[parts[-1]] = int(parts[0], 16)
    ranges = {"iram": [], "dram": [], "flash": []}
    for line in subprocess.check_output([args.objdump, "-h", args.elf], text=True).splitlines():
        fields = line.split()
        if len(fields) >= 4 and fields[0].isdigit():
            for kind in ranges:
                if fields[1].startswith("." + kind):
                    start, size = int(fields[3], 16), int(fields[2], 16)
                    ranges[kind].append((start, start + size))

    def inside(kind, address):
        return any(start <= address < end for start, end in ranges[kind])

    required_code = [
        "safety_alert_isr",
        "xPortEnterCriticalTimeout",
        "vPortExitCritical",
        "xQueueGenericSendFromISR",
        "_frxt_setup_switch",
    ]
    required_data = [
        "safety_mux",
        "safety_en_gpio",
        "safety_latched",
        "safety_inhibited",
        "safety_notify",
    ]
    for name in required_code:
        if name not in symbols or not inside("iram", symbols[name]):
            raise SystemExit(f"Immediate alert code is not in IRAM: {name}")
    for name in required_data:
        if name not in symbols or not inside("dram", symbols[name]):
            raise SystemExit(f"Immediate alert state is not in internal DRAM: {name}")
    assembly = subprocess.check_output(
        [args.objdump, "-d", "--disassemble=safety_alert_isr", args.elf], text=True
    )
    for address, name in re.findall(r"\b([0-9a-fA-F]{8})\s+<([^>]+)>", assembly):
        if inside("flash", int(address, 16)):
            raise SystemExit(f"Flash reference in immediate alert handler: {name}")
    for name in required_code[1:]:
        if "<" + name + ">" not in assembly:
            raise SystemExit(f"Re-audit the changed handler call graph: {name}")
    print(
        "Alert ISR, literals, shared state and kernel entry points passed IRAM/DRAM placement checks"
    )


if __name__ == "__main__":
    main()
