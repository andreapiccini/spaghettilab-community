"""Tests of the test package assembler. Backlog: VM-00 (acceptance rows)."""
import pathlib
import struct
import sys
import unittest
import zlib

HERE = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import asm  # noqa: E402
import disasm  # noqa: E402

PROGRAMS = HERE.parents[1] / "test" / "programs"


class AsmTest(unittest.TestCase):
    def test_relative_include_and_cycle(self):
        import tempfile
        with tempfile.TemporaryDirectory() as d:
            root = pathlib.Path(d)
            (root / "a.sbs").write_text('.chapter a protothread\n.include b.sbs\n')
            (root / "b.sbs").write_text('HALT\n')
            self.assertEqual(asm.assemble(asm.read_source(root / "a.sbs"))[0],
                             asm.assemble('.chapter a protothread\nHALT\n')[0])
            (root / "b.sbs").write_text('.include a.sbs\n')
            with self.assertRaisesRegex(asm.AsmError, 'recursive include'):
                asm.read_source(root / "a.sbs")

    def test_halt_package(self):
        """Row 1: only HALT in a chapter -> magic SBBP, 1 chapter, right CRC."""
        data, _ = asm.assemble((PROGRAMS / "halt.sbs").read_text())
        self.assertEqual(data[:4], b"SBBP")
        major, minor, api, total, crc = struct.unpack_from("<BBHII", data, 4)
        self.assertEqual((major, minor, api), (1, 0, 1))
        self.assertEqual(total, len(data))
        self.assertEqual(crc, zlib.crc32(data[16:]) & 0xFFFFFFFF)
        offset, count, size = struct.unpack_from("<IHH", data, 16)  # section 0
        self.assertEqual((count, size), (1, 16))
        kind, flags, _, code_offset, code_size, _, _ = struct.unpack_from(
            "<BBHIIHH", data, offset)
        self.assertEqual((kind, flags, code_offset, code_size), (0, 1, 0, 1))
        code_at, code_count, _ = struct.unpack_from("<IHH", data, 16 + 7 * 8)
        self.assertEqual(code_count, 1)
        self.assertEqual(data[code_at], 0x56)  # HALT

    def test_unknown_label_reports_line(self):
        """Row 2: jump to a missing label -> error with the line number."""
        source = ".chapter main protothread\n    NOP\n    JMP nowhere\n"
        with self.assertRaises(asm.AsmError) as ctx:
            asm.assemble(source)
        self.assertEqual(ctx.exception.line, 3)
        self.assertIn("nowhere", str(ctx.exception))

    def test_roundtrip_counter(self):
        """Row 3: test program -> asm -> disasm -> same instructions (bytes)."""
        data, _ = asm.assemble((PROGRAMS / "counter.sbs").read_text())
        again, _ = asm.assemble(disasm.disassemble(data))
        self.assertEqual(data, again)

    def test_relative_jump_and_sections(self):
        source = """
.const k real 1.5
.buffer b 16 big
.topic t 0x0200 event bytes none other 0 shared
.resource row 3 output main
.resource subscription t
.chapter main protothread
    PUSH_K k
top:
    YIELD
    JNZ top
    CALL f
    HALT
.function f
    RET
.chapter drv driver 7
    HALT
.command drv 2
"""
        data, line_map = asm.assemble(source)
        code_at = struct.unpack_from("<I", data, 16 + 7 * 8)[0]
        # PUSH_K (3) YIELD (1) JNZ (3): offset 4 jumps back to 3 -> -4
        self.assertEqual(data[code_at + 4], 0x52)
        self.assertEqual(struct.unpack_from("<h", data, code_at + 5)[0], -4)
        self.assertEqual(len(line_map), 7)
        again, _ = asm.assemble(disasm.disassemble(data))
        self.assertEqual(data, again)

    def test_errors(self):
        for source, line in [("NOP\n", 1),
                             (".chapter a protothread\n FOO\n", 2),
                             (".chapter a protothread\n PUSH_I8 300\n", 2),
                             (".chapter a protothread\n x:\n x:\n", 3)]:
            with self.assertRaises(asm.AsmError) as ctx:
                asm.assemble(source)
            self.assertEqual(ctx.exception.line, line, source)


if __name__ == "__main__":
    unittest.main()
