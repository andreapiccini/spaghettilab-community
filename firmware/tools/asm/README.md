# Test package assembler (`.sbs` -> `.sbp`)

Backlog: VM-00. Writes packages in the format of manual 7.7
"dati_7_codifica_bytecode" (isa 1.0) from a small text language, for the
tests of the interpreter, the loader and the drivers, until Flow's compiler
exists. It does **not** verify the program (the board does, PRG-02): numeric
operands are written as given, so broken packages can be built on purpose.

```sh
python3 tools/gen/gen_definitions.py --out lib/generated --no-nanopb  # once: isa_table.py
python3 tools/asm/asm.py prog.sbs -o prog.sbp [--map prog.map] [--c-array name [--c-out prog.h]]
python3 tools/asm/disasm.py prog.sbp      # output assembles again into the same bytes
python3 -m unittest discover -s tools/asm # tests (also run by ctest as asm_tests)
```

In CMake tests: `sbb_test_program(<test> <file.sbs>)` (test/CMakeLists.txt)
assembles the file into `<build>/test/programs/<file>_sbp.h` with an array
named after the file (`counter.sbs` -> `counter_sbp.h`, `counter_sbp`) and adds that folder to the
include path of `test_<test>`.

## Syntax

One statement per line; `;` starts a comment. Numbers: decimal, `0x..`,
negative, or a character `'A'`. Names are identifiers.

| Statement | Meaning (section of the package) |
|-----------|----------------------------------|
| `.chapter NAME protothread [autostart]` | new chapter (0); following code belongs to it |
| `.chapter NAME driver CLASS_ID [autostart]` | driver chapter |
| `.function NAME` | function (1) starting here in the current chapter; `CALL NAME` |
| `.const NAME int|real VALUE` | constant (2); `PUSH_K NAME` |
| `.buffer NAME SIZE [big]` | buffer (3); `PUSH_B NAME` |
| `.topic NAME NETWORK value|event int|real|bytes UNIT OWNER PERIOD_MS [shared] [writable] [drop_oldest|drop_newest|count]` | declared topic (4). UNIT = name of `definitions/system.yaml` or number; OWNER = chapter name or `other` |
| `.resource row ROW MODE [CHAPTER]` | MODE = free, power, ground, input, output, net or number |
| `.resource bus BUS ADDRESS [CHAPTER]` | BUS = i2c_internal, i2c_user, spi_exp, uart_exp or number |
| `.resource subscription TOPIC [CHAPTER]` | TOPIC = topic name or network number |
| `.resource pulse ROW [CHAPTER]` | resources (5); no CHAPTER or `all` = every chapter |
| `.command CHAPTER COMMAND` | driver command (6) |
| `.header isa_major|isa_minor|api_level VALUE` · `.header bad_crc` | wrong headers for verification tests |
| `.bytes B1 B2 ...` | raw bytes in the code (invalid codes for tests) |
| `label:` | position in the current chapter (labels are per chapter) |
| `INSTRUCTION [operand]` | names of `definitions/isa.yaml` |

Operands: jumps take a label (relative i16 to the next instruction is
computed); `PUSH_K`, `PUSH_B`, `CALL` take a name or an index; `SYSCALL`
takes a service name of `definitions/services.yaml` or an id; `PUSH_I8` /
`PUSH_I32` take a number or a topic name (= its network number).

`--map` writes one line per instruction: `<offset in section 7> <source line>`.
