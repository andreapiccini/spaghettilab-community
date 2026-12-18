# Flow USB/TCP/BLE client and TMP102 example (DRV-01)

From the repository root, create a local Python environment and generate the
Python binding from the same schema the firmware uses:

```sh
python3 -m venv .venv
.venv/bin/python -m pip install pyserial grpcio-tools pyyaml
mkdir -p build/flow-python
.venv/bin/python -m grpc_tools.protoc -I definitions --python_out=build/flow-python definitions/flow.proto
.venv/bin/python tools/asm/asm.py test/programs/tmp102_app.sbs -o build/tmp102.sbp
```

The assembler expands `.include filename.sbs` relative to the containing file,
rejects inclusion cycles, and reports line numbers in the expanded source/map.
The application includes the driver, so assemble `tmp102_app.sbs`.

The `demo` preset embeds the package and the decoded test topology in
`test/programs/tmp102_topology.c`. It creates device 7, driver chapter 1,
I2C user bus/address 0x48, temperature topic 0x0200. Class id 1 is an opaque
fixture id, not a sensor-model identifier interpreted by firmware. Ordinary
`board` firmware does not install this fixture. Uploading the package to an
ordinary board requires a matching topology (TOP-02). Apply it with
`topology-apply` before loading; CAN-05 below gives a complete two-board example.

After the final hardware validation stage has flashed the selected firmware,
replace `/dev/cu.usbmodemXXXX` with the board's USB port:

```sh
.venv/bin/python tools/flow_cli.py --port /dev/cu.usbmodemXXXX load build/tmp102.sbp --start
.venv/bin/python tools/flow_cli.py --port /dev/cu.usbmodemXXXX subscribe 0x0200
```

Stop the selected board's program with `stop`. Remove its stored programs with
`delete --confirm`; this does not request a factory reset or remove calibration.
Both commands preserve `--board` targeting and wait for the existing asynchronous
firmware result. Errors and timeouts are reported; inspect the board before
retrying an uncertain operation.

```sh
.venv/bin/python tools/flow_cli.py --port /dev/cu.usbmodemXXXX stop
.venv/bin/python tools/flow_cli.py --port /dev/cu.usbmodemXXXX delete --confirm
```

`start` waits for the firmware's trial result. `subscribe` prints one JSON
record per value (`network`, `value`, `time_us`, `quality`). Topic 0x0201 is the
application's copy received through `wait_topic`. Ctrl-C closes the port.
The client sends a Ping every second during long requests/streaming, verifies
COBS/CRC, checks request ids and chunk acknowledgments, and stops on firmware
errors or timeouts. Over CAN, a transport IO_TIMEOUT may repeat the exact same encoded request
and request id within the original deadline, at most three attempts. Operation
failures are reported without retry; other uncertain outcomes require inspection. USB diagnostic text and malformed packets are discarded until the
next delimiter; valid following frames can be read normally.

The fixture configures continuous normal 12-bit mode at 8 Hz and samples every
250 ms. Driver command 1 optionally sets a test sampling interval of 125..500
ms; values outside that range are rejected. Error 0x8001 means a failed bus
transaction. Internal reinitialization commands are consumed without replying
to an external caller. A successful fresh sample resets the device's error
budget. The simulated register fixture covers positive/negative temperatures,
three failed attempts, reconnect recovery, the application and Flow Values.
This does not validate conversion timing, pullups, Qwiic wiring or a real chip.

Register layout/configuration reference: [TI TMP102 datasheet](https://www.ti.com/lit/ds/symlink/tmp102.pdf).
Real-board flash, unplug/replug and plausibility checks remain to be executed
at the final hardware test stage.


## Triggered capture (MEAS-03)

The `board`/`demo` builds use ESP-IDF 5.5.x (tested with 5.5.4); CI is pinned
to the same patch release. Native acquisition is 1 MS/s digital and 10 kS/s
analog. Electrical performance and cache-pause behavior still require the
final board tests in `platform/esp32s3/SAMPLING_VALIDATION.md`.

Capture requires INPUT rows. In Idle/Standby, prepare row2 with
`tools/flow_cli.py --port /dev/cu.usbmodemXXXX set-rows 2:input`. The command
waits for readback. Separate CLI invocations start new sessions and release manual rows; use
`Client.set_rows([(2,"input")])` and `Client.capture(...)` on the same Client
for manual capture. A program may also prepare its declared rows:

```sh
.venv/bin/python tools/asm/asm.py test/programs/capture_fixture.sbs -o build/capture_fixture.sbp
.venv/bin/python tools/flow_cli.py --port /dev/cu.usbmodemXXXX load build/capture_fixture.sbp --start
```

At the final hardware stage, with the appropriate isolated signal fixture:

```sh
.venv/bin/python tools/flow_cli.py --port /dev/cu.usbmodemXXXX capture 0x4 --rate 1000000 --duration-ms 10 --trigger rising --trigger-row 2 --pre-percent 20 --output capture.bin
.venv/bin/python tools/flow_cli.py --port /dev/cu.usbmodemXXXX capture 0x4 --analog --rate 10000 --duration-ms 100 --trigger rising --trigger-row 2 --level 1.5 --pre-percent 20 --output analog.bin
```

`rows` is a bitmask. Analog capture currently accepts one ADC1 row (0..9);
ADC2 DMA is unsupported by this backend. A digital trigger may use another
INPUT row outside the requested payload mask. Its bit is removed from output.
Trigger kinds are none/rising/falling/high/low; analog levels are volts and
high includes equality to the threshold. No-trigger capture starts immediately
and has trigger index zero. With 100% pretrigger, the trigger index is one past
the final sample. An edge occurring before enough prehistory is ignored.

Records contain `floor(rate_hz * duration_ms / 1000)` samples, at most 262144
(512 KiB). The file is raw little-endian uint16: row masks digitally, calibrated
millivolts in analog mode. JSON metadata on stdout gives sample count, rate,
mask, capture id and trigger index. The selected output file is written only
after all blocks and the final flag have been validated; partial records are
discarded on an error, missing block, mismatched capture identity or timeout.
Samples carry the originating Capture request id, so stale traffic is ignored.

`--timeout` sets the budget after acceptance, including trigger wait and
transfer. The default is at least 60 seconds and grows with acquisition duration;
remote capture also reserves 0.3 seconds per 256-sample block. An explicit limit
is preserved. Ctrl-C closes the port. Capture is canceled on physical disconnect,
program Stop or row invalidation; without a physical disconnect it is canceled
by the existing 3-second Flow heartbeat timeout. Allow that timeout before an
immediate fresh CLI session if the previous one was interrupted. The firmware
continues to reserve capture metadata until queued data drains, and keeps the
hardware reserved until its terminal notice has been consumed.

## Validated settings and factory reset (SET-01)

Settings use the generated key table in `definitions/system.yaml`: integer and
float payloads are **little-endian bytes**, brightness is an integer percentage
(1..100), and text is UTF-8 bounded by its key's byte limit. For example:

```sh
python tools/flow_cli.py --port /dev/cu.usbmodemXXXX setting-read 0x20
# 0a = 10 percent (the default)
python tools/flow_cli.py --port /dev/cu.usbmodemXXXX setting-write 0x20 01
# 1 percent; live LED configuration reloads after the commit
python tools/flow_cli.py --port /dev/cu.usbmodemXXXX setting-write 0x11 c800
# 200 mA; confirmation follows hardware apply and persistent commit
```

A VPORT source change (0x10: `00` for 3.3 V, `01` for 5 V) follows Runtime's
existing switch/settle/verify protocol, preserves the current enable state,
and refuses connected rows. The current-limit transaction also waits for a
rollback before reporting a failed commit. Other writes cannot overlap a
protected write or factory reset. A timeout does not establish whether an
accepted hardware transaction committed: read the setting/status before retrying.
Calibration and system-owned keys cannot be written through WriteSetting;
`next_boot_safe` is reserved for the later Restart command. ReadSetting can
read the documented calibration keys. Unknown/future radio keys are rejected.

The following command is destructive **when used on a connected board**:

```sh
python tools/flow_cli.py --port /dev/cu.usbmodemXXXX factory-reset --confirm
```

The firmware stops and detaches the program, waits for borrowed hardware jobs
and physical row isolation, erases both package slots, topology and persistent
blackbox, resets noncalibration NVS settings and retained reset state, then
restarts. The KV primitive never deletes **any** key in 0x0060..0x006F,
including factory keys not yet in the generated table. It does not erase the
NVS partition on corruption/version errors. A failed reset is reported and
no restart is requested; other data may already be partly erased. Calibration
is kept even in that partial state. Successful reset replies are drained before
restart when possible, with a 100 ms bound for an unavailable host.

These are implemented command paths. No factory reset or accuracy test has
been performed on a physical board in this implementation session.

SYS-03: `flow_cli.py --port <port> exit-safe --confirm` acknowledges Safe mode,
clears the crash counter and moves to Idle (or Standby for an already loaded,
stopped package). It never starts user code. The flag is required. After three
unexpected resets Safe mode persists across clean restarts until acknowledged;
60 continuous seconds in Normal also clear a nonlatched crash history.

LOG-02: `flow_cli.py --port <port> black-box --output crash.bin` reads all
available last-crash records before saving the file and prints snapshot metadata
as JSON. Records are 16-byte little-endian `I H B B i i`: time_ms, message_id,
source, level_boot, arg0, arg1. The client refuses missing/inconsistent pages or
a snapshot generation change; it never saves a partial file.

ReadBlackBox's optional fields are offset=1 and count=2. Explicit count 1..32
reads chronologically from offset; offset==total is an empty terminal page.
An unchanged legacy empty request returns the most recent 32 records. BlackBox
keeps records=1, reset_reason=2 and boot_count=3; appended fields are
 total_records=4, offset=5, next_offset=6, cause=7, sint32 detail=8,
 isolation_confirmed=9, cleanup_error=10 and generation=11. Packets remain at
most 600 bytes, including CRC/COBS. Unknown added protobuf fields are ignored by
legacy clients. `detail=-1` denotes an unknown failing part for a bare hardware
reset. Isolation confirmation records software gate readback/cleanup, and does
not substitute for physical measurements on the board.

RTC keeps the latest 200 enabled log records. At startup after an unexpected
reset they are copied to a CRC-protected four-bank flash journal; the previous
completed bank survives a failed new copy. An archive failure freezes that RTC
snapshot and retries at a later warm boot. A real power cut removes RTC data;
the last completed flash snapshot remains available. Normal restarts do not
replace it. Factory reset erases the journal and disables retained logging
until restart, while preserving calibration.

LOG-03: `flow_cli.py --port <port> logs` prints live log batches as JSON with
source, level, boot modulo 64, message id, raw argument cells and lost count.
`log-levels <slot> error|warning|info|debug` reads the existing 32-byte table,
changes one slot and commits it using SetLogLevels. Slot 31 covers protothreads
and other source ids >=31. Failed persistence leaves the live levels unchanged.

A connection replays the available log window (up to 4096 records), then sends
32-record batches immediately or a smaller batch every 100 ms. Reconnection
starts a fresh stream; available records may be replayed. lost is cumulative
for that connection: unavailable older records, skipped low-priority batches
and queued records evicted for higher-priority traffic. Ring rotations after
records have been sent do not falsely count as lost. Loss counts saturate at
UINT32_MAX. A zero-record Log may carry the final loss count; an evicted loss
notice is retried. Replies/faults/events/values retain priority over logs.


LOG-04: start a signal recording with `recorder-start 0x100 0x101 --duration-s 60`,
stop it explicitly with `recorder-stop`, then fetch it with
`recorder-read --output trace.bin` (normal connection options still apply).
Duration zero records until stopped. Select 1..16 distinct existing integer or
real topics. Events and byte buffers are rejected. Reading while active is busy;
a new start clears the old trace only after validation succeeds.

The 512 KiB ring holds 43,690 records, overwriting the oldest complete records.
Each record is little-endian `I H H I`: publication timestamp in microseconds
modulo 2^32, network id, reserved zero, raw 32-bit value cell. Decode that last
cell according to the topic's integer/real type. Publication timestamps from
different concurrent producers need not be globally sorted. Duration expiry
uses the full internal clock. USB disconnect leaves recording active.

`recorder-read --from-index N` selects an absolute record cursor (zero means
oldest retained); an overwritten cursor clamps to oldest and a future cursor
is rejected. The printed JSON includes the actual first index and record count.
Samples has capture_id=65535, block index starting at zero, up to 512 data bytes,
and the same first record index in trigger_sample throughout. Byte blocks may
split a 12-byte record. Last terminates the stream, including an empty trace.
The client validates/reassembles everything before writing the output file.
Capture and Recorder downloads are serialized; a stopped recording is immutable
during download. A disconnected transfer can be restarted after reconnect.


DBG-01: `flow_cli.py --port <port> breakpoint <PT> <PC>` installs an
unconditional breakpoint on a loaded program. PC is the absolute offset in
bytecode section 7, restricted to an instruction start in that PT's chapter;
it is not a source-line number. The returned id is 0..15. Sixteen entries fit;
a seventeenth returns DBG_TOO_MANY. Operand bytes and other chapters return
DBG_INVALID_POSITION. The PT stops before executing the instruction, while
other PTs, communication and safety continue.

The command keeps the USB session open and prints StoppedAt JSON. Ctrl-C ends
keepalives; debug is cleared on disconnect or session timeout. Retransmitting the same Hello request id
preserves the table. A local Hello with a fresh request id starts a new logical
session and clears the table, including when the serial port did not physically
detach. Use Client.remove_breakpoint(id)
within the existing connection to remove one
entry. Removing an entry alone leaves a hit PT paused until Resume.
DBG-02 implements conditions, count and log-only as described below. Program
replacement and session changes discard old breakpoint state.
StoppedAt has request_id=0 and reason=0 for a breakpoint; replies and faults
have higher queue priority. A notification blocked by a full queue is retried.


DBG-02: `breakpoint PT PC --condition-hex "01 0a 10 00 32 56" --count 3`
uses PUSH_I8 10, LOAD_L 0, LT_I, HALT: local[0] > 10. Only true evaluations
count. This stops on the third true visit; count 0/1 means first. The u16 count
saturates and, once reached, the action applies on that visit and later true
visits. `--log-only` writes log message F00B with PT/PC and keeps executing;
it does not send StoppedAt. Log visibility still follows the saved source
level and ordinary log-loss accounting. The connection remains open until
Ctrl-C; cleanup never revives a completed/error PT or cancels an actual wait.

Conditions are raw instruction bytecode, at most 64 bytes and 64 executed
instructions. They have a separate, initially empty eight-cell evaluation
stack. LOAD_L/G reads the selected PT's locals/shared globals; PUSH_K/B uses
this loaded package's constant/reference indices. Arithmetic is the normal
VM's untagged scalar arithmetic, including explicit real conversion/opcodes.
Only pushes, local/global loads, arithmetic/conversions/comparisons/bits,
forward JMP/JZ/JNZ and HALT are allowed. No stores, buffer access, calls,
services, backward jumps or stack shuffling is permitted. Every branch must
stay within the condition and target an instruction boundary or the end. HALT
or implicit end requires a nonempty top cell; raw nonzero is true. An empty
condition is unconditional. Invalid code/indices/depth or a count >65535 is
DBG_INVALID_CONDITION. Runtime arithmetic errors act as false and warn once
until a later successful evaluation, without modifying or trapping the PT.

Long expressions and colocated log-only points have a debug work budget;
Runtime yields after a real instruction so other PTs and system work continue.
They do not change the debug-disabled instruction path.


DBG-03: use a single persistent debug console:

```sh
python tools/flow_cli.py --port <port> debug
```

In the console, set a breakpoint and wait for its stopped_at notification
before issuing Step or Vars. These commands use the same connection:

```text
break 0 0 --condition-hex "01 0a 10 00 32 56" --count 3
step 0
vars 0 --output variables.json
resume 0
pause 1
remove 0
quit
```

Step executes one instruction and waits for its new StoppedAt before the next
console command (`step PT --timeout SECONDS` defaults to 60). Resume continues
past an already-hit breakpoint once; it still checks a new breakpoint at the
next PC. Pause takes effect between instructions/turns and repeated Pause is
idempotent. Only that PT pauses. Actual I/O and timer deadlines continue;
stepping a waiting syscall stops at its resulting PC while retaining its wait.
A subsequent Step waits until that PT can execute again. Resume does not
cancel an operation or invent a completion. DONE/ERROR can be inspected but
cannot be restarted by Step/Resume. A trap keeps its error code/position.

StoppedAt reason is 0 breakpoint, 1 step, 2 pause, 3 watchpoint. Appended field
sequence=4 identifies the event; successful control Result.position is the
prior stop fence. The client accepts only a newer stop event (a watchpoint may interrupt Step), including wrap
and notifications received before their Result. Full/partial queued Stop
notifications are tracked without using the Samples retention lease. A stop
evicted for replies/faults is retried with the same sequence until all bytes
are accepted by HAL or its pending state is superseded/invalidated. Physical
USB receipt/timing still needs board testing. A timeout does not automatically
repeat a mutating command; inspect program state before retrying.

`vars PT` creates a Runtime snapshot only while debug-paused or terminal. The
returned JSON contains the raw 32-bit stack cells, all 16 locals and all 256
globals, PC/state/debug flags and trap metadata. It returns/saves only after
all pages validate. A stored snapshot stays frozen after Resume or later
hardware completions, and a new snapshot replaces the previous id. Programs
and session changes invalidate it. Debug flags bit 0 means paused; bit 1 means
one Step pending. READY with bit 0 is a debug pause, not runnable user code.

ReadVariables keeps protothread=1 and appends snapshot=2, offset=3, count=4.
Use snapshot=0 and offset=0 to freeze; count=0 defaults to 32, or specify 1..32.
Subsequent requests use the returned snapshot id and a global-cell offset.
Variables keeps stack=1, locals=2, globals=3, then appends snapshot=4,offset=5,
total_globals=6,next_offset=7,last=8,protothread=9,position=10,state=11,
error_code=12,error_position=13,debug_flags=14. Stack/locals repeat on every
page. A page contains up to 32 globals; offset==256 is empty and terminal.
This explicit paging handles worst-case cells inside the 600-byte transport
limit; there is no general fragmentation layer. The Python client verifies
the snapshot id, PT, frozen metadata/stack/locals, counts, offsets and last
flag before exposing a complete result. Rebuild generated Python definitions
alongside the C codec when changing the protocol.


### Signal watchpoints (DBG-04)

Inside the persistent `debug` console:

```text
watch 0x200 gt 30 pause
watch 0x200 changed 0 log
watch 0x200 gt 30 capture --rows 4 --analog --rate-hz 1000 --duration-ms 10
watch 0x200 gt 30 capture --rows 4 --rate-hz 1000000 --duration-ms 10 --trigger-kind 1 --trigger-row 3 --pre-percent 20
remove 16
```

Comparisons are `changed`, `gt`, `lt`, `eq`; actions are `pause`, `log`,
`capture`. Numeric comparisons fire on each matching publication; `changed`
compares raw bytes and length, including byte topics. Its value argument is
ignored. There are eight watches, with ids 16..23; breakpoint ids stay 0..15.
Creation returns `{watchpoint, generation}`. Remove accepts either kind.
A reused id has a different generation, so retain both to distinguish events.

Capture keeps every parameter (including `--trigger-level`, default 0,
and `--pre-percent`, default 20). A watch condition starts acquisition; the
saved capture trigger then governs the sampling window. Another active
capture is preserved and the failed action is logged. Removing the watch
cancels only its own capture, not a manual or other-generation acquisition.

Unsolicited request_id=0 Result/Samples print as `watch_capture` JSON, carrying
watchpoint/generation plus error/status or capture_id/index/trigger_sample/
last/data (hex). Group blocks by both generation and capture_id, check index
continuity and require the final block before using a trace. This console
streams blocks; it does not save an unchecked partial capture as a finished
record. Disconnect invalidates the session and cancels its acquisition.
Result appends watchpoint=5/watch_generation=6; Samples appends watchpoint=6/
watch_generation=7. Registration still returns its id in Result.position.

Pause is a debug pause of all live PTs, with StoppedAt reason 3. Safety,
communication, sampling and real timer/I/O waits keep working. Ordinary global
pause is independent. A pending Step may therefore complete with a newer
watch stop; inspect its reason before stepping again. Full event queues report
losses and action errors through diagnostics; pause retries survive queue
pressure. Replacing a program or removing/reusing a watch prevents queued old
actions from firing in the new lifetime.


### Debug session cleanup (DBG-05)

Physical unplug or 3 seconds without valid Flow traffic removes every
breakpoint/watchpoint and pending Step/pause. Runtime resumes code held only
by debug, preserves true timer/I/O waits, terminal errors and independent
global pause, and cancels that session's watch capture. Old snapshots,
notifications and copied requests are invalid in the next session. The client
keeps the session alive while the debug console is open. Reconnect with Hello,
then recreate points; old point ids and generations are not active handles.


### Board inventory (TOP-01)

```sh
python tools/flow_cli.py --port /dev/cu.usbmodemXXXX boards
python tools/flow_cli.py --port /dev/cu.usbmodemXXXX boards --output boards.json
```

The command returns one complete frozen roster, reading all pages on the same
connection. It validates metadata, rows, offsets and completion before returning
or saving. Timeout/malformed data discards the partial roster. The local board
is source_index 0; confirmed peers keep their index when their node changes.
State 0/1/2/3 is unknown/present/silent/lost. UID 0 means identity is still being
queried; it cannot yet own received signals. A CAN-disabled local board uses
node 255. The firmware retains known lost identities and refuses new peers if
all 32 slots are occupied. A committed replacement topology can retire only
LOST UIDs it no longer references, after old routing has been invalidated;
referenced identities never silently transfer ownership.

Wire: Boards.snapshot=1,offset=2,count=3; snapshot 0 with offset 0 creates a
frozen view. BoardList.boards=1,snapshot=2,offset=3,total=4,next_offset=5,last=6,
generation=7. count 0 defaults to four and max 8; the actual page can be smaller
to fit 600 bytes. Continue from next_offset, not from a fixed page size.
BoardInfo appends topology_version=10,last_seen_us=11,source_index=12; existing
fields are unchanged. offset==total is an empty terminal page. Session changes
invalidate snapshot ids; live roster updates do not alter an existing view.
Presence event 0x000A carries node u8, state u8 and low UID u48 little-endian;
use the roster's full UID and source index for authoritative identity.

## Complete topologies (TOP-02)

Use actual UIDs returned by boards, and the class/chapter identifiers of your
package. Numeric fields accept JSON integers or hexadecimal strings. Example:

```json
{
  "version": 257,
  "boards": [
    {"unique_id": "0x5350424241434b01", "name": "Temperature A"},
    {"unique_id": "0xfedcba9876543210", "name": "LED B"}
  ],
  "devices": [
    {"device_id": 11, "class_id": 5, "board": "0x5350424241434b01",
     "driver_chapter": 1, "bus": 255, "address": 65535,
     "rows": [255, 255, 255], "topics": [768]},
    {"device_id": 12, "class_id": 5, "board": "0xfedcba9876543210",
     "driver_chapter": 1, "bus": 255, "address": 65535, "topics": [769]}
  ],
  "shared": [
    {"network": 768, "owner_board": "0x5350424241434b01",
     "subscribers": ["0xfedcba9876543210"], "can_channel": 44}
  ]
}
```

```sh
python tools/flow_cli.py --port /dev/cu.usbmodemXXXX topology-apply topology.json
python tools/flow_cli.py --port /dev/cu.usbmodemXXXX topology-status 12345
```

The client validates the complete JSON before sending OPEN. Unknown fields,
duplicate IDs/channels, invalid references, noncontiguous device topics and
channel 990 are rejected. Limits are 32 boards, 32 devices, 192 shared signals,
32 subscribers per signal and 24 UTF-8 bytes per board name. A device may use
up to 255 consecutive network topics: specify a topics list or the alternative
first_topic/topic_count range, never both. Bus 1/2/3 is user I2C/SPI/UART;
255 and row 255 mean no physical binding. Internal I2C (bus 0) is reserved.

Apply topology before uploading its package. The result is returned only after
the durable commit and Runtime transition finish. A stopped/paused program
keeps that condition; Safe remains Safe. A missing producer leaves its received
signal unreachable, without assigning CAN authority to an unconfirmed node.
A corrupt saved topology enters Safe; an explicit validated replacement repairs
topology storage without erasing the package or other settings.

The result includes the transaction ID, full version, part count and checksum.
--transaction permits an explicit ID; default IDs are random nonzero uint32.
Status and retry history belong to the same Flow session. A commit timeout is
an unknown outcome, not proof that the old configuration remains active. The
client never automatically aborts or repeats a commit after such a timeout.
Before COMMIT, malformed acknowledgments stop transmission and attempt ABORT.
Stage-only transactions expire after ten seconds without accepted data or when
the Flow session changes. An accepted commit continues safely after disconnect.

### Wire extension, Frame.topology_transfer = 63

The original Topology (21) remains available for a small single packet. Larger
plans use an explicit transaction, not implicit transport fragmentation:

- OPEN: transaction, version, board_count <= 32, device_count <= 32,
  shared_count <= 192, item_count <= 1024.
- DATA: transaction, zero-based index and exactly one board, device range,
  shared signal (first eight subscribers), or subscriber continuation (up to
  eight UIDs). All boards precede devices; all devices precede shared signals.
- COMMIT: transaction and checksum. Counts, complete data and checksum must
  agree before any registry, running code or saved topology changes.
- ABORT discards receiving data only; STATUS reads transaction state.

A canonical complete plan uses at most 832 DATA packets. Every packet still
fits the 600-byte protobuf/CRC/COBS transport. The nested TopologyTransfer DATA
message is encoded canonically, without the enclosing Frame/request ID; its
uint16 little-endian encoded length precedes its bytes in the rolling CRC32,
starting at zero. Request response-only fields must remain zero. Immediately
repeated DATA is accepted only if its canonical bytes are identical; an old,
changed or skipped index never advances the cursor.

Replies use action STATUS and state IDLE=0, RECEIVING=1, APPLYING=2,
COMMITTED=3, FAILED=4, ABORTED=5, with transaction, full version, next_index,
checksum and error. The final COMMIT reply is deferred until the transition
finishes; repeated COMMIT after completion returns its cached result without
rewriting flash. STATUS remains available during the Runtime barrier.

TOP-02 also canonicalizes UID/device/signal ordering: sending an identical plan
with the same version is a no-op, while changed content with that same version
is rejected. Constant device references provable in code are checked against
the plan before package acceptance and before replacing an attached program's
configuration. Computed IDs still receive the mandatory Runtime DEV_UNKNOWN
check. Range fields can represent 255 topics; an actual package must also
respect the board's advertised max_topics and resource budget.


## TOP-03: compare committed topology with the real network

After Hello, request the complete frozen comparison:

    python tools/flow_cli.py --port /dev/cu.usbmodem... topology-diff --output comparison.json

The result includes missing, incompatible and extra UID lists, the full topology
version, a comparison generation and versions_verified. An expected board is
compatible only with matching ISA major, firmware major and the full committed
topology version. GetInfo proves identity/ISA/firmware; read-only Cyphal service
202 (spaghetti.TopologySummary.1.0) proves the 32-bit topology version. Heartbeat
alone carries only the low eight bits and cannot distinguish versions 1 and 257.
Peers without a valid full-version response remain incompatible/unverified.
Missing/incompatible boards cannot supply shared signals, and their devices are
UNREACHABLE. Presence recovery advances remote devices only to STARTING; a later
remote device status must establish READY.

TopologyDiff notifications use request_id 0. Each page carries snapshot,
version, generation, offset, total, next_offset, last and all three group totals.
Each group has at most eight UIDs per page; the complete report supports 32
expected and 32 extra boards without truncation. Consumers assemble one frozen
snapshot through last, checking all offsets/totals and discarding partial data
on a session change. Notifications retry after queue eviction or USB congestion;
ordinary heartbeats do not repeat an unchanged classification. A new USB session
receives a fresh snapshot.

The CLI uses explicit TopologyDiff requests to recover a frozen report. Start
with snapshot=0, offset=0, then echo the returned snapshot and next_offset. Do
not send response-only fields in a request. Cursors are scoped to one Flow
session and one explicit read snapshot. The CLI rejects gaps, duplicate UIDs,
changed metadata, invalid group order and missing final pages, so it never
returns a partial comparison as a complete result.

Service 202 request is uint64 challenge; response is uint64 challenge,
uint64 unique_id, uint32 version, bool valid, void7 (21 bytes). All integer
fields use the generated DSDL little-endian codec. The responder reads cached
committed metadata and performs no Flash or VM access. Requests are bounded to
two concurrent summary queries, use a 500 ms timeout and refresh after one
second, including when the Heartbeat byte has not changed. Reboot, UID/node
replacement, loss and changed Heartbeat version invalidate old proof. The
challenge and confirmed UID prevent old responses from authorizing a new peer.
This service reports versions, not a cryptographic digest of topology content;
changing a committed mapping still requires a new version on every board.

## DEV-04: remote devices behind the same VM service

There is no new Flow CLI command for device dispatch. The VM's device_command
uses the same logical ID locally and remotely; the owning board alone validates
its driver command table. A proxy needs no local DriverDef or driver instance.
Cyphal service 201 retains the existing 8-byte request and 6-byte response.
CAN callbacks retain metadata; Runtime dispatches the driver and completes the
call. Results/statuses are retained until their HalCompletion is consumed.

A remote call has one absolute 100 ms deadline, with at most three identical
same-transfer-ID attempts including the initial send. Retries near 33/66 ms do
not reset the deadline. The owner reserves a result-cache entry before execution
and returns that result for duplicates instead of executing again. There are
8 outgoing transfers, 8 incoming admissions, 4 FIFO commands per local device
and 64 retained results. Saturation rejects work before execution. Live results
are not evicted within the 2-second Cyphal duplicate horizon. This is bounded
protocol replay protection, not cryptographic CAN authentication or a claim
about arbitrarily delayed packets beyond that horizon.

Transfer IDs for service 201 are quarantined for about 2.1 seconds per remote node (2101 millisecond ticks), including
cancelled requests. The same guard follows startup or a local node change;
commands during resynchronization can return DEV_UNREACHABLE within their normal
100 ms deadline. Discovery and received values continue during this guard.
Queue cancellation removes unsent requests, response-permit generations fence
old cleanup, and local HAL arrival timestamps reject stale frames and requests
that predate Start/Resume. No extra nonce or timestamp is added to the DSDL wire.

Device states follow fresh RECEIVED data, not presence or callback delivery order.
Missing peers remain UNREACHABLE; reappearance starts at STARTING until a new good
publication arrives. Exact 64-bit commit ordinals reject pre-return observations
that arrive late and preserve new data whose observer has not run yet. Periodic
staleness follows D28/D35; a proxy never queues a local reinitialization for a
remote driver. A command-only device without data topics may become READY after
a timely successful command, on either board. DeviceEntry.node is only a refreshed
read cache; every command resolves UID/node/lifetime again.

PC acceptance programs remote_caller.sbs, remote_driver.sbs and remote_reader.sbs
exercise an independent CAN peer with all five actual firmware contexts, lost
replies, duplicate suppression and fresh-data recovery. The maximum-code memory
test includes an extra 9 KiB budget for both active command roles. Flash, physical
CAN and the LED bench remain deferred until the end of the backlog.


## CAN-04: select a remote board through the USB gateway

Use the remote board's confirmed 64-bit UID, in decimal or hexadecimal:

```sh
python tools/flow_cli.py --port /dev/cu.usbmodemXXXX --board 0x123456789abcdef0 rows
python tools/flow_cli.py --port /dev/cu.usbmodemXXXX --board 0x123456789abcdef0 load build/tmp102.sbp
```

The client first opens the local USB gateway session, then verifies the selected
board's Hello identity. Omit `--board`, use zero, or select the gateway's own UID
for local operation. Keepalives go to the gateway. Ordinary remote requests
default to six seconds, including CAN admission; explicit operation timeouts
still apply. The gateway may queue known peers during startup or transfer-id
quarantine, then gives the admitted RPC its separate one-second wire deadline.
Unknown UIDs return COM_UNKNOWN_BOARD, without dispatching a local operation.

`rows` returns all 16 row states and the selected UID. Voltage is the last actual
measurement if at most 100 ms old, otherwise JSON null; reading status never
starts an ADC measurement. `set-rows 2:input 3:output` changes1..16 distinct
rows in Idle/Standby and waits for actual readback. Modes are free, power,
ground, input, output and net (existing topology net only). A new Hello or
disconnect isolates manual rows; use one Client session for preparation and
capture. A lifecycle command may return HAL_BUSY while releasing manual rows;
retry with a new request id after cleanup. Invalid requests do not change rows.

Notifications and Samples are accepted only from the selected board. Remote
notification JSON includes the exact hexadecimal source UID. Capture and recorder
downloads tolerate identical retransmitted blocks; conflicting duplicates, gaps
and changed metadata discard the record. Remote recorder downloads default to
360 seconds, local downloads to 60; `--timeout` overrides either budget.

CAN receipt acknowledgments mean admission, not successful execution. Deferred
results arrive separately, and the gateway retains their reply for same-session
request replay. This does not provide replay protection across reboot. Physical
CAN, USB reconnect and acquisition validation remain for the final board tests.


## PWR-02: current reservations in the board inventory

`boards` reports `quota_ma`, the board's last announced reservation. It is an
allocation, separate from measured current. Each POWER row reserves 300 mA;
repeated permission checks do not add another claim. The reservation is released
only after a successful physical HiZ readback, including Stop/shutdown isolation.
A competing claim can cause the actual row dispatch to return PWR_QUOTA_DENIED
without energizing its gates, even if an earlier permission check succeeded.

The shared total defaults to 1500 mA. The local USB gateway alone advertises its
total; an endpoint controlled through CAN publishes zero in that field. The
master's integration can supply another total through power_set_available_ma.
Setting 0x11 remains the local D2 user-current threshold. A confirmed remote
total is selected by lowest announcer UID if several masters are present.
Reservations publish on changes and every second. If an identity stays present
but its quota announcement is stale for three seconds, new claims are refused;
losing/replacing the identity removes its old allocation.

A refusal is also available in Flow Log as source Power, PWR_QUOTA_DENIED,
limited to one log per second. arg0 is the requested mA; arg1 is the total mA or
-1 when a peer announcement is uncertain. This announced-sum protocol is
advisory under simultaneous cross-board requests; the independent measured
current, hardware alert and user/fixed current protection still apply. Physical
shared-supply, cable-loss, contention and load-step tests remain for the final
board stage.

## CAN-05: TMP102 on A, external LED on B

`test/programs/demo_topology.json` contains example UIDs 0x1001 (A) and 0x1002
(B). Replace every occurrence with the actual confirmed UIDs from `boards`.
The sample binds TMP102 device 7/class 1 to A's user I2C bus at 0x48 and LED
device 13/class 2 to row 2 on B. Both local drivers are chapter 1 of their
respective package. Class IDs are opaque and match those driver declarations.
Prepare the existing two-board CAN/Qwiic/row-output bench fixture; physical
wiring, load and electrical validation remain final bench work.

Assemble the two ordinary packages and generate Python protobuf as above:

```sh
.venv/bin/python tools/asm/asm.py test/programs/demo_temp_a.sbs -o build/demo_temp_a.sbp
.venv/bin/python tools/asm/asm.py test/programs/demo_led_b.sbs -o build/demo_led_b.sbp
```

After the final hardware stage has flashed both boards, connect the PC to A.
Use your edited topology file and replace the example B UID below:

```sh
.venv/bin/python tools/flow_cli.py --port /dev/cu.usbmodemXXXX topology test/programs/demo_topology.json
.venv/bin/python tools/flow_cli.py --port /dev/cu.usbmodemXXXX topology test/programs/demo_topology.json --board 0x1002
.venv/bin/python tools/flow_cli.py --port /dev/cu.usbmodemXXXX load build/demo_temp_a.sbp --start
.venv/bin/python tools/flow_cli.py --port /dev/cu.usbmodemXXXX load build/demo_led_b.sbp --board 0x1002 --start
.venv/bin/python tools/flow_cli.py --port /dev/cu.usbmodemXXXX rows --board 0x1002
.venv/bin/python tools/flow_cli.py --port /dev/cu.usbmodemXXXX subscribe 0x0202 --board 0x1002
```

`topology` is an alias for `topology-apply`. `--board` works before or after a
subcommand. `load --start` performs verified upload and activation in one Flow
session, including a remote destination. A fresh Hello starts a new session;
an inactive upload's READY authorization is not carried into it. `topology-status` deliberately sends no fresh Hello, so it can inspect the
existing session’s transaction. If that session has expired or disconnected,
its transaction status is unavailable; inspect the committed board/topology
state instead. Plain `load` verifies the package without activating it. Use the combined form above for
installation; `start` separately resumes an already stopped active program.

The shared temperature is topic 0x0200, CAN channel 42. B waits for the logical
topic, reads its quality and sends command 1/on only for GOOD and greater than
28 C; equality, stale and unreachable request command 2/off. The actual LED
bytecode driver configures row 2 as GPIO OUTPUT, keeps VPORT gates HiZ, writes
the pin and publishes LED state at 0x0201. Topic 0x0202 reports source quality:
0 GOOD, 1 STALE, 2 UNREACHABLE. Losing A makes the temperature unreachable after
the presence lease, and B keeps running to switch the LED off.

The shared TMP102 driver now takes the assembly constant tmp102_poll_ms from
its including application. The original DRV-01 example keeps 250 ms. CAN-05
uses 25 ms to observe a newly available register value promptly; its initial
warmup remains 250 ms and the sensor's continuous conversion rate remains 8 Hz.
Reading faster does not shorten physical conversion or thermal response. The
ordinary interval command still accepts 125..500 ms; changing the demo's
interval changes its observation latency.

The PC acceptance uses two separate processes with two complete firmware
instances, 2 MiB PSRAM each and all five deterministically stepped contexts.
Actual `Client` USB/COBS/CRC, topology transfers, local/remote loaders, fresh
sessions and the service-200 tunnel install both packages. Raw CAN output is
forwarded without replacing handlers; a conservative 400 us frame slot models
the bus. It covers temperatures above, equal to and below 28 C, negative values,
changes at several polling phases and loss of A. B's LED remains a healthy local
driver after source loss: an unrelated Safety isolation cannot count as success.

Run `ctest --test-dir build/sim -R 'can_example|flow_cli' --output-on-failure`.
The test separately records sensor-register-to-LED and publication-to-LED
latencies, each limited to 50 ms in this model. It explicitly does not certify
physical sensor/MCU timing. Initial simulator clocks are aligned; unequal boots
and the common-time synchronization audit remain separate required work before
final hardware acceptance. Real heat-to-LED, power interruption and electrical
measurements remain unexecuted at this software checkpoint.


## Firmware update via USB (FW-01)

At the final hardware test stage, with the board connected over USB:

```sh
python tools/flow_cli.py --port /dev/cu.usbmodemXXXX firmware build/board/backbone.bin
```

This selects the verified image for a trial boot and the board restarts. It does
not assert that the subsequent first boot has been confirmed. `--hardware`
defaults to `backbone`; `--version` optionally supplies version metadata (at most
15 UTF-8 bytes). The hardware identity must match Hello and the image must be
nonempty and no larger than 1536 KiB. Chunks are 512 bytes with CRC-32; the whole
image uses SHA-256 and stored-byte readback. The command keeps Flow alive during
the asynchronous stop, erase and verification phases (60 s Begin / 30 s End
limits). After timeout, inspect the board before retrying: no completed reply
is proof that an operation did not happen.

Before erase, the Runtime stop barrier must confirm every row is physically
Hi-Z and devices/captures/generators are quiescent. Saved program, settings and
topology are preserved. While updating, other mutating commands are refused.
Disconnect or a fresh Hello before slot selection aborts the candidate and
leaves the old version selected. A failed/interrupted upload does not restart
the old program automatically. An already dormant saved program stays dormant.
Once the verified trial slot has been selected, disconnect cannot undo it.

Run `ctest --test-dir build/sim -R 'firmware_update|firmware_usb|program_manager|flow_cli|gen_definitions' --output-on-failure`.
The tests use real USB framing/dispatch and Runtime/HAL implementations with
simulated hardware. They do not prove physical flash/boot or electrical timing.
Staged master/target CAN updates and first-boot confirmation are described below.


## Trial boot and rollback (FW-02)

Uploading selects the next boot; it does not immediately change the identity of
the currently running slot. The next restart enters a trial. After all startup
services/contexts, their first completed rounds, the armed System watchdog and
a completed healthy mode, within 30 seconds of reset,
firmware confirms it without needing a PC. A following Flow link receives one
unsolicited Result OK. If trial startup stalls or fails, an independent boot
guard requests restart and the bootloader returns to the previous confirmed
slot; Flow receives Error `FW_BOOT_FAILED` (0x0E02). Hardware Recovery cannot
confirm the trial. A new Hello after a notice was delivered does not repeat it.

The independent guard is armed before firmware_start and complements the
existing task/health watchdog. It also covers yielding initialization stalls
before normal firmware contexts exist. Queue pressure, USB partial writes and
session resets do not count as delivered notices: the producer retries until
all bytes are accepted by the transport. A normal boot with no trial outcome
does not send a spurious success notice.

PC checks: `ctest --test-dir build/sim -R 'firmware_boot|firmware_usb' --output-on-failure`
and `ctest --test-dir build/twin -R firmware_boot_threads --output-on-failure`.
The latter runs real native contexts; the bootloader/storage are still simulated.
The final physical test must upload a deliberately stalled trial build and
verify return to the previous real image; it has not been run at this checkpoint.


## Staged CAN firmware update (FW-03/04)

Connect USB only to the gateway. To update one remote UID:

```sh
python tools/flow_cli.py --port /dev/cu.usbmodemXXXX --board 200 firmware build/board/backbone.bin
```

To supply the complete explicit destination list (master UID 100 here):

```sh
python tools/flow_cli.py --port /dev/cu.usbmodemXXXX firmware build/board/backbone.bin --targets 200 100 300
```

Every UID must be distinct, nonzero and already discovered by the gateway.
At most 32 boards including the gateway; at most 31 remote boards. Do not mix
`--board` and `--targets`. Including the gateway selects its own update only
after all remotes; omitting it leaves its running slot unchanged. The example
executes 200, 300, then 100. There is no implicit all-boards update.

The CLI performs Hello against the gateway without requiring a remote Flow
Hello. It stages the full image there; targets pull from the gateway over
standard ExecuteCommand/file.Read. It waits up to 960 seconds per remote plus
30 seconds for the complete End reply and keeps the gateway session alive.
Remote completion requires confirmed boot and full SHA proof. The final message
separately reports confirmed remotes and whether the gateway's trial was selected;
it does not claim the gateway's subsequent boot was already confirmed.

Disconnecting pauses the plan after its current admitted remote. A new Hello
does not resume it; inspect board state before a new upload. Any failed target
prevents subsequent targets and the gateway from starting. The full wire/NVS
contract and validation scope are in `middleware/firmware_update/PROTOCOL.md`.
Software-only full-network tests: `ctest --test-dir build/sim -R firmware_network --output-on-failure`.
Physical flash, CAN cable/power-loss and rollback tests stay at the final bench stage.

## Physical USB radio management (RAD-02..04 in progress)

The local USB owner can inspect/configure radio and provision a pairing code:

```sh
python tools/flow_cli.py --port /dev/cu.usbmodemXXXX radio-status
python tools/flow_cli.py --port /dev/cu.usbmodemXXXX radio-wifi --ssid SpaghettiLAB --tcp-port 3333
python tools/flow_cli.py --port /dev/cu.usbmodemXXXX radio-pair
python tools/flow_cli.py --port /dev/cu.usbmodemXXXX radio-stop
python tools/flow_cli.py --port /dev/cu.usbmodemXXXX radio-revoke
```

Wi-Fi password is requested without terminal echo; `--password-stdin` reads it
from standard input for a caller-managed input source. There is no password
argument. `--station` selects an existing access point; otherwise the board is
an AP. Response contains state and board UID, never the supplied password.
Start is asynchronous; use status to distinguish STARTING/LISTENING/ERROR.
PAIR requires running RF and protected device storage. Only its successful
explicit response prints the128-bit code as32 hex digits, associated with UID.
STOP preserves the stored key; REVOKE removes it. Missing hardware root/old
partition layout fails closed, without automatic eFuse or default-NVS changes.
Do not supply a remote `--board` for any radio management command.

`radio-ble` starts the production encrypted NimBLE peripheral through USB.
These management commands remain USB-only. Authenticated ownership, signed
TX/cache and CAN gateway forwarding use the common dispatcher. TCP and BLE
Client adapters use the typed mutual handshake in `radio_pairing.py`; see
`RADIO_TCP.md` and `RADIO_BLE.md`. The latter lists physical interoperability
and combined memory gates that remain open.
Firmware code remains radio-off at boot; physical flash/tests are deferred.
Wire fields and permission rules: `middleware/flow_channel/RADIO_PROTOCOL.md`.


## Authenticated Wi-Fi TCP

The existing Client/commands now support `--tcp HOST --tcp-port 3333` with a
mandatory `--gateway-uid UID` and a hidden or stdin pairing code. See `RADIO_TCP.md` for setup, persistent sessions,
credential handling and the real full-firmware loopback tests. Radio management
remains physical-USB-only. TCP `topology-status` needs the existing Client
connection; a new CLI connection cannot recover a previous session transaction.


## Authenticated BLE and Status

Install the optional `tools/requirements-ble.txt` in the same Python environment
(Python3.11+). Use `--ble ADDRESS` with the expected `--gateway-uid UID` and a
hidden or stdin pairing code. On macOS ADDRESS is the per-computer Bluetooth
UUID, not a MAC address. The CLI displays the derived six-digit SMP PIN on
stderr for the operating system prompt; it does not display the full Flow code.
See `RADIO_BLE.md` for discovery, pairing, limits and persistent Python sessions.

USB, TCP and BLE all support `status`; the result includes program_state,
board_mode, running, cpu_load and slowest_turn_us from the same firmware handler.
This differs from USB-only `radio-status`, which manages RF state. In Python,
use `client.status()` on an existing session. Connections are mutually exclusive;
BLE, like TCP, cannot use a new `topology-status` invocation to recover a prior
session transaction. BLE defaults to a30-second connection deadline, TCP to8.

## Optional matrix hardware

Run `info` after connecting to inspect the three additive Info capabilities.
The client refuses NET row changes unless the current target confirms known
matrix hardware; legacy/unknown replies fail closed. Refresh Hello after each
new session/target and discard the old capability snapshot on failure/close.
The internal buffered reference also requires its dedicated flag. Direct row
PWM and external DAC devices are separate capabilities. The authoritative
[variant contract](../docs/architecture/OPTIONAL_MATRIX.md) describes the flags
and GUI/Planner integration requirements. Firmware enforces the same restriction.
