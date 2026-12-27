#!/usr/bin/env python3
"""Read an ELF32 little-endian section without rewriting the input ELF."""
import argparse
import hashlib
from pathlib import Path
import struct


def section_bytes(path, name):
    data = Path(path).read_bytes()
    if data[:6] != b"\x7fELF\x01\x01":
        raise ValueError("Expected little-endian ELF32")
    offset = struct.unpack_from("<I", data, 32)[0]
    stride, count, strings = struct.unpack_from("<HHH", data, 46)
    if stride < 40 or strings >= count or offset + stride * count > len(data):
        raise ValueError("Invalid section table")
    sections = [struct.unpack_from("<10I", data, offset + i * stride) for i in range(count)]
    names = sections[strings]
    table = data[names[4] : names[4] + names[5]]
    matches = []
    for row in sections:
        end = table.find(b"\0", row[0])
        if end >= 0 and table[row[0] : end].decode("ascii") == name:
            if row[1] == 8 or row[4] + row[5] > len(data):
                raise ValueError("Section has no valid file bytes")
            matches.append(data[row[4] : row[4] + row[5]])
    if len(matches) != 1:
        raise ValueError("Expected one matching section")
    return matches[0]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--elf", type=Path, required=True)
    parser.add_argument("--section", required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    if args.elf.resolve() == args.output.resolve():
        parser.error("Output must differ from input")
    before = hashlib.sha256(args.elf.read_bytes()).hexdigest()
    payload = section_bytes(args.elf, args.section)
    args.output.write_bytes(payload)
    if hashlib.sha256(args.elf.read_bytes()).hexdigest() != before:
        raise RuntimeError("Input ELF changed during inspection")
    print(f"Read {len(payload)} bytes; input SHA256 unchanged: {before}")


if __name__ == "__main__":
    main()
