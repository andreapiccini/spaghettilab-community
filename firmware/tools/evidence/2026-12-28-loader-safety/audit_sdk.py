"""Audit the loader extension against the immutable FLOW-REC-01 board ELF.

Usage: python audit_sdk.py BASE_ELF BUILD_DIR
"""

import hashlib
import json
import pathlib
import sys
from elftools.elf.elffile import ELFFile

reference = pathlib.Path(sys.argv[1])
build = pathlib.Path(sys.argv[2])


def sections(path):
    with path.open("rb") as stream:
        elf = ELFFile(stream)
        return {section.name: section["sh_size"] for section in elf.iter_sections()}


before = sections(reference)
after = sections(build / "backbone.elf")
names = (".dram0.data", ".dram0.bss", ".noinit", ".rtc.data", ".rtc.bss")
deltas = {name: after.get(name, 0) - before.get(name, 0) for name in names}
frames = {}
with (build / "backbone.elf").open("rb") as stream:
    elf = ELFFile(stream)
    symbols = elf.get_section_by_name(".symtab")
    for symbol in symbols.iter_symbols():
        name = symbol.name
        if (
            name.startswith("programLoader")
            or name.startswith("safety_supervisor_loader_")
            or name.split(".")[0].split("$")[0]
            in (
                "readLoaderSafety",
                "controlLoaderSafety",
                "loaderDenied",
                "loaderAck",
                "hal_storage_write_fenced",
                "hal_storage_erase_fenced",
            )
        ) and symbol["st_info"]["type"] == "STT_FUNC":
            section = elf.get_section(symbol["st_shndx"])
            offset = symbol["st_value"] - section["sh_addr"]
            word = int.from_bytes(section.data()[offset : offset + 3], "little")
            frame = (word >> 12) * 8 if word & 0xFFF == 0x136 else None
            frames[name] = dict(bytes=symbol["st_size"], stack_frame=frame, section=section.name)
result = dict(
    static_section_deltas=deltas,
    static_delta=sum(deltas.values()),
    static_cap=128,
    functions=frames,
    image_sha256=hashlib.sha256((build / "backbone.bin").read_bytes()).hexdigest(),
    baseline_elf_sha256=hashlib.sha256(reference.read_bytes()).hexdigest(),
)
result["passed"] = result["static_delta"] <= 128 and all(
    item["stack_frame"] is not None and item["stack_frame"] <= 512 for item in frames.values()
)
(build / "loader-budget.json").write_text(json.dumps(result, indent=2) + "\n")
print(json.dumps(result, indent=2))
assert result["passed"], "Loader RAM or individual-frame budget exceeded"
