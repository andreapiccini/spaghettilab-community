#!/usr/bin/env python3
"""Disassembler of .sbp packages, with the names of the assembler.

Backlog: VM-00. Prints the header as comments and the sections as
directives, then the code of each chapter with labels ("L<offset>") for
jump targets. The output assembles again into the same bytes (symbolic
names of constants, buffers and topics become C<n>, B<n>, T<n>).

Usage:
    disasm.py <in.sbp>
"""
import pathlib
import struct
import sys

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import asm  # noqa: E402  (also loads isa_table)

isa_table = asm.isa_table
BY_CODE = {v[0]: (name, v[1]) for name, v in isa_table.INSTRUCTIONS.items()}
SERVICE_NAMES = {v[0]: name for name, v in isa_table.SERVICES.items()}
KIND_NAMES = {v: k for k, v in asm.KINDS.items()}
FORMAT_NAMES = {v: k for k, v in asm.FORMATS.items()}
POLICY_NAMES = {v: k for k, v in asm.POLICIES.items()}
RESOURCE_NAMES = {v: k for k, v in asm.RESOURCE_TYPES.items()}


def read_package(data):
    """Return (header dict, [(offset, count, entry_size)] for 8 sections)."""
    if len(data) < asm.HEADER_SIZE + asm.INDEX_SIZE or data[:4] != b"SBBP":
        raise ValueError("not an SBBP package")
    major, minor, api, total, crc = struct.unpack_from("<BBHII", data, 4)
    header = {
        "isa_major": major,
        "isa_minor": minor,
        "api_level": api,
        "total_size": total,
        "crc32": crc,
    }
    index = [struct.unpack_from("<IHH", data, 16 + 8 * i) for i in range(8)]
    return header, index


def entries(data, index, section):
    offset, count, size = index[section]
    return [data[offset + i * size : offset + (i + 1) * size] for i in range(count)]


def chapter_name(index):
    return "all" if index == asm.ALL_CHAPTERS else f"P{index}"


def disassemble(data):
    header, index = read_package(data)
    crc_ok = (asm.zlib.crc32(data[16 : header["total_size"]]) & 0xFFFFFFFF) == header["crc32"]
    out = [
        f"; SBBP isa {header['isa_major']}.{header['isa_minor']} api_level "
        f"{header['api_level']}, {header['total_size']} bytes, crc32 "
        f"0x{header['crc32']:08X} ({'ok' if crc_ok else 'WRONG'})"
    ]
    if header["isa_major"] != isa_table.ISA_MAJOR:
        out.append(f".header isa_major {header['isa_major']}")
    if header["isa_minor"] != isa_table.ISA_MINOR:
        out.append(f".header isa_minor {header['isa_minor']}")
    if header["api_level"] != isa_table.API_LEVEL:
        out.append(f".header api_level {header['api_level']}")
    if not crc_ok:
        out.append(".header bad_crc")
    for i, e in enumerate(entries(data, index, 2)):
        ctype, value = struct.unpack("<B3xI", e)
        if ctype == 0:
            out.append(f".const C{i} int {struct.unpack('<i', e[4:])[0]}")
        else:
            out.append(f".const C{i} real {struct.unpack('<f', e[4:])[0]!r}")
    for i, e in enumerate(entries(data, index, 3)):
        size, flags = struct.unpack("<IB3x", e)
        out.append(f".buffer B{i} {size}" + (" big" if flags & 1 else ""))
    for i, e in enumerate(entries(data, index, 4)):
        net, kind, fmt, unit, owner, period, flags, policy = struct.unpack("<HBBHHHBB", e)
        owner_text = "other" if owner == asm.ALL_CHAPTERS else f"P{owner}"
        options = (" shared" if flags & 1 else "") + (" writable" if flags & 2 else "")
        options += f" {POLICY_NAMES.get(policy, 'drop_oldest')}" if policy else ""
        out.append(
            f".topic T{i} 0x{net:04X} {KIND_NAMES[kind]} {FORMAT_NAMES[fmt]} "
            f"{unit} {owner_text} {period}{options}"
        )
    for e in entries(data, index, 5):
        rtype, a, b, chapter = struct.unpack("<BBHH2x", e)
        name = RESOURCE_NAMES.get(rtype, str(rtype))
        if name == "row":
            text = f"row {a} {b}"
        elif name == "bus":
            text = f"bus {a} 0x{b:02X}"
        elif name == "subscription":
            text = f"subscription 0x{b:04X}"
        else:
            text = f"pulse {a}"
        out.append(f".resource {text} {chapter_name(chapter)}")
    functions = [struct.unpack("<HHI", e) for e in entries(data, index, 1)]
    code_offset = index[7][0]
    for ci, e in enumerate(entries(data, index, 0)):
        kind, flags, class_id, offset, size, first, count = struct.unpack("<BBHIIHH", e)
        line = f".chapter P{ci} " + ("protothread" if kind == 0 else f"driver {class_id}")
        out.append("")
        out.append(line + (" autostart" if flags & 1 else ""))
        code = data[code_offset + offset : code_offset + offset + size]
        starts = {f[2]: fi for fi, f in enumerate(functions) if f[0] == ci}
        decoded, targets, pos = [], set(), 0
        while pos < len(code):
            op = code[pos]
            if op not in BY_CODE:
                decoded.append((pos, None, [op], 1))
                pos += 1
                continue
            name, kinds = BY_CODE[op]
            size_i = 1 + sum(asm.OPERAND_SIZE[k] for k in kinds)
            if pos + size_i > len(code):
                decoded.append((pos, None, list(code[pos:]), len(code) - pos))
                break
            values, p = [], pos + 1
            for k in kinds:
                values.append(struct.unpack_from(asm.OPERAND_FORMAT[k], code, p)[0])
                p += asm.OPERAND_SIZE[k]
            if name in asm.JUMPS:
                targets.add(pos + size_i + values[0])
            decoded.append((pos, name, values, size_i))
            pos += size_i
        for pos, name, values, size_i in decoded:
            if pos in starts:
                out.append(f".function F{starts[pos]}")
            if pos in targets and pos not in starts:
                out.append(f"L{pos}:")
            if name is None:
                out.append("    .bytes " + " ".join(f"0x{b:02X}" for b in values))
                continue
            if name in asm.JUMPS:
                target = pos + size_i + values[0]
                label = (
                    f"F{starts[target]}"
                    if target in starts
                    else f"L{target}" if 0 <= target < len(code) else str(values[0])
                )
                out.append(f"    {name} {label}")
            elif name == "SYSCALL":
                out.append(f"    SYSCALL {SERVICE_NAMES.get(values[0], values[0])}")
            elif name == "PUSH_F32":
                out.append(f"    PUSH_F32 {values[0]!r}")
            else:
                out.append("    " + " ".join([name] + [str(v) for v in values]))
        for target in sorted(t for t in targets if t == len(code)):
            out.append(f"L{target}:")
    for e in entries(data, index, 6):
        chapter, command = struct.unpack("<HH", e)
        out.append(f".command P{chapter} {command}")
    return "\n".join(out) + "\n"


def main(argv=None):
    argv = sys.argv[1:] if argv is None else argv
    if len(argv) != 1:
        print("usage: disasm.py <in.sbp>")
        return 1
    try:
        print(disassemble(pathlib.Path(argv[0]).read_bytes()), end="")
    except ValueError as exc:
        print(f"{argv[0]}: {exc}")
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
