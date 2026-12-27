#!/usr/bin/env python3
"""Read target ELF sizes/configuration; never infer runtime free heap from them.

Run under the ESP-IDF Python environment (pyelftools), with debug information.
The report is source/binary evidence, not physical allocation/timing evidence.
"""
import argparse
import hashlib
import json
from pathlib import Path
from elftools.elf.elffile import ELFFile

TYPES = {
    "CanSubscription",
    "CanardRxSubscription",
    "CanardInternalRxSession",
    "CanardInternalRxChunk",
    "WifiBackend",
    "BleBackend",
    "CanTxSlot",
    "ClockNetwork",
    "CanClock",
    "CanSession",
    "RecorderState",
    "CanSource",
    "ReceiverState",
}


def inspect(elf_path, config_path):
    found = {}
    with elf_path.open("rb") as stream:
        elf = ELFFile(stream)
        if elf.elfclass != 32 or elf["e_machine"] != "EM_XTENSA":
            raise ValueError("expected a32-bit ESP32-S3 Xtensa ELF")
        sections = {
            section.name: {"address": section["sh_addr"], "bytes": section["sh_size"]}
            for section in elf.iter_sections()
            if section.name.startswith((".dram0.", ".iram0.", ".ext_ram."))
        }
        for cu in elf.get_dwarf_info().iter_CUs():
            for die in cu.iter_DIEs():
                name = die.attributes.get("DW_AT_name")
                if name is None:
                    continue
                name = name.value.decode(errors="replace")
                if name not in TYPES:
                    continue
                seen = set()
                kind = die
                while (
                    "DW_AT_byte_size" not in kind.attributes
                    and "DW_AT_type" in kind.attributes
                    and kind.offset not in seen
                ):
                    seen.add(kind.offset)
                    kind = kind.get_DIE_from_attribute("DW_AT_type")
                size = kind.attributes.get("DW_AT_byte_size")
                if size is not None:
                    found[name] = size.value
            if set(found) == TYPES:
                break
    if set(found) != TYPES:
        raise ValueError("missing target DWARF types: " + ", ".join(sorted(TYPES - set(found))))
    flags = {}
    for line in config_path.read_text().splitlines():
        if line.startswith("CONFIG_") and "=" in line:
            key, value = line.split("=", 1)
            flags[key] = value
    config = {
        name: flags.get(name, "n")
        for name in (
            "CONFIG_BT_NIMBLE_MEM_ALLOC_MODE_INTERNAL",
            "CONFIG_BT_NIMBLE_MEM_ALLOC_MODE_EXTERNAL",
            "CONFIG_BT_NIMBLE_MEM_ALLOC_MODE_DEFAULT",
            "CONFIG_SPIRAM_TRY_ALLOCATE_WIFI_LWIP",
        )
    }
    return dict(
        elf_sha256=hashlib.sha256(elf_path.read_bytes()).hexdigest(),
        sdkconfig_sha256=hashlib.sha256(config_path.read_bytes()).hexdigest(),
        target_sizeof=found,
        static_sections=sections,
        radio_allocation_config=config,
        recorder_control=dict(
            state_bytes=found["RecorderState"],
            allocation="static internal control; separate unchanged512KiB PSRAM trace",
        ),
        can_tx_sessions=dict(
            capacity=256, entry_bytes=found["CanSession"], static_bytes=256 * found["CanSession"]
        ),
        clock_mapping=dict(
            state_bytes=found["ClockNetwork"],
            core_bytes=found["CanClock"],
            allocation="fixed PSRAM; no clock state in ISR",
        ),
        can_descriptor_pool=dict(
            slots=17,
            waiting_capacity=16,
            in_flight_capacity=1,
            tracked_capacity=16,
            bytes=17 * found["CanTxSlot"],
            allocation="fixed internal heap; not PSRAM",
        ),
        runtime_free_heap_measured=False,
        note="SDK dynamic heap, task stacks, allocator overhead/fragmentation and RF timing require separate evidence.",
    )


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--elf", type=Path, required=True)
    parser.add_argument("--config", type=Path, required=True)
    args = parser.parse_args()
    try:
        report = inspect(args.elf, args.config)
    except (OSError, ValueError) as error:
        parser.error(str(error))
    print(json.dumps(report, indent=2))
