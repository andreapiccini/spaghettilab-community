# Backbone firmware — Spaghetti LAB

**Ripresa corrente18dicembre:** [istruzioni per l’agente](tools/RESUME_2026-12-19.md),[misure CPU per core e prove](tools/CPU_PROFILE_BOARD_2026-12-18.md). Diagnostica temporaneaR1 respinta per carico aggiuntivo;core0≈99,8%,core1≈50% nella R1 senza programma. Nessuna ottimizzazione CPU o qualifica di tutte le funzioni dichiarata. Le note operative precedenti sotto sono cronologia.

**Collaudo delle funzioni:** [stato e prove da fare](tools/COLLAUDO_FUNZIONI.md), [copertura106ticket/256criteri](tools/COLLAUDO_COPERTURA.md), [verbale per agenti](tools/collaudo_funzioni_plan.json). Non è ancora dimostrato che tutte le funzioni funzionino sulla scheda: CPU idle68–74% contro requisito<5%, RAM sotto carico e molte prove funzionali/elettriche ancora aperte. La documentazione distingue ciò che è provato da ciò che richiede strumenti o una seconda scheda.

**Stato corrente del17 dicembre2026:** [rilettura flash e prove OTA](tools/FW_READBACK_MMAP_2026-12-17.md), [ripresa](tools/RESUME_2026-12-17.md), [guida al banco OTA](tools/OTA_BOARD_GUIDE.md). Piano di rilettura approvato: software/CI,600s USB, risorse e OTA sana senza debugger con conferma al riavvio superati. Rollback automatico/FW_BOOT_FAILED, ripristino completo e controllo finale superati;3 righe fisiche provate e49 aperte. Promozione e CI del nuovo commit sono tracciate nella nota di ripresa. Le sezioni sotto sono checkpoint storici.

Firmware implementato secondo il backlog autorevole di 106 ticket. Le verifiche
software complete del 16 dicembre 2026 superano150/150 gruppi SIM normali e
ASan/UBSan, più38/38 nativi per entrambi i profili. Compilano i quattro profili
ESP-IDF5.5.4. Restano aperti i collaudi fisici, il criterio CI del binario scaricabile e un conflitto PRG-01:
questa versione non è una release con accettazione hardware completata.

**Primo test sulla scheda:** HAL-08/1 USB 10 KiB superato il 16 dicembre 2026.
La scheda disponibile non ha la crossbar: le relative prove non sono eseguite
e non vengono eliminate. Restano 51 righe fisiche. Vedere il
[report hardware](tools/HARDWARE_USB_2026-12-16.md).

**Matrice opzionale e avvio:** la stessa immagine riconosce U77/CH446 assente e comunica le capacità a Flow. Il recupero RMT approvato libera16384B e permette Runtime; CPU240MHz e conferma disconnessione USB30ms sono stati approvati separatamente. La nuova verifica supera150/150 gruppi normali/sanitizzati,38/38 nativi per entrambi, quattro build SDK e CI150/38/1. Sulla scheda senza matrice:600s senza interruzioni/un solo handshake, uscita Safe,60s senza Flow, USB10KiB, riavvio e ciclo fisico di alimentazione superati. Firmware completo lasciato inIdle, nessun programma attivo.

Questa prova USB-only non chiude i margini sotto carico: CPU circa75%, memoria massima utilizzata94.97%; CTX-01/2 e criteri comuni restano aperti. [Esiti, hash e ripresa](tools/USB_LINK_2026-12-16.md), [contratto variante](docs/architecture/OPTIONAL_MATRIX.md). La versione precedente con watchdog e la consegna diagnostica restano checkpoint storici, non il punto di ripresa corrente.

## Prima di modificare il firmware

Leggere [CONTRIBUTING.md](CONTRIBUTING.md), [AGENTS.md](AGENTS.md) e
l'[architettura corrente](docs/architecture/README.md). Ogni modifica preserva
i contratti e il comportamento esistenti. Se impatta o può impattare
l'architettura, l'agente o lo sviluppatore deve segnalarlo e fermarsi prima
dell'implementazione finché l'utente non conferma un piano concreto.

- [Stato dei 106 ticket](docs/backlog/STATUS.md), con dettaglio delle 256 righe.
- [Manuale completo e backlog originale](docs/architecture/REFERENCE_INDEX.md),
  disponibili nella repository senza percorsi locali obbligatori.
- [Registro di implementazione e conflitti](docs/architecture/IMPLEMENTATION_NOTES.md).
- [Verifiche finali](tools/FINAL_VERIFICATION.md) e [piano fisico](tools/PHYSICAL_ACCEPTANCE.md).

Questa versione è destinata a `main`, cartella `firmware/`, nel repository
[spaghettilab-community](https://github.com/andreapiccini/spaghettilab-community).
Le baseline locali sono `2b00657` (firmware) e `c1d60fd` (documentazione).
La CI del commit `0d82e64` è superata; la prova negativa controllata conferma
FND-03/1. Vedere il [report CI](tools/CI_VERIFICATION_2026-12-16.md). Per gli aggiornamenti vedere [PUBLISHING.md](PUBLISHING.md).
`IMPLEMENTATION_STATUS.md` conserva la cronologia; i suoi NEXT storici non
descrivono il punto di ripresa corrente.

## PC build

Use Python 3.11 or newer in a virtual environment:

```sh
python3 -m venv .venv
.venv/bin/pip install pyyaml nanopb==0.4.9 grpcio-tools nunavut==2.3.1
cmake --preset sim -DPython3_EXECUTABLE="$PWD/.venv/bin/python"
cmake --build --preset sim
ctest --preset sim
```

The first configure downloads Unity v2.6.0. All other C dependencies are
vendored. No board is needed. The original scaffold checks are retained as stage evidence. Passing the
current suite does not replace physical acceptance or close all ticket criteria.

## VM-07 counter and digital twin

The deterministic simulator advances virtual time explicitly:

```sh
build/sim/platform/sim/backbone_twin build/sim/demo/counter.sbp > counter.txt
build/sim/platform/sim/backbone_twin build/sim/demo/loop_and_counter.sbp > busy.txt
.venv/bin/python tools/compare_runs.py busy.txt
```

Both programs publish topic 256 every 100 ms using absolute deadlines.
`loop_and_counter.sbs` also runs an infinite loop. Each trace record is
`relative_time_us topic value`; times are relative to the first publication.
The counter should publish 100 ± 1 values in ten seconds, within ±1 ms.

For wall-clock execution with one POSIX thread per firmware context:

```sh
cmake --preset twin -DPython3_EXECUTABLE="$PWD/.venv/bin/python"
cmake --build --preset twin
build/twin/platform/sim/backbone_twin build/twin/demo/loop_and_counter.sbp > threaded.txt
.venv/bin/python tools/compare_runs.py threaded.txt
```

On macOS, the wall-clock simulator requests interactive QoS for Safety and the
simulated HAL engine, and user-initiated QoS for the other contexts. This avoids
inheriting background timer coalescing while preserving the firmware's actual
3 ms power freshness limit. QoS is a host scheduling hint, not a real-time
guarantee. A delayed monitor still triggers isolation; tests report the safety
intervention rather than relaxing that deadline. Native long-capture tests
explicitly select a clock divisor of four before starting firmware: four host
microseconds represent one firmware microsecond. Timestamps, timed queue waits
and explicit HAL delays use the same scale; timer/device deadlines and sample
counts keep their firmware units. Reset restores full speed. This reduces host
scheduling jitter relative to the test clock; it does not prove MCU timing.

The threaded build uses actual queue waits, mutexes and timers; host scheduling
can affect the ±1 ms timing test. Run unit tests with `sim`, whose manual clock
is reproducible. Native concurrency checks also cover safety, radio queues and CAN scenarios;
their exact scopes and remaining physical gates are in tools/SANITIZERS.md.

## ESP32-S3 builds

Activate ESP-IDF, install the same Python packages in its environment, then:

```sh
. "$IDF_PATH/export.sh"
cmake --preset board
cmake --build --preset board
cmake --preset bench
cmake --build --preset bench
cmake --preset demo
cmake --build --preset demo
```

`board` starts the firmware. `bench` provides the HAL test console.
`demo` currently embeds the TMP102 application/topology selected by its preset;
see the DRV-01 section for the sensor setup. Firmware logs use UART, while USB
belongs to Flow. Override `SBB_DEMO_PACKAGE` to use another local `.sbs`.
The demo is implemented in `app/entry`, without adding application dependencies
to the bench/HAL modules.

Flashing and recording a board trace require a connected board:

```sh
cmake --build --preset demo --target flash
# Save the USB console output to board.txt, then:
.venv/bin/python tools/compare_runs.py busy.txt board.txt
```

ESP32 builds require ESP-IDF 5.5.x; local validation uses 5.5.4. CI is pinned
to 5.5.4 but has not been run remotely for these changes. On this Mac the optional
component manager must be disabled (`export IDF_COMPONENT_MANAGER=0`); the
project has no managed components. No physical-board acceptance has been run.

## Transport codec (COM-01)

`message_codec` converts the generated `sbb_Frame` structures to protobuf.
`message_codec_frame` adds a little-endian CRC-32, COBS and the terminating
zero; `unframe` receives the packet without that final zero. Packets are at
most 600 bytes. Raw protobuf may be larger (e.g. topology); splitting and
reassembly belong to the subsequent Flow-channel work.

Frame objects are several KB and belong in static/allocated storage, not
on an 8 KB task stack. Codec functions use caller-owned buffers and no shared
scratch state. `crc32_update(0, data, len)` matches `zlib.crc32`; pass its return
value to continue a checksum across chunks.

## Flow channel (COM-02..06)

The `board` build now accepts framed Flow messages over USB. Send a
protocol-version-1 `Hello` with a nonzero request id; it replies with `Info`
and the same id. Before this handshake other messages are rejected. Send
`Ping` or another valid request within three seconds to retain the link.

`flow_channel_register` installs a handler during startup. The handler runs
in comm and receives a temporary request pointer; copy needed fields before
posting runtime work. Deferred work must eventually reply with the same id
and must be cancelled/invalidated by its owner's disconnect hook. The
transport prevents duplicate execution while a request is pending and
remembers the last eight replies. Request ids identify logical requests;
use a new id for a corrected/revised request.

`flow_channel_send` and `flow_channel_reply_result` can run from any context.
The 4 KB priority queue preserves partial writes and counts dropped packets.
`flow_channel_dropped` exposes that counter. CAN tunnel forwarding and its bounded request/replay history are implemented;
see `middleware/can_bridge/tunnel.c`. Physical USB/WIFI/BLE ownership and the
common CAN clock are documented in `middleware/can_bridge/CLOCK.md`, including
the remaining disconnected-component merge limitation.

Flow can observe up to 64 topics using Subscribe. Set threshold to NaN to
disable its threshold filter. Values are batched every 50 ms, with at most
eight values per wire packet; events are emitted immediately. Write and Emit
require Flow ownership, a writable topic and matching kinds/types. Disconnect
removes subscriptions and makes Flow-owned values unreachable.

Package and firmware chunk handlers must synchronously consume/copy a chunk;
they send Result only on error. The channel checks sequence/CRC and sends Ack
after success. No package storage, loader or firmware update is implemented
by the channel itself.

A threaded transport stress test is available separately from deterministic
unit tests:

```sh
cmake --preset twin -DPython3_EXECUTABLE="$PWD/.venv/bin/python"
cmake --build build/twin --target test_flow_threads
ctest --test-dir build/twin -R '^flow_threads$' --output-on-failure
```

## Program loading (PRG-01..05)

After Hello, send LoadBegin with total byte length, SHA-256 and ISA/API
versions. Send ordered chunks of exactly 512 bytes, except the final chunk,
with per-chunk CRC-32. LoadEnd checks length, digest, header and bytecode.
A successful Result means the candidate is READY; it is not running yet.
The current program continues while the other slot receives the candidate.

Start replaces the program at a runtime turn boundary. Its Result is deferred
until the five-second trial ends. Keep the link alive with Ping every second.
A trap or safety fault during the trial restores the old program. A healthy
trial persists the active slot and responds successfully. A trial that has
already started can finish after USB disconnect, without sending a stale
reply into a new session.

Stop suspends the loaded program; Start restarts it. Delete requires confirm,
detaches the program, marks persisted startup empty, then erases both slots.
A restart normally verifies and runs the last confirmed slot; corruption
leaves the board empty and records PRG_INTEGRITY.

Package maximum is 128 KB total, with at most 64 KB of code, 32 chapters,
4 KB fast buffers, 768 KB large buffers and 192 topics. The typed verifier
checks control flow, call/return effects, stack/local/global types and
resources. Its transient PSRAM allocation is released after each call;
verification has a bounded work budget and fails safely on exhaustion.

`Status.program_state` includes PACKAGE_READY=7 for a verified pending
candidate. The existing protocol can report at most 16 running contexts in
one Status response, though the VM's overall context limit remains 32.
Row configuration/device binding and system safe-mode policy are implemented.
Physical-board acceptance remains a separate final gate; see the current matrix.

To exercise upload and activation on real host threads (simulated board):

```sh
cmake --preset twin -DPython3_EXECUTABLE="$PWD/.venv/bin/python"
cmake --build build/twin --target test_program_threads
ctest --test-dir build/twin -R '^program_threads$' --output-on-failure
```


Power acquisition and threshold evaluation (PWR-01 / SAF-01) run in the
safety context. Missing/stale measurements keep VPORT disabled. Threshold
trips latch after more than 10 ms of continuous overload. SAF-03 now queues
and revalidates gate requests; ROW-01 provides safe ESP32 gate writes and
physical-register readback. Bench commands: `gates R vcc/gnd/hiz`,
`gates_read R`. They have not been run on hardware.

ROW-02 now implements asynchronous row modes, gate/voltage verification,
runtime-deferred fault locking and declared-row VM services. Startup, program
swap, Stop, Delete and rollback wait for confirmed row isolation; failed
isolation stops execution and preserves the saved slots. Row-operation
timeouts request isolation before further VM turns.

ROW-03 adds Y7 generator nets and matrix-aware startup/program isolation.
The CH446 serial protocol is documented in
[CH446_PROTOCOL.md](platform/esp32s3/CH446_PROTOCOL.md). ROW-04 adds asynchronous
VPORT selection and measured-voltage verification, with persistence in comm.
Init selects the saved source with VPORT disabled; later system mode/start
policy controls automatic enabling. LED-01 renders row states at 50 Hz with
brightness/current caps and a seven-entry palette from the shared settings
contract. Factory calibration uses actual f32 gains, not milli-unit metadata.

SAF-02 adds a latched immediate alert cutoff, urgent task-side gate/matrix
isolation, intervention history and automatic Fault messages to Flow. New
energizers require completed alert configuration; late queued work cannot
undo a trip. Verified recovery, live current-limit updates and mode LED
rendering are implemented through SAF-04 and LED-02. Row permissions, FIFO resource arbitration and the three pin services are
implemented. I2C/SPI/UART bytecode transactions now preserve FIFO ownership,
include arbitration in their timeout, and isolate late HAL work from program
buffers. End-to-end arbitration retry is verified. Pulse send/receive, physical cancellation and row-transition guards are now
implemented as well. The device registry now binds local driver instances and
their per-device topics while preserving topology across package swaps. Device
commands now support FIFO dispatch, driver waits, full-width replies and safe
timeouts. Device states now follow driver errors, bounded reinitialization
requests, periodic-data freshness and fresh-value recovery. TMP102 driver/client and system mode selection are also implemented.
See docs/backlog/STATUS.md for remaining acceptance criteria and
docs/architecture/IMPLEMENTATION_NOTES.md for reconciled specifications.
Physical tests remain deferred to the final bench campaign.

To run the POSIX row-service/fault integration test:

```sh
cmake --preset twin -DPython3_EXECUTABLE="$PWD/.venv/bin/python"
cmake --build build/twin --target test_row_threads
ctest --test-dir build/twin -R '^row_threads$' --output-on-failure
```


After an ESP build with the IDF tools active, verify the alert's compiled
memory placement (also included in CI):

```sh
python tools/check_alert_iram.py build/board/backbone.elf
```

This checks placement and direct references; cache-pause behavior and physical
cutoff/isolation latency still require the deferred board tests.

To run the POSIX bus/arbitration integration test (including notification backpressure):

```sh
cmake --preset twin
cmake --build build/twin --target test_io_threads
ctest --test-dir build/twin -R '^io_threads$' --output-on-failure
```

To run the POSIX pulse integration test with real firmware contexts and row setup:

```sh
cmake --preset twin
cmake --build build/twin --target test_pulse_threads
ctest --test-dir build/twin -R '^pulse_threads$' --output-on-failure
```

Pulse timing, TX-to-RX turnaround and DS18B20 reset/ROM acceptance still need
the deferred physical tests; simulation does not establish those timings.

TX pulse durations are streamed with constant memory; the 256 input items do
not need to fit an expanded 512-word TX buffer. The VM's one-second operation
timeout still applies.

To check concurrent device-registry snapshots:

```sh
cmake --preset twin
cmake --build build/twin --target test_registry_threads
ctest --test-dir build/twin -R '^registry_threads$' --output-on-failure
```

To check device-command handoff with POSIX waits and concurrent registry reads:

```sh
cmake --preset twin
cmake --build build/twin --target test_command_threads
ctest --test-dir build/twin -R '^command_threads$' --output-on-failure
```

To check concurrent device health, loss of publications and recovery:

```sh
cmake --preset twin
cmake --build build/twin --target test_health_threads
ctest --test-dir build/twin -R '^health_threads$' --output-on-failure
```

### SYS-03 watchdog bench package (hardware test deferred)

The intentionally blocking service `0xFFF0` is compiled only when an embedded
demo package is selected. Production/bench verification rejects this service.
To prepare the final hardware test, configure the demo preset with
`-DSBB_DEMO_PACKAGE=test/programs/watchdog_block.sbs -DSBB_DEMO_TOPOLOGY=`.
The service waits inside Runtime instead of yielding to the bytecode budget;
Safety and System must inhibit outputs and restart. After three such resets,
startup must remain Safe and skip the embedded package. Exit using Flow's
`ExitSafeMode(confirm=true)` / CLI `exit-safe --confirm`. This preparation does
not imply that the package has been flashed or that a physical reset was tested.


### HAL-08 USB diagnostic

The separate `usb_echo` configure/build preset uses the actual USB HAL, with
outputs inhibited and the console on UART. It needs no temporary entry edits
and does not run Flow. After the final physical setup, tools/usb_echo.py checks
10 KiB exactly with bounded stop-and-wait blocks. See tools/USB_ECHO.md for
build commands, limits, disconnection behavior and software evidence.
