#!/usr/bin/env python3
"""Conservative ESP32-S3 placement budget: code, literals and input padding.

No device access. A FAIL may require exact layout review; never increase the
approved cap to silence it. Fragment names must resolve to one ELF symbol each.
"""
import argparse
import json
from pathlib import Path
import re
import shutil
import struct
import subprocess


def audit(elf, map_file, fragments, nm, cap):
    wanted = set()
    for path in fragments:
        wanted.update(re.findall(r":([A-Za-z0-9_]+) \(noflash_text\)", path.read_text()))
    if not wanted:
        raise ValueError("No noflash_text selectors")
    symbols = {name: [] for name in wanted}
    for line in subprocess.check_output([nm, "-S", str(elf)], text=True).splitlines():
        cols = line.split()
        if len(cols) == 4 and cols[3] in symbols:
            symbols[cols[3]].append((int(cols[0], 16), int(cols[1], 16)))
    if any(len(rows) != 1 for rows in symbols.values()):
        raise ValueError("Missing or ambiguous selected symbol")
    if any(not 0x40370000 <= rows[0][0] < 0x403E0000 for rows in symbols.values()):
        raise ValueError("Selected symbol outside ESP32-S3 IRAM")
    # Check that the conservative 15-byte input-section padding covers the
    # output alignment. Larger alignments require a separate exact review.
    data = elf.read_bytes()
    if data[:6] != b"\x7fELF\x01\x01":
        raise ValueError("Expected little-endian ELF32")
    offset = struct.unpack_from("<I", data, 32)[0]
    entry, count = struct.unpack_from("<HH", data, 46)
    sections = [struct.unpack_from("<10I", data, offset + i * entry) for i in range(count)]
    for rows in symbols.values():
        address = rows[0][0]
        containing = [s for s in sections if s[2] & 4 and s[3] <= address < s[3] + s[5]]
        if len(containing) != 1 or containing[0][8] > 16:
            raise ValueError("Unsupported executable section or alignment above16")
    lines = map_file.read_text().splitlines()
    literals = {}
    for i, line in enumerate(lines):
        match = re.match(r"\s+\.literal\.([^\s]+)\s*(.*)$", line)
        if not match or match[1] not in wanted:
            continue
        tail = match[2] or (lines[i + 1] if i + 1 < len(lines) else "")
        place = re.search(r"(0x[0-9a-f]+)\s+(0x[0-9a-f]+)", tail)
        if place and 0x40370000 <= int(place[1], 16) < 0x403E0000:
            if match[1] in literals:
                raise ValueError("Ambiguous retained literal section")
            literals[match[1]] = int(place[2], 16)
    if set(literals) != wanted:
        raise ValueError("Missing retained literal selectors; review map layout")
    code = sum(rows[0][1] for rows in symbols.values())
    literal = sum(literals.values())
    padding = 15 * (len(wanted) + sum(size > 0 for size in literals.values()))
    upper = code + literal + padding
    return dict(
        passed=upper <= cap,
        code_bytes=code,
        literal_bytes=literal,
        minimum_bytes=code + literal,
        conservative_padding_bytes=padding,
        upper_bound_bytes=upper,
        cap_bytes=cap,
        symbols=len(wanted),
        reason=(
            "within conservative bound"
            if upper <= cap
            else (
                "code+literal exceeds cap"
                if code + literal > cap
                else "padding bound needs exact layout review; do not flash yet"
            )
        ),
    )


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--elf", type=Path, required=True)
    parser.add_argument("--map", dest="map_file", type=Path, required=True)
    parser.add_argument("--fragment", type=Path, action="append", required=True)
    parser.add_argument("--nm", default=shutil.which("xtensa-esp32s3-elf-nm"))
    parser.add_argument("--cap", type=int, default=8192)
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    if not args.nm:
        parser.error("Activate the ESP-IDF environment or supply --nm")
    try:
        result = audit(args.elf, args.map_file, args.fragment, args.nm, args.cap)
    except (OSError, ValueError, subprocess.SubprocessError) as error:
        result = dict(passed=False, error=str(error))
    text = json.dumps(result, indent=2) + "\n"
    if args.output:
        args.output.write_text(text)
    else:
        print(text, end="")
    return 0 if result["passed"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
