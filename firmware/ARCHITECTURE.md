# Backbone firmware architecture (ESP-IDF): HAL and App blocks, execution model and dual core

_High-level architecture of the next Backbone firmware, based on ESP-IDF. All sections are agreed at block level; function-level details and numbers are fixed later, in the implementation issues and in the spikes. Convention: protocols and groups of items are described with tables._

Section numbers (§0, §1, …) are referenced by the implementation issues on GitHub (label `firmware`, one milestone per step of the implementation path). Each section has a stable anchor (`#s0`, `#s1`, …). The [Definition of Done](#dod) at the end applies to every issue.

<a id="decisions"></a>
## Decision summary

| Topic | Decision | Section |
|---|---|---|
| Platform | ESP-IDF; Zephyr, AMP and mixed solutions were discarded | §3 |
| Structure | two layers: HAL + App | §1, §2 |
| Cores | split by trust: core 0 = system and hardware owner, core 1 = user code only | §3 |
| User execution | VM protothreads in a single task; continuous loop, absolute wake-up time in µs, forced yield every N instructions, PLC-style process image, interrupts only for hardware events | §2 (A7) |
| Signal generator | no hardware change for now; uses: debugging and reference voltages; DC/slow mode (PDM) + square wave (LEDC/MCPWM) | §2 (A4c) |
| VM | our own, stack-based, small core + `CALL`; grows only by addition; v1 limits agreed | §7 |
| Ways to program | 4 ways on the same API, generated from a single file | §8 |
| VM debugging | breakpoints, single step, live variables, also in the digital twin | §9 |
| Logging | tokenized records, PSRAM, black box in `noinit` RAM, flash only after a crash | §10 |
| HAL | agreed at family level; details later | §12 |
| Drivers | nameplate (data) + handbook (4 phases); native drivers look like user drivers from outside | §13 |
| Signals and events | local publish/subscribe bus with values and events, Qt signal/slot style, 1:1 Cyphal bridge | §14 |
| Protocol | rows and matrix live inside the program; a separate command only for manual/test mode; no nonce on USB/CAN, optional `security` field for the future | §15 |
| Advanced debugging | conditional breakpoints evaluated on the board, watchpoints on signals, hit-count and log-only breakpoints | §9 |
| Rows | break-before-make, per-row state machine (FREE, POWER, GROUND, MCU, CONNECTED, FAULT), rules R1-R11, rows powered one at a time | §16 |
| LED colors | FREE dim white, FAULT blinking orange, nets share a color; everything customizable in Flow; rainbow when nothing is set; adjustable LED current cap | §16, §17 |
| Boot and modes | NORMAL, IDLE, SAFE, FAULT, RECOVERY, BOOTLOADER; no button; powered without a PC, the last program restarts | §17 |
| Current limits | never lock the board up: PC USB2 ~300 mA, USB3 ~700 mA, power supply ~1.7 A below the SY6280; 3.3 V max ~1.2 A | §17 |
| Instruments | current draw test, multimeter, oscilloscope, logic analyzer (external signals too); triggers from rows, signals, events, logs, breakpoints | §18 |
| Wi-Fi / BLE | off in v1; BLE for Flow in v1.x; MQTT in v2; never OTA | §19 |
| Cyphal | 1 Mbit/s (or 500k), up to 32 boards, unique ID = eFuse MAC, plug-and-play node-ID, `Value`/`Event`/`Tunnel` types | §20 |
| Native mode | Arduino/PlatformIO package, core 0 started before `setup()`, declared guarantees | §21 |
| NVS, tests, spikes | keys grouped with a whitelist for Flow; tests on PC, WASM, board and bench; measurable targets | §22, §23 |
| Hardware | VPORT_SEL note fixed (IO12); TODO: read the USB-C CC pins in the next revision | §17 |

<a id="s0"></a>
## 0. Principles

| # | Principle | What it means |
|---|---|---|
| 1 | The user program is neither native code nor a task | bytecode run by a VM in protothreads inside **one** task: no task created, no allocation, no time stolen from critical parts |
| 2 | No blocking operation in the VM | a wait or a bus transaction suspends only the protothread that asked for it; the Bus Manager does the work asynchronously |
| 3 | Two cores split by trust | core 0: safety, rows, matrix, generator, communication; core 1: VM, drivers, user buses |
| 4 | Safety at the lowest level | the INA226 ALERT turns the ports off from an IRAM interrupt, before any logic |
| 5 | Minimal FreeRTOS | few fixed tasks created at startup, static memory, each pinned to a core; no malloc after startup |

<a id="s1"></a>
## 1. HAL blocks (overview; families and functions in §12)

| Block | Content | Notes |
|---|---|---|
| H1 Time and timers | time in µs, hardware timers, callbacks | 64-bit clock for protothread wake-ups |
| H2 GPIO + matrix | pin mode, read/write, interrupts, route a peripheral to a pin | used by the Pin Router |
| H3 ADC | reading in mV | ADC2 unusable while Wi-Fi is on |
| H4 PWM | LEDC channels | servo, dimmer, buzzer, square wave |
| H5 I²C ×2 | asynchronous transactions | on-board I2C0 (core 0), user I2C1 (core 1) |
| H6 SPI + DMA | asynchronous transactions | display, SD |
| H7 UART | RX/TX ring buffers | |
| H8 RMT | hardware-timed pulses | WS2812, 1-Wire, DHT without CPU |
| H9 TWAI | CAN frames, filters | Cyphal |
| H10 USB CDC | byte stream with Flow | |
| H11 Storage | NVS and LittleFS | writes to flash: see §4 |
| H12 OS shim | static tasks, queues, notifications, critical sections | the only place that knows FreeRTOS |
| H13 PDM / sigma-delta output | level or samples towards IO40 | signal generator |

Rule: bus functions are **non-blocking** (start + callback); blocking versions exist only for startup and tests.

<a id="s2"></a>
## 2. App blocks

### Hardware owner (core 0)

| Block | Contains | Talks to | How it works |
|---|---|---|---|
| A1 Safety Supervisor | current limits, row interlocks, timeouts, fault states, short-circuit diagnosis | ALERT ISR, Row Engine, matrix, BSP, signal table | highest-priority task on core 0, **above** Wi-Fi/BLE, 1 ms cycle; approves or rejects every requested state; on a fault, puts rows in Fault and notifies |
| A2 ALERT ISR (IRAM) | fast shutdown path | INA226 (IO36), SY6280 EN (IO34), Supervisor | ALERT → IO34 low within µs → notify the Supervisor; works during flash writes too |
| A2b Second-level defenses | core 1 watch, watchdog | VM, BSP | if the VM heartbeat stops: VM stopped, user rows in a safe state, event to Flow. Hardware watchdog → reset; at startup ports off and matrix open (EN pulled down, CH446Q RST high) |
| A3 Row Engine | desired and applied state of the 16 rows (Free, Power, Ground, MCU with function, Fault) | Session, VM (via queues), Supervisor, BSP, Pin Router, matrix, LEDs | applies one row at a time, checks the current delta, returns applied state + diagnosis |
| A4 Pin Router | pin owner registry | Row Engine, HAL GPIO | connects a function (input, output, ADC, PWM, SDA, SCL, TX, RX, RMT) to the row GPIO |
| A4b Connection matrix | net map (which rows are joined on which bus) | Row Engine, Supervisor, BSP | see table below |
| A4c Signal generator | waveform, frequency, amplitude, offset | Row Engine (via matrix, bus Y7), HAL PDM/PWM | see table below |

**Connection matrix (`wire-matrix` branch)**

| Item | Value |
|---|---|
| Hardware | 2 × CH446Q, 16 port lines (PORT_A0-A7, UP1-UP8) × 8 internal buses; Y7 = generator bus |
| Control | serial through TCA9555 U77 (0x21: RST, DAT, CS/CK, STB); slow (milliseconds), fine because connections rarely change |
| Limits | ~120-185 Ω per switch (two per row-to-row connection), ~25 pF per port, 15 mA per switch, 100 mA total, −3 dB bandwidth 50 MHz into 3 kΩ |
| Safety rule | a net may have **at most one driver** (VPORT, GND, GPIO output, generator); never join nets at different levels |

**Signal generator**

| Item | Value |
|---|---|
| Hardware | IO40 sigma-delta/PDM → double RC (3.6 kΩ / 10 nF, fc ~4.4 kHz) → LMV321 → 33 Ω → bus Y7 |
| Current bandwidth | ~1 kHz clean; the LMV321 (1 MHz GBW, ~1 V/µs) limits 5 Vpp sine waves to ~60 kHz |
| v1 modes (decided) | DC/slow via PDM on Y7; square wave/PWM via LEDC/MCPWM on a GPIO (up to a few MHz, through the row's 330 Ω) |
| Uses (decided) | debugging and reference voltages |
| Future (not now) | external DDS (e.g. AD9833) + fast op-amp + reconstruction filter for 100 kHz+ sine waves |
| To decide in the spike | SDM peripheral updated by a timer, or I2S in PDM mode with DMA |
| Safety | reaches the rows only through the matrix: it is a driver like the others, checked by the Supervisor |

### User (core 1)

| Block | Contains | Talks to | How it works |
|---|---|---|---|
| A5 User Bus Manager | one transaction queue per bus (I2C1, SPI, UART, RMT), owners | Driver Manager, VM, HAL | serializes access, uses DMA, per-transaction timeout; on completion wakes whoever was waiting. Nobody touches a bus without going through it |
| A6 Driver Manager | catalog of native drivers + runtime for user drivers | VM, Bus Manager, core 0 (rows), signal table | every driver is a protothread (C in pt.h style, or bytecode) with the phases of §13 |
| A7 VM and scheduler | interpreter, up to 32 protothreads with preallocated context, program slot A (active) and B (incoming) | signal table, Driver Manager, core 0 (via queues) | see table below |

**How the VM runs (agreed)**

| Aspect | Choice |
|---|---|
| Cycle | continuous loop at the lowest priority on core 1; visits protothreads in turn |
| Waits | **absolute** wake-up time in µs (64-bit timer); the loop runs a protothread as soon as `now ≥ wake-up` |
| Fairness | every protothread yields after N instructions: an infinite loop does not block the others |
| Data consistency | process image: inputs and signals sampled at the start of a round, outputs applied at the end |
| Interrupts | hardware events only (edges, DMA done): they raise the "protothread ready" flag |
| New program | A/B slot swap between two rounds: loading stops nothing |
| Precision | µs resolution, realistic accuracy of tens of µs (to be measured); for tighter timing, hardware primitives (RMT, LEDC, timers) |

### Communication and services (core 0)

| Block | What it does |
|---|---|
| A8 USB Link | COBS framing, CRC, RX/TX queues |
| A9 Protocol Session | decodes protobuf (nanopb) and dispatches to the blocks; replies with state and errors (§15) |
| A10 Program Loader + Verifier | receives the program in chunks, verifies everything before running it (CRC, versions, jumps, stack, types, resources), puts it in slot B, saves it to LittleFS, requests the swap |
| A11 Settings and storage | validates and saves entries in NVS; the only task that writes to flash |
| A12 Cyphal node | libcanard on TWAI: heartbeat, node ID, topic ↔ subject bridge (§14) |
| A13 Telemetry, logs, health | Log task (§10), task watchdog, status to Flow |
| A14 LED Renderer | row state and faults on the 16 WS2812 via RMT, ~30 Hz |
| A15 Wi-Fi / BLE | later, optional services |

### Shared between cores

| Block | What it does |
|---|---|
| A16 Signal table | local publish/subscribe bus (§14); read/write without blocking locks |
| A17 Inter-core queues | SPSC queues: requests core 1 → core 0, events core 0 → core 1; core 1 never waits |
| A18 Board BSP | portable C on top of the HAL, used by core 0: TCA9555 ×2 (rows), TCA9555 U77 + CH446Q ×2 (matrix), INA226, SY6280 EN, VPORT_SEL, row ↔ GPIO/ADC map |

<a id="s3"></a>
## 3. Use of the two cores (split by trust, agreed)

| | Core 0 · system | Core 1 · user |
|---|---|---|
| Role | hardware owner and communication | user code only |
| Tasks (high → low priority) | Safety (above Wi-Fi/BLE), Row Engine + matrix + generator, Wi-Fi/BLE, USB + Session, Cyphal, Storage, Log/Telemetry, LED | User Bus Manager, Driver Manager, VM (continuous loop) |
| Interrupts | INA226 ALERT (IRAM), USB, TWAI, Wi-Fi | pin edges, DMA and user buses |
| Buses | on-board I2C0 (TCA9555, INA226, matrix) | user I2C1, SPI, UART, RMT |

Why: everything that can damage the hardware lives together on core 0 and is checked synchronously; the user can only request a desired state through the queues. Configuration requests are rare, so the hop between cores is not noticeable.

<a id="s3b"></a>
## 3b. Path of a sensor (e.g. DHT22 on rows 4-7)

| Step | Where | What happens |
|---|---|---|
| 1 | Flow | the user drags in the DHT22; Flow generates a program with rows (4 VPORT, 5 DHT bus, 7 GND, matrix if needed) and a driver instance ("dht22 on row 5, every 2 s → topic 3") |
| 2 | Core 0 | Session → Program Loader verifies → Supervisor approves → Row Engine applies rows and matrix |
| 3 | Core 1 | the Driver Manager starts the driver protothread (native or bytecode) |
| 4 | Core 1 | the driver asks the Bus Manager (RMT) for the transaction; it checks row and bus and calls the HAL; the protothread sleeps until the result |
| 5 | Core 1 | the driver decodes and publishes the temperature on topic 3 |
| 6 | Both | user blocks read topic 3; telemetry sends it to Flow |

Rule: user protothreads never call the HAL. They use the API (§7) or, in user drivers, the bus primitives that go through the Bus Manager.

<a id="s4"></a>
## 4. Delicate points

| Point | Risk | Mitigation |
|---|---|---|
| Flash writes | they suspend the cache of both cores for a few ms; quad PSRAM shares the bus | critical path in IRAM, critical data in internal SRAM, flash written only by the Storage task at chosen moments; measure the jitter in the spike |
| Firmware-only ALERT | shutdown depends on the firmware | next revision: ALERT also wired directly to the SY6280 EN |
| VM budget | N instructions per turn and limits to be tuned | measurements in the spike |
| Simulator | WASM has a single thread | protothreads and Bus Manager must also work without a second core |

<a id="s5"></a>
## 5. Implementation order

| # | Phase | Content |
|---|---|---|
| 1 | Skeleton | ESP-IDF project, empty HAL, `hal_sim`, build and tests in CI, memory measurements |
| 2 | Safety | BSP, ALERT ISR, Safety Supervisor, short-circuit tests on the first board batch |
| 3 | Rows | Row Engine, Pin Router, matrix, generator, LEDs, debug shell over USB |
| 4 | Communication | COBS link, protobuf Session, NVS settings, Flow driving the rows |
| 5 | VM | ISA v1, protothreads, verifier, debugging; same tests on the board and on `hal_sim` |
| 6 | Buses and drivers | Bus Manager, first native drivers (button, LED, servo, DHT22, one I²C sensor) |
| 7 | Persistent programs | A/B slots, LittleFS, autostart |
| 8 | User drivers | bus primitives in bytecode, first block-based driver |
| 9 | Multiple boards | Cyphal, topic bridge, shared clock |
| 9b | Instruments | multimeter, current draw test, oscilloscope, logic analyzer, extended triggers |
| 9c | Native mode | Arduino/PlatformIO package and Backbone library |
| 10 | Optional services | Wi-Fi/BLE, MQTT bridge |

<a id="s6"></a>
## 6. Specific questions

| # | Question | Status |
|---|---|---|
| 1 | User functions as protothreads? | decided: yes |
| 2 | 1 ms tick? | superseded: continuous loop with µs wake-ups |
| 3 | Other on-board devices on I2C0 besides TCA9555 ×2, TCA9555 U77 (matrix), INA226? | to be checked on the final schematic |
| 4 | LED Renderer on core 0? | decided: yes |
| 5 | ALERT also wired directly to the SY6280 EN in the next revision? | open (hardware) |

<a id="s7"></a>
## 7. VM: types, instructions and API v1 (agreed)

A minimal set that grows **only by addition**. MicroPython possibly after launch, as an expert mode.

### Types

| Type | Use | Notes |
|---|---|---|
| `int` (i32) | integers, booleans (0/1), rows, ids | |
| `float` (f32) | measurements, calculations | |
| `buf` | reference to a fixed-size byte buffer declared in the program | bus data, text; constant strings are read-only `buf` |

No dynamic memory and no variable strings in v1. Typed instructions (`ADD_I` / `ADD_F`): types are checked by the verifier.

### v1 instructions (1-byte opcodes)

| Group | Instructions |
|---|---|
| Constants and stack | `NOP` `PUSH_I8` `PUSH_I32` `PUSH_F32` `PUSH_K` `DUP` `DROP` `SWAP` |
| Variables | `LOAD_L` `STORE_L` (locals) · `LOAD_G` `STORE_G` (globals) |
| Integers | `ADD_I` `SUB_I` `MUL_I` `DIV_I` `MOD_I` `NEG_I` |
| Float | `ADD_F` `SUB_F` `MUL_F` `DIV_F` `NEG_F` · `I2F` `F2I` |
| Comparisons | `EQ_I` `NE_I` `LT_I` `LE_I` · `EQ_F` `NE_F` `LT_F` `LE_F` (greater-than = swap operands) |
| Bits | `AND` `OR` `XOR` `NOT` `SHL` `SHR` |
| Buffers | `BUF_GET` `BUF_SET` `BUF_LEN` |
| Control | `JMP` `JZ` `JNZ` · `CALL` `RET` · `YIELD` · `HALT` |
| Native | `NATIVE id` |

### Opcode space

| Range | Use |
|---|---|
| `0x00-0x7F` | core (v1 uses ~50) |
| `0x80-0xEF` | reserved for future versions |
| `0xF0-0xFE` | experimental |
| `0xFF` | prefix for 2-byte opcodes |

### Runtime errors

| Error | Effect |
|---|---|
| division by zero, buffer index out of range, too many nested `CALL`s | trap: only that protothread stops, the others go on, event to Flow with the position |

### v1 limits (agreed)

| Item | Limit |
|---|---|
| Code | 64 KB per program, for each of slots A/B |
| Protothreads | 32, ~200 B context each |
| Stack / locals | 32 values / 16 per protothread |
| Globals | 256 |
| Fast buffers | 4 KB in internal SRAM |
| Large buffers | declared in the program, in PSRAM at startup (up to ~1 MB) |
| Heavy streams | display, SD, audio: native drivers with DMA |
| Numbers | 32 bit only; time counters compared by difference (handles wrap-around) |

### Isolation between protothreads (agreed)

| Mechanism | Effect |
|---|---|
| One code chapter per protothread (+ declared shared functions) | boundaries written in the header |
| Fixed-target jumps only | `JMP/JZ/JNZ` with the offset in the instruction, `CALL` with an index into the function table; the verifier checks every jump at load time |
| Separate return stack, managed by the VM | bytecode can neither read nor modify return addresses |
| Stack and locals in the protothread context | maximum depth computed by the verifier |
| Runtime checks | indexes, division by zero, nesting → trap |
| No pointers | access only to locals, globals and buffers by index |

### API v1 (`NATIVE id`, 16-bit id, one family every 256)

| Family | id | Functions |
|---|---|---|
| Time | `0x00xx` | `wait_us(n)` `wait_ms(n)` `now_ms()` `now_us()` |
| Signals and events | `0x01xx` | `read_signal_i/f(id)` `write_signal_i/f(id, v)` `wait_signal(id)` `emit(id, value)` `wait_event(id)` |
| I/O | `0x02xx` | `output(row, v)` `input(row)` `adc_mv(row)` `pwm(row, hz, permille)` `wait_edge(row, type, timeout)` `generator_dc(mv)` `generator_square(hz, permille)` |
| Drivers | `0x03xx` | `driver_command(instance, cmd, arg, buf)` → result of the declared type |
| Buses (user drivers) | `0x04xx` | `i2c_xfer(bus, addr, tx, ntx, rx, nrx)` `spi_xfer(bus, tx, rx, n)` `uart_write(bus, buf, n)` `uart_read(bus, buf, max, timeout)` |
| Buffers | `0x05xx` | `buf_u16` `buf_i16` `buf_set_u16` `crc8` `buf_copy` `format_f` |
| Debug | `0x06xx` | `log_i(v)` `log_f(v)` `log_text(buf)` |

Functions that wait are pseudo-blocking (they suspend only the caller). Sensors are not read with a call: the driver publishes on topics and the program reads them.

### Program format

| Section | Content |
|---|---|
| Header | magic, `isa` major.minor, `api_level`, CRC |
| Protothreads | entry, code chapter, context size |
| Constants and buffers | values, strings, buffer sizes |
| Declared resources | rows and matrix, buses, topics, driver instances, subscriptions |
| Code | bytecode |

### Evolution rules

| # | Rule |
|---|---|
| 1 | A published opcode or API id never changes meaning and is never reused; to change something, a new number is added |
| 2 | New opcodes → `isa` minor +1; new API functions → `api_level` +1 |
| 3 | The board accepts a program with the same `isa` major, a minor and `api_level` ≤ its own; otherwise Flow offers a firmware update |
| 4 | The major changes only in exceptional cases; Flow keeps the source blocks and can always recompile |

<a id="s8"></a>
## 8. Ways to program the board (agreed)

A single source file describes the API and generates: the `NATIVE` table, Flow blocks, Arduino/C headers, autocompletion.

| # | Way | How it runs | Reflash |
|---|---|---|---|
| 1 | Blocks in Flow (v1) | bytecode | no |
| 2 | Reduced Arduino-style C in Flow (maybe reduced Python later) | bytecode via an IR shared with the blocks | no |
| 3 | "SpaghettiLAB" VS Code extension + PlatformIO | reduced C → bytecode, or native C/C++ | native only |
| 4 | Arduino IDE (board package + Backbone library) | native: the library starts core 0, `setup()`/`loop()` on core 1; Arduino sensor libraries usable | yes |

Notes: the native driver catalog in Flow may include popular Arduino libraries (licenses to be checked). We do not intercept or convert Arduino packages.

<a id="s9"></a>
## 9. VM debugging (agreed)

| Feature | Description |
|---|---|
| Identifiers | protothreads `pt` 0..31 assigned by the compiler; a location = `pt` + bytecode offset; every breakpoint has a `bp` id returned by the board |
| Source map | the offset ↔ block/line mapping stays in Flow; the board does not know it |
| Breakpoints | per protothread, on a block or a source line |
| Single step | run one instruction/block at a time |
| Live variables | locals, globals, topics |
| Errors | with the block or line that caused them |
| Where | the same on the board and in the digital twin |

**Breakpoint types.** Conditions are evaluated **on the board**, so the program is not slowed down by round trips with Flow: Flow compiles the condition into a small **read-only** bytecode (it can read variables, topics and constants; it cannot write or call the API).

| Type | Example | Evaluated where |
|---|---|---|
| Simple | stop here | board |
| Conditional | stop here if `X > 25` | board (condition bytecode) |
| Signal comparison | stop here if `temperature > threshold` | board |
| Hit count | stop at the 10th pass | board |
| Signal watchpoint | stop when `humidity` changes or exceeds 80, wherever the program is | board (checked when the topic is published) |
| Log only | does not stop: logs the chosen values and goes on | board |

<a id="s10"></a>
## 10. Logs and signal recorder (agreed)

**Record**

| Field | Content |
|---|---|
| Time | µs since boot + boot counter (Flow converts to date and time) |
| Level | see below |
| Source | system block, or protothread + bytecode position |
| Message | numeric id + 1-2 arguments; the text lives in the Flow dictionary generated at build time |
| Size | ~12-16 bytes |

**Levels**

| Level | Use |
|---|---|
| ERROR | something is not working (fault, trap, missing sensor) |
| WARNING | abnormal but handled situation (N lost, retry) |
| INFO | important normal events (program started) |
| DEBUG | detail for development |

Per-source filter set from Flow and saved in NVS; rate limit per source.

**Where they live and where they go**

| Destination | What | When |
|---|---|---|
| Log book (PSRAM) | all enabled levels, lock-free ring per core | always |
| Signal recorder (PSRAM) | topic values over time, for charts | always, if enabled |
| Black box (internal `noinit` RAM) | last ~200 records | survives a reset |
| USB → Flow | all enabled levels | live, when connected |
| Cyphal → master | ERROR only | always |
| Flash | black box + reset reason | only on reboot after a crash or watchdog (never in the panic handler) |
| ESP-IDF core dump | optional | dedicated partition |

**Cost**

| Case | Cost |
|---|---|
| Log not called | zero |
| Level off | ~20 ns |
| Log written | ~1 µs on the writing core; no waiting; if the ring is full, "N lost" |
| Effect on delays | no drift: wake-ups use absolute times; Flow warns about logs in very fast loops |

<a id="s11"></a>
## 11. Status of the topics

| # | Topic | Status |
|---|---|---|
| 1 | HAL interface | families agreed (§12); function-by-function detail to do |
| 2 | Driver model | agreed (§13) |
| 3 | Flow ↔ board protocol | agreed (§15); `.proto` file to write |
| 4 | Cyphal, Wi-Fi, BLE | agreed (§19, §20); DSDL to write |
| 5 | Rows, Supervisor, boot, limits | agreed (§16, §17) |
| 6 | Instruments | agreed (§18) |
| 7 | Native mode | agreed (§21) |
| 8 | NVS keys | initial list agreed (§22) |
| 9 | Tests and spikes | agreed (§23) |

<a id="s12"></a>
## 12. HAL interface (agreed at family level)

Analogy: the HAL is the **wall socket**: the App plugs in without knowing how the wires run; when the microcontroller changes, the wiring is redone and the sockets stay the same.

| Rule | Detail |
|---|---|
| Per peripheral, not per chip | pin = microcontroller GPIO; the row ↔ GPIO map lives in the BSP |
| Asynchronous | long operations start and then call a callback, which wakes only whoever was waiting; blocking versions only for startup and tests |
| A single error type | `hal_err_t`, no ESP-IDF types in the headers |
| No allocations | after startup |

| Family | Functions |
|---|---|
| `hal_time` | `now_us()` (64 bit) · `timer_start` · `timer_stop` · `delay_us` (startup only) |
| `hal_gpio` | `config(pin, mode, pull)` · `write` · `read` · `irq(pin, edge, cb)` · `route(pin, peripheral signal)` |
| `hal_adc` | `read_mv(pin)` |
| `hal_pwm` | `start(pin, hz, duty)` · `set_duty` · `stop` |
| `hal_i2c` | `open(port, sda, scl, hz)` · `xfer_async(port, addr, tx, ntx, rx, nrx, cb)` |
| `hal_spi` | `open(host, pins, hz, mode)` · `xfer_async(host, cs, tx, rx, n, cb)` |
| `hal_uart` | `open(port, tx, rx, baud)` · `write_async` · `read` · `on_rx(cb)` |
| `hal_pulse` (RMT) | `send(pin, sequence, cb)` · `capture(pin, timeout, cb)` |
| `hal_wave` | `pdm_level(pin, value)` |
| `hal_can` | `open(bitrate, filters)` · `send(frame)` · `on_rx(cb)` |
| `hal_usb` | `write(buf, n)` · `on_rx(cb)` · `connected()` |
| `hal_store` | `kv_get/kv_set` (NVS) · `file_*` (LittleFS); Storage task only |
| `hal_os` | `task_static(fn, core, priority, stack)` · SPSC queue · `notify/wait` · critical section · `core_id()` |
| `hal_sys` | `reset_reason()` · `reboot()` · `watchdog_feed()` · `noinit` RAM · `psram_alloc` (startup only) · `unique_id()` |

<a id="s13"></a>
## 13. Driver model (agreed)

Analogy: a driver is an **appliance** with a **nameplate** (what it needs and what it produces) and a **handbook** of fixed functions; the Driver Manager is the electrician who wires it in.

**Nameplate (descriptor, one file per driver)**: firmware, Flow blocks and simulator model are generated from it.

| Field | Example |
|---|---|
| id and version | `dht22` v2 |
| Pins | VCC power 3.3-5 V, DATA bus, NC free, GND ground |
| Max current | 2.5 mA |
| Resource | RMT on a row (or I²C with address, SPI, UART, GPIO, ADC) |
| Published signals | `temperature` °C float 2 s · `humidity` % float 2 s |
| Commands | name, arguments, **return type** |
| Parameters | period, address, scale… |

**Handbook (4 phases, every driver is a protothread)**

| Phase | What it does |
|---|---|
| `init` | checks that the device answers and configures it |
| `run` | loop read → process → publish → wait |
| `command` | runs `driver_command` requests; the single reply goes back to the caller (stack or declared buffer, pseudo-blocking wait) |
| `stop` | releases everything |

**States and rules**

| Item | Rule |
|---|---|
| Lifecycle | declared in the program → rows from core 0, buses from the Bus Manager → `init` → `run` → `stop` on program change |
| Fault | device missing: FAULT state, signals invalid, retries at growing intervals, event to Flow |
| Instances | several instances of the same driver, each with its own context and signals |
| Shared bus | the Bus Manager queues requests; address conflicts rejected at load time |
| Continuous measurements | go to topics, with time and quality (valid, stale, error) |
| Native vs user | same nameplate and phases; native = C in the firmware (fast, DMA), user = bytecode; a mature user driver can become native |

**User drivers guided in Flow**: datasheet → nameplate → blocks with bus primitives → bytecode → debugging → personal or community library, without reflashing.

<a id="s14"></a>
## 14. Signals and events: local publish/subscribe bus (agreed)

uORB-style signal table: 256 topics of ~16 B (4 KB), sized at load time; Flow checks the limits. **Internal topics** with no physical quantity can be created.

**Topic types**

| | Value (state) | Event (Qt signal/slot style) |
|---|---|---|
| Examples | temperature, level of a row, Flow slider | button pressed, threshold exceeded, acquisition done, "start cycle" |
| What counts | the last value | **every** emission |
| Content | value + time + quality | optional payload (int, float, small buffer) + time |
| Delivery | readers find the last one | queue per subscriber (e.g. 8 slots); when full: losses counted and logged |

**Who can subscribe** (subscriptions declared in the program, like Qt `connect`; filters: dead band, max rate, threshold)

| Subscriber | What happens | Speed |
|---|---|---|
| Slot | a program function, run by the subscribed protothread on its turn | VM turn |
| Protothread start | the protothread starts; if already running: ignore, queue or restart (declared) | VM turn |
| Driver command | e.g. "write on the display" | driver turn |
| System action | output on/off, ADC acquisition with DMA, signal snapshot into the recorder, generator on/off, **stop everything**; checked by the Supervisor at load time | µs, without the VM |

**Rules**

| Rule | Detail |
|---|---|
| Priority | system actions before the VM; "stop everything" always first |
| Avalanches | rate limit per event |
| Cycles | Flow rejects A → B → A at compile time |
| Presentation in Flow | as a function: "when X happens, do Y" |

**Cyphal bridge** (core 0)

| Topic role | Effect |
|---|---|
| Local | stays on the board |
| Published | sent as a Cyphal subject (1:1 mapping) |
| Received | comes from another board; transparent for the program |

In the future, an MQTT bridge over Wi-Fi with the same logic.

<a id="s15"></a>
## 15. Flow ↔ board protocol (agreed)

| Rule | Detail |
|---|---|
| Transport | protobuf (nanopb) + COBS over USB CDC |
| Request/response | every Flow request has a number; the response carries the same number |
| Unsolicited notifications | the board sends values, events, logs, faults on its own |
| Destination | optional "board" field: the master forwards via Cyphal, one cable for all boards |
| Rows and matrix | part of the program: "Load" applies rows and code together, verified; separate command only for manual/test mode |
| Large messages | split into chunks (e.g. 512 B) with index and CRC |
| Security | no nonce/freshness on USB nor, for now, on CAN; optional `security` field already reserved and empty on USB; for future Wi-Fi/BLE: pairing + anti-replay counter |

Direction legend: **F→B** Flow to board, **B→F** response, **B⇢F** unsolicited notification.

| Group | Message | Dir. | Main content | Response | When it is used |
|---|---|---|---|---|---|
| Handshake | `Hello` | F→B | Flow protocol version | `Info` | on connection |
| | `Info` | B→F | unique id, hardware and revision, firmware / ISA / API versions, driver catalog with versions, limits (memory, protothreads, topics) | — | response to `Hello` |
| Program | `LoadBegin` | F→B | size, CRC, required ISA/API versions | `Ready` or `Reject` (reason) | when pressing Load |
| | `LoadChunk` | F→B | index, data | `Received` (index) | repeated until the end |
| | `LoadEnd` | F→B | — | `Result`: ok, or error with position and reason | after the last chunk |
| | `Start` / `Stop` | F→B | — | `Status` | Start / Stop buttons |
| | `Status` | B→F, B⇢F | running / stopped / error, active protothreads, VM load | — | on request and when it changes |
| Rows and matrix | `SetRows` | F→B | desired state of rows and connections | `Applied`: state per row + diagnosis (current, rejection reason) | manual/test mode only |
| | `ReadRows` | F→B | — | `Rows`: applied state, matrix nets | breadboard view |
| | `Fault` | B⇢F | row or net, type (overcurrent, conflict, short), measured value | — | as soon as it happens |
| Signals and events | `Subscribe` | F→B | list of topics, max rate, filters | `Result` | Flow charts and panels |
| | `Values` | B⇢F | topic, value, time, quality (batched) | — | per subscription |
| | `Event` | B⇢F | event topic, payload, time | — | when emitted |
| | `Write` | F→B | topic, value | `Result` | Flow sliders, switches |
| | `Emit` | F→B | event topic, payload | `Result` | virtual buttons in Flow |
| | `ReadRecorder` | F→B | topic, time range | `RecordedData` (chunked) | history charts |
| Logs | `Log` | B⇢F | tokenized records (batched), "N lost" | — | continuous when connected |
| | `SetLevels` | F→B | level per source | `Result` | Flow log panel |
| | `ReadBlackBox` | F→B | — | `BlackBox`: last records + last reset reason | after a crash |
| Debugging | `Breakpoint` | F→B | `pt`, offset, type, compiled condition (optional), count | `Result` with the `bp` id assigned by the board | editor in debug mode |
| | `RemoveBreakpoint` | F→B | `bp` id | `Result` | remove a breakpoint |
| | `Watchpoint` | F→B | topic, condition (changes / exceeds / comparison), action (stop or log only) | `Result` with `bp` id | "stop when the temperature exceeds 30" |
| | `Step` / `Continue` / `Pause` | F→B | protothread | `Result` | debug controls |
| | `StoppedAt` | B⇢F | `pt`, offset, reason (`bp` id, watchpoint, step, trap) | — | when a protothread stops |
| | `ReadVariables` | F→B | protothread, list | `Variables`: values | variables window |
| Settings | `ReadSetting` / `WriteSetting` | F→B | key (allowed ones only), value | `Setting` / `Result` | board name, Wi-Fi, preferences |
| | `FactoryReset` | F→B | confirmation | `Result`, then reboot | full reset |
| System | `Ping` | F→B | — | `Pong` (board time) | every few seconds, to know it is alive |
| | `Power` | F→B, B⇢F | VPORT voltage, current, port state | — | power panel |
| | `Reboot` | F→B | normal or safe mode | `Result`, then reboot | maintenance, recovery |
| | `EnterBootloader` | F→B | — | `Result`, then ROM bootloader | firmware update with esptool-js |
| Multiple boards | `Boards` | F→B | — | `BoardList`: id, node, versions, heartbeat state | multi-board system view |
| Generic errors | `Error` | B→F | request number, code, short text | — | invalid or not allowed request |

<a id="s16"></a>
## 16. Rows, matrix and Supervisor rules (agreed)

**Principle: break-before-make and one state machine per row.** Disconnect first, then connect; every row changes state only along the allowed transitions.

**Row states** (always exactly one at a time)

| State | Row MOSFETs | ESP32 GPIO | Default LED color | Example |
|---|---|---|---|---|
| FREE | off | high impedance | **very dim white** (~2 mA per LED: lights all three colors, so a broken LED is visible, but draws little) | unused row |
| POWER | VPORT side on | high impedance | red | VCC of a sensor |
| GROUND | GND side on | high impedance | blue | GND of a sensor |
| MCU (function) | off | input, output, ADC, PWM, I²C, SPI, UART, RMT | green (customizable per function) | DHT22 DATA |
| CONNECTED | off | high impedance, or an MCU function if it is the net driver | **net color**: the same for every row of the same net, different from function colors | two rows joined by the matrix (wire-matrix version) |
| FAULT | off | high impedance | **blinking orange** | short detected |

**Allowed transitions** (✓ direct, F = only through FREE, — not allowed)

| From \ To | FREE | POWER | GROUND | MCU | CONNECTED | FAULT |
|---|---|---|---|---|---|---|
| FREE | | ✓ | ✓ | ✓ | ✓ | ✓ (self-test) |
| POWER | ✓ | | F | F | F | ✓ |
| GROUND | ✓ | F | | F | F | ✓ |
| MCU | ✓ | F | F | ✓ function change (GPIO to input first) | F | ✓ |
| CONNECTED | ✓ | F | F | F | ✓ net change (open the connections first) | ✓ |
| FAULT | ✓ only after confirmation | — | — | — | — | |

**Colors**

| Item | Rule |
|---|---|
| Customization | a "color matrix" in Flow: a color for each base state (free, VCC, GND, MCU, fault), for each MCU function and for connected nets; saved in NVS |
| Connected nets | every net gets a color from the net palette, never the same as a function color |
| No settings and no program | rainbow cycle |

**Supervisor rules**

| # | Rule | When it is checked | If violated |
|---|---|---|---|
| R1 | One row, one state: never MOSFET on and GPIO output together | load | rejected with a reason per row |
| R2 | Never VPORT side and GND side of the same row on together (dead time between off and on) | always, in the BSP | impossible to request |
| R3 | At most **one driver** per net (VPORT, GND, GPIO output, PWM, generator); unlimited inputs | load | rejected |
| R4 | The matrix carries **signals** only: VPORT and GND never go through the matrix (15 mA per switch); every powered row uses its own MOSFET | load | rejected |
| R5 | Compatible voltage: with VPORT at 5 V, no part declared 3.3 V-only on powered rows or in the same net | load (from the nameplates) | rejected |
| R6 | VPORT_SEL changes only with all rows free | apply | the sequence frees the rows first |
| R7 | ADC2 unusable while Wi-Fi is on | load | rejected or another row suggested |
| R8 | Total current below the software limit (below the SY6280's ~1.9 A) | always, 1 ms cycle | power rows off, event |
| R9 | Current delta when a row is powered below threshold | during the sequence | that row goes to FAULT |
| R10 | Sudden overcurrent | ALERT ISR | IO34 low: all ports off within µs, then diagnosis |
| R11 | Core 1 stuck (VM heartbeat stopped) | always | user rows in a safe state |

**Apply sequence** (when a program is loaded or the configuration changes)

| Step | Action | Why |
|---|---|---|
| 1 | Static check (R1-R7) | reject before touching the hardware |
| 2 | Changing rows go to FREE; removed matrix connections are opened | disconnect before reconnecting |
| 3 | If needed, change VPORT_SEL and wait for the voltage to settle | R6 |
| 4 | Turn on the GROUND rows | reference first |
| 5 | Configure the GPIOs of MCU rows as inputs and close the matrix connections | no active drivers while connecting |
| 6 | Turn on the POWER rows **one at a time**, measuring the current delta after each one | R9: tells which row has the problem |
| 7 | Enable outputs, PWM, buses and generator | drivers last |
| 8 | Update the LEDs and reply with applied state + diagnosis | Flow shows the result |

<a id="s17"></a>
## 17. Boot, modes and current limits (agreed)

**Boot sequence**

| Phase | What happens | Row state |
|---|---|---|
| 0 Power-on | hardware: SY6280 EN pulled down (ports off), CH446Q RST high (matrix open), MOSFET gates off at rest | all free, without firmware |
| 1 ESP-IDF start | GPIOs in high impedance | free |
| 2 Safety (core 0) | BSP, INA226 thresholds, ALERT ISR enabled, self-test (INA226, TCA9555, matrix answer) | free |
| 3 Reset reason | reads the reason and the black box; after a crash, saves them to flash | free |
| 4 Repeated crash check | after 3 abnormal resets in a short time, or if Flow requested safe mode for the next boot, the user program is not started | free |
| 5 Last program | if present and valid: the §16 sequence, then the VM starts (also when powered without a PC); otherwise IDLE mode | as per program |

**Modes**

| Mode | When | What it does | How to leave it |
|---|---|---|---|
| NORMAL | a valid program is running | everything active | Flow stops it or loads another program |
| IDLE | no saved program | rows free, USB and Flow active, LEDs in a rainbow cycle | load from Flow |
| SAFE | 3 crashes in a row, or a Flow command for the next boot (the board has no buttons) | no user program, rows free, USB only, logs and black box available | Flow loads a correct program or reboots |
| FAULT | the Supervisor turned rows or ports off | the rest keeps running; faulty rows off (blinking orange) | confirmation from Flow, power cycle, event from another board via Cyphal, or a special "clear fault" function assigned in Flow to a healthy row |
| RECOVERY | self-test failed (e.g. INA226 does not answer) | ports disabled until reboot, USB diagnostics only | reboot or repair |
| BOOTLOADER | `EnterBootloader` from Flow (the board has no buttons) | ROM bootloader, always available | flash the firmware with esptool-js |

**Decisions and hardware checks**

| Topic | Outcome |
|---|---|
| Buttons | the board has none: everything goes through Flow, power cycles, Cyphal or configured rows |
| Powered without a PC | the last loaded program restarts: every successful load is saved automatically, so no `SaveAsDefault` is needed |
| MOSFET gates at rest (checked on the `main` PCB, v3.0) | P-MOS: 100 kΩ pull-up to VPORT (RN1, RN4, RN7, RN10) → off. N-MOS: 4.7 kΩ pull-down to GND (RN2, RN5, RN8, RN11) → off. At power-on the TCA9555 outputs are inputs, so all rows stay free until the firmware drives them |
| Firmware rule for the TCA9555 | the TCA9555 output register starts at 0xFF: **first** write the safe values (P = 1, N = 0), **then** set the pins as outputs. The other way round, all N-MOS (rows to ground) would turn on for an instant |
| Schematic note | an outdated text note in `port-protect.kicad_sch` said "VPORT_SEL on IO40"; the real connection (schematic and PCB) is **IO12**. IO40 is free in v3.0 and used by the generator in `wire-matrix` |

**Current thresholds**

Chain: 5 V USB / 3.3 V buck → TPS2116 (VPORT_SEL on IO12) → SY6280 (hardware limit ~1.9 A, EN on IO34) → 40 mΩ shunt + INA226 (full scale ~2 A, also measures the VPORT voltage, ALERT on IO36) → row MOSFETs.

| Threshold | Proposed value | Checked by | Reason |
|---|---|---|---|
| Total software limit | depends on the source, see the table below (principle: never lock the board up) | Supervisor, 10 ms average | use everything the source can deliver |
| INA226 ALERT (immediate trip) | slightly above the software limit, always below the SY6280 | ISR → IO34 | hard short, shutdown within µs |
| Hardware limit | ~1.9 A (SY6280) | hardware | last line of defense |
| Settling when a row is powered | ignore the first 2 ms, then average between 2 and 5 ms | §16 sequence | module capacitors draw a peak on insertion |
| Allowed delta per row | max current declared in the nameplate + 20% (at least 5 mA); 50 mA without a nameplate | §16 sequence | finds the wrong row |
| Short on a row | delta > 250 mA or VPORT dropping more than 10% | sequence and 1 ms cycle | row to FAULT immediately |
| Matrix | no power through the matrix (R4); GPIOs have 330 Ω in series (≤ 15 mA) | load | 15 mA per switch |
| Caution: generator on Y7 | the LMV321 output has only 33 Ω in series: loads below ~330 Ω exceed the 15 mA of the switch | load (declared load) + hardware note | consider a higher resistor in a future revision |
| LEDs | LED current cap (default 100 mA, adjustable in Flow from 20 to 300 mA) + adjustable brightness; the Renderer estimates the current from the colors and dims if the cap is exceeded | LED Renderer | 16 WS2812 at full white draw almost 1 A |

**Limit by source (on a PC the port maximum, on a power supply slightly below the limiter)**

| Source | How it is detected | VPORT software limit | ALERT |
|---|---|---|---|
| PC, USB 2.0 port (default) | the board is enumerated as a USB device | 500 mA minus the board consumption (~200 mA) → ~300 mA | ~350 mA |
| PC, USB 3 port | declared in Flow | 900 mA minus the board consumption → ~700 mA | ~800 mA |
| Power supply (no PC) | no USB enumeration within a few seconds | ~1.7 A, slightly below the SY6280 (~1.9 A), which stays the last resort | ~1.8 A |
| Power supply declared in Flow | NVS setting | the declared value, max ~1.7 A | +0.1 A |
| VPORT at 3.3 V | VPORT_SEL low | as above, but max ~1.2 A: 3.3 V comes from the same buck (2 A) that powers the ESP32 | +0.1 A |

Extra protection: if the VPORT voltage measured by the INA226 drops by more than 10% (weak power supply), the Supervisor turns the power rows off before the ESP32 browns out. Future revision (TODO in the `wire-matrix` schematic): route the USB-C CC pins to an ADC to detect 1.5 A and 3 A automatically.

**Connected-net palette.** The matrix has 8 internal buses, so at most 7 user nets plus the generator net (Y7). Colors differ from the function colors (white, red, blue, green, orange).

| Bus | Color | Effect |
|---|---|---|
| Y0 | violet | steady |
| Y1 | cyan | steady |
| Y2 | yellow | steady |
| Y3 | magenta | steady |
| Y4 | violet | slow breathing |
| Y5 | cyan | slow breathing |
| Y6 | magenta | slow breathing |
| Y7 (generator) | yellow | pulses with the signal (slow) |

<a id="s18"></a>
## 18. Instruments: current draw test, multimeter, oscilloscope, logic analyzer (agreed)

Placement: a new block **A4d Instruments on core 0**, next to the Supervisor and Row Engine, because it uses rows and the ADC exclusively and always goes through the rules of §16. Measurements become **topics** (§14), so user programs can use them too (e.g. "voltage of row 3").

| Mode | What it measures | Hardware | How it works | Limits |
|---|---|---|---|---|
| Current draw TEST | current of each row and each function | INA226 + Row Engine sequence | program paused; turns on one row or function at a time, waits for settling, measures the averaged delta; results table to Flow | measures only the VPORT branch (not the ESP32 and LEDs) |
| MEASURE (multimeter) | voltage on a row; VPORT voltage and current | ADC through the row GPIO; INA226 | values at ~10 Hz published as topics | rows: 0-3.1 V (above that, the protection diode clamps); total current only, ~62 µA resolution |
| OSCILLOSCOPE | waveform on 1-2 rows | ADC1 in continuous mode with DMA, buffer in PSRAM | trigger (edge, level), capture into PSRAM, sent to Flow in chunks | ~80 kS/s total, useful bandwidth ~10 kHz, 0-3.1 V, ADC1 only while Wi-Fi is on |
| LOGIC ANALYZER | digital signals on several rows, from the board or **external** | parallel capture with DMA (S3 LCD_CAM peripheral) or RMT for a few channels | trigger on edge/pattern, burst capture into SRAM/PSRAM, I²C/SPI/UART/1-Wire decoding in Flow | tens of MHz, to be measured in the spike; see the external signals table |

**Rules**

| Rule | Detail |
|---|---|
| Coexistence with the program | a row already used as input or power can be measured (read only); a row driven by the program as an output is measured without changing its state |
| Exclusivity | the oscilloscope takes ADC1 continuously: meanwhile the program's `adc_mv` on ADC1 returns the last oscilloscope sample |
| Safety | the TEST changes row states only through the §16 sequence and with the program paused |
| Future hardware | divider or dedicated input to measure 5 V signals |

**Logic analyzer: external signals**

| Item | Situation with the current hardware | Note |
|---|---|---|
| Input | the external signal enters through a row (or is brought to a row by the matrix); the external ground goes to a row in GROUND | Flow explains this to the user |
| Levels | ESP32 threshold ~2.5 V: 3.3 V and 5 V logic read correctly; 1.8 V not reliable | 1.8 V needs a comparator |
| Protection | GPIO → BAT54 to VCORE → 330 Ω: a 5 V signal injects ~4 mA per row into 3.3 V; fine for a few channels, not for continuous use | schematic rule: no voltage above VPORT on the rows |
| Future revision | dedicated input with an adjustable-threshold comparator (1.8 / 3.3 / 5 V) and overvoltage protection | to note in the hardware roadmap |

**Measurements are signals like any other**

| Where they are used | How |
|---|---|
| Logs and recorder | every measurement is a topic, so it can be recorded and logged |
| Flow | panels, charts, on-screen instruments |
| Conditional breakpoints and watchpoints | e.g. "stop if the VPORT current exceeds 200 mA" |
| User programs | `read_signal`, subscriptions and events (e.g. "oscilloscope trigger" as an event → system action) |
| Other boards | topic published via Cyphal, like any other |

**Extended triggers: more than an oscilloscope.** Oscilloscope, logic analyzer and recorder can start from anything that happens in the system, with pre-trigger and post-trigger (what happened before is kept too).

| Trigger | Example |
|---|---|
| Edge or level on a row | classic oscilloscope trigger |
| Digital pattern | analyzer: "CS low and CLK rising" |
| Signal (topic) | "when the temperature exceeds 30", "when the VPORT current changes by more than 50 mA" |
| Event | "button pressed", "acquisition done", event from another board via Cyphal |
| Log | "when the log *DHT22 not responding* appears", or any ERROR |
| Breakpoint | when a protothread stops |
| Manual | button in Flow |

Implementation: triggers on signals, events and logs are **system subscriptions** (§14) that fire the "freeze capture" action within µs, without going through the VM; capture runs continuously into a ring in PSRAM, so pre-trigger comes for free.

**Protocol additions (§15)**

| Message | Dir. | Content | Response |
|---|---|---|---|
| `StartInstrument` | F→B | type (test, measure, oscilloscope), rows, parameters (rate, trigger, duration) | `Result` |
| `Capture` | B⇢F | samples in chunks, trigger time | — |
| `TestResult` | B⇢F | table row/function → current | — |
| `StopInstrument` | F→B | — | `Result` |

**HAL addition (§12):** `hal_adc` → `stream_start(pin, rate, buffer, cb)` · `stream_stop()`.

<a id="s19"></a>
## 19. Wi-Fi and BLE (agreed)

| Phase | Wi-Fi | BLE | Why |
|---|---|---|---|
| v1 | off, stack not included in the firmware | off, stack not included | USB covers everything; saves ~100 KB of RAM and ~1 MB of flash; less surface to secure |
| v1.x | — | alternative transport for Flow: the same protobuf messages over GATT, with pairing and an anti-replay counter (`security` field of §15) | tablets and Chromebooks without a cable, classrooms |
| v2 | MQTT bridge for topics (§14), remote panels | as in v1.x | data to PC, cloud, Node-RED |
| Always | no OTA: the firmware is updated over USB only | | |

Already in v1, even with radios off: core 0 as the radio's home, reserved memory budget, ADC2 rule (§16 R7) already enforced, `security` field in the protocol.

<a id="s20"></a>
## 20. Cyphal over CAN between boards (agreed)

**Board identity**

| Identifier | What it is | Where it is used |
|---|---|---|
| Unique ID | factory MAC in the eFuse (48 bit), never changes | Flow, `Info`, logs, network name (Wi-Fi/BLE/MQTT), Cyphal `GetInfo` `unique_id` |
| Cyphal node-ID | number 1-127 on the CAN bus, assigned by the master with plug-and-play from the unique ID, then saved in NVS | CAN bus only |
| Name | chosen by the user in Flow, saved in NVS | Flow shows name + last digits of the MAC (e.g. "Greenhouse · 3F:A2") |

**Bus**

| Item | Choice |
|---|---|
| CAN | classic (8 bytes per frame, 7 usable with Cyphal), S3 TWAI + SN65HVD230, automatic termination already in hardware |
| Speed | 1 Mbit/s if the test bench with magnetic connectors holds up, otherwise 500 kbit/s |
| Number of boards | up to 32 (practical bandwidth and power limit; Cyphal allows 128) |
| Node ID | automatic plug-and-play allocation (the master acts as allocator), then saved in NVS so it stays stable |
| Master | the board connected to Flow via USB; acts as bridge and allocator. Without a master, boards keep exchanging topics |
| Shared time | time synchronization from the master: logs, captures and triggers on the same clock on every board |

**Standard Cyphal services used**

| Service | What we use it for |
|---|---|
| `uavcan.node.Heartbeat` (1 Hz) | who is on the bus, state and mode of each board (§17) |
| `uavcan.node.GetInfo` | firmware / ISA / API versions for `BoardList` |
| `uavcan.pnp.NodeIDAllocationData` | automatic ID allocation |
| `uavcan.register.Access` | configuration: which subject each topic uses, settings |
| `uavcan.file.Read` | boards download their program from the master |
| `uavcan.node.ExecuteCommand` | start, stop, reboot, safe mode |
| `uavcan.diagnostic.Record` | ERROR logs to the master (§10) |
| `uavcan.time.Synchronization` | shared clock |

**Our types (DSDL `spaghettilab.*`)**

| Type | Content | Use |
|---|---|---|
| `Value` | value (int32 or float32), quality, time | value topics (§14) |
| `Event` | small payload (up to 4 bytes) + time | event topics |
| `Tunnel` | a §15 protobuf message as a byte array | Flow talks to a remote board through the master |

**Priorities** (Cyphal has 8)

| Cyphal priority | What travels there |
|---|---|
| Exceptional | "stop everything", faults |
| Immediate | events |
| Fast | fast values (> 10 Hz) |
| Nominal | normal values, heartbeat |
| Low | Flow tunnel, debugging |
| Slow | logs |
| Optional | programs and files |

**Example: "temperature on board A > 28 → LED on board B"**

| Step | What happens |
|---|---|
| 1 | Flow sees that the `temperature` topic originates on A and is needed by B: it assigns subject 1001 |
| 2 | On A the topic is *published*, on B it is *received* (registers set by Flow) |
| 3 | A publishes `spaghettilab.Value` on 1001 every 2 s (1 frame) |
| 4 | B's program reads the topic as if it were local and turns on the LED |
| 5 | If A disappears (no heartbeat), on B the topic becomes "stale" and the program sees it from the quality |

**Bandwidth, order of magnitude:** at 1 Mbit/s about 7,000 frames per second fit; 10 boards × 10 topics × 10 Hz = 1,000 frames/s, about 15% of the bus.

<a id="s21"></a>
## 21. Native mode: Arduino and C/C++ (agreed)

**How it works**

| Item | Choice |
|---|---|
| Board package | "SpaghettiLAB Backbone" for Arduino IDE and PlatformIO, based on arduino-esp32 (which is built on ESP-IDF): pin map = rows, partitions, PSRAM |
| System startup | the package starts the core 0 tasks (Supervisor, Row Engine, matrix, USB, Cyphal, logs) **before** `setup()`, through the variant's init hook; the user does not need to call anything |
| User code | `setup()`/`loop()` on core 1 (in arduino-esp32 the loop already runs on core 1) |
| Rows | `Backbone.row(4).power()`; `pinMode`/`digitalWrite` on row numbers go through the Row Engine and the Supervisor |
| Buses | `Wire` = user I2C1; on-board I2C0 not exposed in the variant |
| VM | off in native mode (possibly enabled next to the sketch in the future) |
| Recovery | always possible: ROM bootloader + Flow reflashes the standard firmware |

**What stays guaranteed (honestly)**

| Protection | In native mode | Why |
|---|---|---|
| SY6280 limiter, MOSFET rest state | yes | hardware |
| INA226 ALERT → IO34 | yes | IRAM ISR on core 0 |
| Supervisor and Row Engine | yes, if the sketch uses the API | they run on core 0 at higher priority |
| GPIO/MOSFET conflict on the same row | limited damage | the 330 Ω in series limit to ~15 mA even if the sketch writes the GPIO registers directly |
| Turning rows and matrix on | API only | MOSFETs and matrix are driven only via I2C0, not exposed to the sketch |
| System memory | **not guaranteed** | native code can write anywhere in RAM; the S3 memory protection (PMS) is to be evaluated |
| Repeated crashes | SAFE mode after 3 | as in §17 |

Flow warns the user that in native mode some guarantees depend on their code.

<a id="s22"></a>
## 22. NVS settings (agreed; initial list)

| Group | Key | Content | Written by |
|---|---|---|---|
| `sys` | `name` | board name | Flow |
| | `boot_n`, `crash_n` | boot and crash counters | system |
| | `safe_next` | next boot in safe mode | Flow, system |
| `power` | `source` | PC USB2 / PC USB3 / power supply / declared | Flow |
| | `limit_ma` | declared limit for the power supply | Flow (capped at ~1.7 A) |
| `led` | `brightness`, `cap_ma` | LED brightness and current cap | Flow |
| | `colors` | color matrix: states, functions, nets | Flow |
| `log` | `levels` | level per source | Flow |
| `can` | `node_id`, `bitrate` | assigned Cyphal ID, speed | system, Flow |
| `prog` | `slot`, `crc`, `name` | which slot is active (the program lives in LittleFS) | system |
| `cal` | `adc`, `ina226` | factory calibrations | production test only |
| `radio` | `wifi_*`, `ble_bond` | credentials and bonds (v1.x/v2) | Flow, encrypted |

Rules: Flow writes only the keys of the "Flow" column (`WriteSetting` rejects the others); every key has a validated type and range; `FactoryReset` erases everything except `cal`.

<a id="s23"></a>
## 23. Tests and spikes (agreed; targets to be verified)

**Test levels**

| Level | What | Where |
|---|---|---|
| Unit tests | VM, verifier, Supervisor (rules), protocol, logs | PC with `hal_sim`, in CI on every push |
| VM conformance | the same test programs with expected results | PC, WASM (twin) and board: must give the same result |
| Simulation | Flow + digital twin with device models | browser |
| Test bench (HIL) | first-batch board + loads, commanded shorts, real sensors, a second board for CAN | on the bench, scripts from the PC |

**2-week spike on the first board batch: what to measure**

| Measurement | Target |
|---|---|
| RAM and flash with the whole system (no radio) | > 150 KB of free SRAM, firmware < 1.5 MB |
| Time of one VM instruction | < 1 µs on average |
| Protothread wake-up accuracy | error < 50 µs with 32 active protothreads |
| Core 1 jitter during flash writes and USB traffic | < 100 µs |
| ALERT → ports off time | < 10 µs |
| Power-on sequence of 16 rows | < 100 ms |
| Matrix speed (changing one connection) | measure |
| Continuous ADC (oscilloscope) and logic analyzer | actually reachable rates |
| CAN with magnetic connectors | errors at 1 Mbit/s and 500 kbit/s with 2-4 boards |
| Generator | which peripheral (SDM or I2S PDM) and DC quality |

<a id="dod"></a>
## Definition of Done

An implementation issue is done when:

- Code, comments and commits in English; every commit signed off (DCO)
- Builds without warnings (-Wall -Wextra -Werror) with ESP-IDF and with hal_sim
- Unit tests on hal_sim written and green in CI
- Board tests run where the issue requires them, with results noted in the issue
- No dynamic allocation after startup; no blocking function outside startup and tests
- Public headers documented (short Doxygen)
- Acceptance criteria checked in the PR review
- Architecture document updated if a block or decision changed

Estimates used in the issues: **S** up to 1 day, **M** 2-3 days, **L** 4-5 days.
