# Requirement acceptance audit — 15 December 2026

Current readable status: [106-ticket matrix](../docs/backlog/STATUS.md).
This document includes historical checkpoints. Original specifications and source
line numbers resolve against [the preserved manual](../docs/architecture/REFERENCE_INDEX.md).
The later publication request authorized commit/push; the local source is now
committed as `2b00657`. No hosted CI or physical acceptance is inferred from that.

The authoritative backlog has106 distinct tickets, ordinals1..106. The exact
original per-ticket specification (objective, files, functions, algorithm and
acceptance) is captured in acceptance_audit.json with Vault source hashes and
line numbers. The shared definition of done also applies. Extraction is an
inventory, not proof of implementation or completeness. Unreviewed entries are
explicitly marked; source pointers alone never certify runtime behavior.

The102/106 checkpoint identifies the implementation sequence through FW-04.
It must not be interpreted as102 physically accepted tickets: all hardware
acceptance remains deferred. Foundational scaffold counts (22 initial tests,
four initial module files) describe the original empty repository, not a cap
on the implemented firmware or later test coverage. Hosted CI has not been run
or published from this local work; no commit/push is authorized by this audit.

## Findings acted on

FND-03: the old native CI target/regex enumeration selected23 of34 current
native groups, omitting eight active-capture fault cases, firmware_boot_threads,
remote_threads and i2c_shutdown_threads. CI now builds the full native tree and
selects every registered *_threads case, refusing an empty match. Locally the
same full build succeeds and selection lists all34. Existing final34/34 normal
and34/34 ASan/UBSan results cover the identical unchanged executable sources.
This verifies local commands and scope, not GitHub runner execution/artifact upload.

RAD-01: the Vault proposal exists, HAL and production backends are implemented;
measured ESP memory/CPU/RF/ADC2 data remains missing, so the spike is not accepted.
The host raw allocation model and target type sizes are separate evidence and
cannot replace SDK heap/stack/fragmentation measurements.

RAD-02: actual production radio_flow.c uses the existing Flow dispatcher after
mutual authentication. The TCP client test loads797bytes through the real
multi-chunk loader, reconnects with fresh keys, and exercises actual firmware
contexts/socket pump. Three-firmware application/OTA coverage is documented in
RADIO_CAN.md. Actual RF program upload and final physical gates remain open.

RAD-03: the production NimBLE backend and desktop BLE adapter are implemented.
The Status test compares BLE with the actual USB handler snapshot; SDK-boundary
tests compile the real BLE source. OS GATT/controller/physical HAL remain modeled
boundaries. On-device encrypted interoperability and measurements remain open.

RAD-04: mutual pairing, protected PSK persistence and monotonic Frame counters
are invoked by production Comm. Source tests cover replay rejection before
keepalive/dispatch, stale sessions and explicit revoke. The SDK boundary verifies
root guards and encrypted partition initialization; it does not prove eFuse
provisioning, actual AES-XTS persistence or power-loss behavior on hardware.

Four older radio reference pages still said production integration/BLE entropy
were absent. They now describe the actual call paths and preserve the physical
gates. This addresses documentation criterion7 without changing the protocol.

## Next reconciliation

Review remaining original per-ticket and common criteria against current sources
and final logs, record exact evidence or missing gates, then prepare the finite
physical acceptance run. Do not invent endless fault combinations, treat every
historical unexplained host episode as a new ticket, or equate test counts with
ticket completion. Flash and physical tests remain final work.


## Foundation/HAL entry and bench ownership audit — 2026-12-15

The actual untagged backbone_sim executable printed diagnostics_init/contexts_start
HAL_IO yet returned0: main never established the modeled reset state, leaving
health memory totals zero. It now resets before common entry, checks the contexts
required by the actual mode, joins/clears at exit and returns failure on an
incomplete startup. The empty model intentionally has no expanders and enters
Recovery (Safety/Comm/System only); no healthy hardware or five-context normal
startup is fabricated. New sim_entry/sim_entry_threads exercise that real main.

Actual bench HAL-04 stream leaked its PSRAM buffer after every capture. A test
against the old source reproduced the missing free. It now reuses one completion
queue, retains the buffer through actual completion, frees after success/start
refusal/terminal failure, validates length before reading and prints no successful
mean on errors. HAL-06 onewire_reset could iterate an uninitialized completion
when send admission failed; it now returns before reading error results and
rejects lengths beyond64. No physical/rate/capacity/deadline change.
Six actual-command HAL-boundary cases cover allocation/queue errors, three repeated
10000sample acquisitions, admission/terminal failures and exact/oversized RX.

Final targeted verification:7/7 SIM (0.43s),7/7 ASan+UBSan (1.93s), new native
entry1/1 (0.31s), ASan/UB native entry1/1 (0.38s). Native entry traces join the
three Recovery contexts and engine. This is scoped verification, not a new full
128/128 cooperative or35/35 native run. Prior full suites cover unchanged core;
current native CI selector automatically includes the35th entry case.
SDK board/bench/demo build terminal0:15e770/656a0/15d360 bytes. Only bench grows;
ordinary production board/demo sizes unchanged. No hardware run/flash/eFuse.

Other finite checks:6 app/12 HAL directories,18 middleware (includes the shared
factory gain row_adc service); actual module CMake graph has no app/middleware
strongly connected group, excluding intentional HAL/platform implementation
bindings. All BSP definitions are const tables. Actual include checker rejects
isolated middleware esp_log/HAL driver headers with file:line and permits the
platform fixture; current tree passes. Untagged real executable prints0.0.0.
Tagged runtime not fabricated. Generator/headers/BSP/SIM error cases passed in
those7 targeted groups. Original17-module scaffold and current18-module layout
are distinguished; Vault structure now names row_adc and its four consumers.

Remaining finite findings for subsequent work, not silently closed: bench timer
allocates a new never-stopped timer/queue on each command; USB echo helper still
requires a temporary entry-code edit; CAN bench setup/count concurrency and
other original HAL functions/physical gates need individual review. All remaining
inventory entries stay explicit. Checkpoint102/106; hardware remains at the end.


## Reusable bench timer and explicit USB diagnostic —2026-12-15

HAL-03 bench_timer now retains one queue/timer across commands, drains at most64
stale ticks and validates duration without overflow. Queue/start failures can be
retried without allocating another queue; queue errors propagate rather than
spinning. The actual ESP timer source deletes its fresh inactive handle when
periodic start fails. SDK-boundary tests compile that real source and assert
create-failure ownership, failed-start deletion and actual timer completion.
They also reproduced a full-u32 queue timeout collapsing to one tick. Conversion
now uses a64-bit product/round-up; UINT32_MAX us correctly becomes4294968 ticks
at1kHz. Short timeout/zero semantics, hardware tick rate and deadlines unchanged.

HAL-08 has a separate usb_echo preset/image, with outputs inhibited, UART console,
no Flow/radio, and no temporary source edit. Actual USB HAL feeds a256-byte bounded
accumulator/16event queue; accepted prefixes are never repeated, zero progress
has a2s pending deadline, errors/disconnect/overflow retire the run. The PC helper
checks10KiB with <=256bytes in flight, exact partial I/O, a whole-run deadline and
no reconnect/replay after ambiguous writes. The actual ESP USB source uses an
atomic receiver pointer and uninstalls the driver if task creation fails.
It remains a single-owner startup API; no concurrent-start/multi-owner claim.

Four bench-timer cases, six actual echo-source HAL-boundary cases, three actual
USB-source SDK-boundary cases, four actual platform-service cases and four Python
client cases pass in five registered groups:5/5 ordinary (0.38s),5/5 ASan+UBSan
(0.56s). The timeout regression first failed with expected4294968 vs actual1.
Primary and secondary USB-console profiles are each rejected by preprocessing
the actual diagnostic with its real SDK compile command; UART-only succeeds.
Default profile/markers checked in binaries. These are models/builds, not cable,
RTOS scheduling, transfer throughput or physical reconnect certification.

SDK builds board/bench/demo/usb_echo pass; sizes15e7b0/65760/15d3b0/36cc0.
The diagnostic marker exists only in usb_echo; bench-ready is absent from board.
CI now also compiles the explicit diagnostic after board. Hosted CI not executed
or published. Instructions: tools/USB_ECHO.md; default app behavior remains Flow.
No physical tests, flash, eFuse writes or trial confirmation were performed.
Checkpoint102/106 remains; other original HAL/CAN/common gates still open.


## CAN bench receiver and confirmed bounded sends —2026-12-15

The bench previously shared an unsynchronized received counter, ignored task
creation failure, skipped initialization retry once its queue existed, waited
forever on TX queue-full, and treated admission as transmission success.
It now starts receiver initialization in a background core0 task before bench
ready, uses atomic readiness/error/count publication, preserves the one queue
on task-creation failure and reports receiver errors without blocking console
initialization. A driver/receiver failure remains visible until reset.

can_send uses the existing tracked deadline/result HAL API. It validates count,
confirms every terminal result and returns failures. Admission/result waits are
bounded200ms per frame and5s per command; these are diagnostic limits only,
not changed firmware deadlines/capacities. Private token1 remains owned across
an unresolved timeout, and cannot be reused until its old result is consumed.
The receiver counts frames before a first can_count query; startup can report
HAL_BUSY until ready. CAN state is range-checked before indexing its label.

Eight actual-bench-source HAL/RTOS-boundary cases pass in two groups:2/2 normal
(0.39s),2/2 ASan+UBSan (0.41s). They inspect printed1000-frame count, every one
of1000 counter payloads/terminal results, failure/retry/readiness, full-queue and
whole-command bounds, unresolved-token retention, bus/state errors and sticky
receiver failure. They do not execute a physical cable, real controller ACKs,
console parser or real scheduling; no hardware acceptance is inferred.

SDK builds board/bench/demo/usb_echo pass; sizes15e7b0/65a80/15d3b0/36cc0.
Instructions and exact boundaries: tools/BENCH_CAN.md. Prior independent actual
CAN HAL SDK tests cover descriptor/ACK/abort semantics separately; that source
was unchanged. No capacities were reduced, no deadline increased, no flash,
eFuse write, commit or push. Checkpoint102/106 remains; other original HAL and
common acceptance criteria, then all physical gates, remain to reconcile.


## Bus bench bounded waits and retained TX/RX ownership —2026-12-15

The actual target BusRequest retains both pointers; there is no cancel/quiescence
HAL API. Bench I2C formerly used stack RX/register data and waited forever;
bus_return_time unconditionally returned success even on terminal failure.
The bench now uses two persistent32-byte RX/register descriptors, correlated
operation IDs and one4-entry queue. A1s diagnostic wait returns while preserving
pending ownership; subsequent commands drain late notices or return busy until
both jobs retire. Unknown notices/queue errors never release another owner.
NACK/admission/terminal errors propagate; success requires exact read length.
Strict arguments reject truncation/overflow instead of silently narrowing them.
The existing32-byte diagnostic capacity and all actual HAL capacities remain.

The timing probe now submits two actual32-byte reads before waiting, prints cold
and queued-admission time separately and consumes both results. A refused second
admission still retains the first. Host timing is not the physical <50us gate;
physical wire activity at the second admission is not asserted by the probe.
HAL bus pointer-lifetime requirements are now explicit in its header; no API
shape, SDK backend code or firmware timeout/rate was changed this checkpoint.

Eight boundary cases pass: normal1/1 (0.38s), ASan+UBSan1/1 (0.36s). Actual native
SIM/engine integration also passes1/1 (1.91s), ASan/UB1/1 (1.83s): model ID22/60,
real NACK, two reads and real delayed RX/notice beyond timeout, then safe reuse.
No injected completion/clock shortcut. Native SIM TX consumption can precede the
ESP worker's read; the boundary test verifies the stricter late TX lifetime.
These are scoped tests, not fresh full suites or physical I2C/SPI/UART proof.
Native CI now discovers36 *_threads cases automatically, including this one.

Four SDK builds pass: board15e7b0,bench65cf0,demo15d3b0,usb_echo36cc0. UART/SPI
pin ambiguity is real: the Vault lists SPI on GPIO43/44 but no expansion UART;
BSP still marks its UART43/44 assignment provisional. An asynchronous question
requested actual pins/schema while independent work continues. Do not silently
certify that wiring. Target bus initialization also leaves its queue published
if task creation fails; that backend lifecycle is a subsequent concrete audit
item, not fixed or certified by these bench tests. Instructions: BENCH_BUS.md.
Checkpoint102/106 remains; no flash/eFuse/commit/push/physical test performed.


## Target bus worker publication and UART terminal lengths —2026-12-15

The original actual ESP source reproduced a request accepted without a worker
after task creation failed (expected second creation, actual one). Startup now
uses per-bus atomic reservation, persistent private BusWorker{bus,queue} and
publishes the queue only after successful task creation. Queue allocation failure
releases the reservation; failed task creation deletes its unpublished queue
before release. The successful reservation remains held so a stale NULL reader
cannot create another worker after publication. An immediately preempting child
uses its already-valid private queue, not an unpublished global or stack object.
Other first callers return busy; SDK allocation/task creation holds no lock.

UART now deletes only its freshly installed driver after config/pin setup fails.
Install failure never deletes an unacquired driver. All early failures report
zero received bytes; short/negative writes are errors without replay; negative
or oversized read counts are errors, short valid reads retain actual length with
timeout. This fixes previous false success and requested-length metadata on
failure. No pin change or physical UART acceptance is inferred.

Seven actual-source SDK-boundary cases pass: normal1/1 (0.36s), ASan+UBSan1/1
(0.35s). Cases include creation failure/retry, reentrant init/immediate preemption,
all four slots and completion backpressure, actual worker I2C statuses, SPI
padding/DMA/transfer errors with cleanup, UART setup/partial/error results and
invalid inputs. Four SDK builds pass:15e860/65da0/15d460/36cc0. This is modeled
SDK execution plus real compilation, not a new full suite or RTOS/hardware proof.

Actual target ELF: BusRequest28B unchanged, requests16B unchanged; private
workers32B and reservation4B add36B internal static state. Existing four-slot
queues, task4096B/priority4/core0 and data/rate/timeout limits unchanged. No
PSRAM capacity reduction or runtime heap/stack/physical margin claim. Details:
tools/BUS_HAL.md. UART pin/schema question remains pending; independent work
continues. Checkpoint102/106 remains; no flash/eFuse/commit/push/physical test.


## I2C logical capacity and bounded handle reuse —2026-12-15

The actual target cache's sixteen permanent addresses contradicted the32-entry
registry and HAL7-bit address domain: a seventeenth address returnedHAL_BUSY.
The original target source reproduced it. The16-entry cache is now reused by
its sole synchronous worker: remove an idle victim only after prior I/O/notice,
preserve it on SDK refusal, clear it only after successful removal, and publish
a replacement only after successful creation. A failed replacement leaves a
reusable empty slot. Internal/user caches remain independent; no extra live
SDK handles, new queue/task or reduced registry/data/rate/timeout capacity.

The SIM had a separate eight-device model cap, also reproduced. Its bounded
external-device table now covers128 model addresses per bus; I2C address/range
and empty-transfer rejection match the target. This host hardware model is not
MCU memory or a larger firmware registry. Tests route all128 unique I2C model
addresses; real native bench/SIM/engine integration reads32 distinct user models
and retains delayed-RX retirement checks. No injected completion/time shortcut.

The actual SDK-source model now has10 distinct cases plus a cold-process cache
run. New cases cover32 addresses twice, exact routing/reopen, unchanged16handle
peak, failed removal retaining a valid hit, failed create leaving a reusable
slot,32NACK probes and address boundaries. Existing startup/SPI/UART checks stay.
Full cooperative SIM138/138 (423.96s), full ASan+UBSan138/138 (568.69s) pass.
The native32-device integration passes1/1 (1.92s), ASan/UB1/1 (1.86s), not a new
full native36-case execution. Models/builds do not certify physical chips/RF/I/O.

Four SDK builds pass:15e890/65dc0/15d490/36cc0. Actual target ELF keeps cache256B,
I2cDevice8B, BusRequest28B and previous worker state unchanged; cursor2B added.
No runtime heap/stack/fragmentation or physical margin is inferred. Details:
tools/I2C_CACHE.md. UART pins/schema question remains pending; no arbitrary pin
change. Checkpoint102/106 remains; no flash/eFuse/commit/push/physical test.


## SPI/UART simulator parity — 2026-12-15

Corrected UART address handling/single configured peer, SPI CS0 selection,
asynchronous invalid-CS completion, absent-SPI modeled idle-high bytes and
absent-UART receive timeout/TX-only success. Only I2C returns address NACKs.
Two pre-fix platform tests reproduced failures; platform_sim/io_access now2/2
normal0.62s and ASan/UBSan0.65s. Native bench integration includes actual-engine
SPI/UART status, length, correlation and borrowed-buffer guard assertions.

Fresh full native runs launched concurrently:34/36 normal199.64s and33/36
ASan/UB194.70s. CAN tunnel / capture positive baseline suffered Safety sensor
freshness faults; these failures remain in saved logs. All three affected cases
then ran serially:3/3 normal74.38s, followed by3/3 ASan/UB74.74s. No code,
firmware limit, test assertion, clock divisor or timeout changed between runs.
This supports host-load sensitivity; it does not prove a specific scheduler
cause or make the original full runs green. There was no sanitizer diagnostic.

Target code/images unchanged: no SDK rebuild needed for SIM-only semantics.
No physical SPI/UART presence/wiring, target scheduling or timing certified.
Configured peer remains a register abstraction; setup/removal are quiescent
controls. UART physical pin mapping still pending. Checkpoint stays102/106;
full per-ticket/common acceptance and final board tests remain unproven.


## PWM/capture and IRQ diagnostics — 2026-12-16

Strict complete input validation prevents row/duty/reference narrowing and
capture-duration multiplication overflow. Capture retains its1024-edge buffer
and two-notice queue; diagnostic wait is requested window plus1s. Timeout or
queue/unrelated-notice errors keep ownership until the correlated terminal;
new admission is refused while pending. Valid completion length/status checked.
IRQ setup/errors detach notifications on exit,64-item draining bounds each
round, lost-statistics errors propagate. Interrupt registration is not disabled
by notification detachment (no unregister API). LED body/target HAL unchanged;
its completion/backpressure/startup audit remains open.

Actual archived previous handlers reproduce two failures: invalid-row acceptance
and masked lost-statistics error. Nine new command-body/HAL-boundary cases pass,
plus previous6benchHAL/4timer cases:3/3 groups,19cases normal0.37s and ASan/UB0.42s.
No full cooperative or native suite rerun claimed for bench-only edits.
SDK5.5.4 builds all4 pass: board0x15e890,bench0x66050,demo0x15d490,usb_echo0x36cc0.
Bench marker is present only in bench; hashes saved in image evidence. Actual
bench ELF: existing Edge buffer8192B, queuepointer4B; pending1B and serial2B
added. No new task/queue/buffer count or target HAL capacity changed. These
object sizes do not prove net padding/heap/stack/physical memory margin.
Physical PWM/capture/reference/IRQ timing and LED gates remain at the end;
UART mapping still pending. Checkpoint102/106 remains an implementation marker,
not per-ticket physical acceptance. Details:tools/BENCH_DIAGNOSTICS.md.


## LED driver and diagnostics — 2026-12-16

Reproduced old target loss of terminal notice/full queue followed by new
admission. Atomic snapshot admission and one persistent3072B priority2/core0
worker now own RMT setup, two transactions, checked drain/cleanup and notice
retry. Partial reset refusal never replays data or emits a refusal plus late
unsolicited completion.50ms recovery guard is checked after bounded SDK waits;
cleanup failures retain handles/job until safe retirement, not false completion.
The existing16-pixel/10MHz/GRB waveform,300us reset and four SDK slots remain.
Bench LED arguments and frame multiplication are checked. Correlated pending
operations survive diagnostic timeout; old notices cannot release new commands.
The rainbow model verifies50updates/1s and500/10s; CPU-load errors propagate.

Seven actual ESP-source/SDK-boundary cases +7benchLED +9diagnostics +10LED-manager
cases pass:4/4 groups,33cases normal0.37s and ASan/UB0.49s. These are models,
not physical waveform/RTOS/SMP proof. No full simulator/native rerun claim.
All4SDK builds pass:15eb10/664d0/15d720/36cc0. Actual target driver state sums88B
before padding; new worker stack3072B plus TCB/runtime SDK heap must be included
in final physical memory/stack checks. No target heap margin is inferred.
Details:tools/LED_DRIVER.md; exact images and symbol evidence saved. Physical
flicker/<5% CPU/electrical/heap gates remain; checkpoint102/106 remains historical
implementation sequence. No flash/eFuse/commit/push/physical test performed.


## Storage diagnostic ranges — 2026-12-16

Strict KV/partition/offset input,64-bit rounded erase ranges and a preflight
read prevent invalid requests erasing a valid prefix. Cross-sector text erases
all touched sectors. This remains a destructive, non-atomic diagnostic, not
preservation of neighboring bytes within an erased sector. Retained pointer,
size and250-byte prefix bounds are checked; invalid lengths and HAL errors
propagate.64-byte reads reject excess instead of clamping. Generic0x70 remains
HAL_NOT_SUPPORTED; no new allowed-key policy or secret-store access is added.

Archived previous handlers reproduce key narrowing and missing cross-sector
erase.9new HAL-boundary cases +2actual handler/SIM-storage integration cases
pass, including exact42/abc/ciao output after sim_restart and invalid-tail
preservation. Plus10firmware-boot/8settings cases:4/4 groups29cases normal0.68s
and ASan/UB0.78s. Initial new fixture expected wrong secret-key error code;
actual target and SIM both specify HAL_NOT_SUPPORTED; fixture corrected without
production change or weaker assertion. Initial fixture counter name conflicted
with libc gets; renamed before testing. No old binary after failed build tested.
All4SDK builds pass:15eb10/66600/15d720/36cc0, exact image hashes saved. Only
bench source changed; target/SIM storage HAL, partitions, bootloader policy and
4096B retained region unchanged. Physical power-cycle/watchdog/ESP rollback
remain final gates. Details:tools/STORAGE_DIAGNOSTICS.md. No full suite claim.


## SDK/SIM boot verification policy — 2026-12-16

Local SDK5.5.4 OTA source and all4rollback-enabled configs confirm every selected
other OTA image is NEW. Target already follows this; SIM trial=0 incorrectly
skipped verification. SIM now verifies every image switch. Header documents
zero is not confirmation; writer fixture explicitly selects/restarts/confirms
its valid initial slot instead of using that shortcut. Original rollback-slot
protection assertions remain. Two new boot cases reproduce failure with old SIM
and pass corrected; existing ten boot cases still pass against the old baseline.

Nine scoped groups80cases pass normal1.96s/ASanUB3.61s. Native boot now checks
zero-hint pending state before its original independent timer/rollback and
concurrent startup proof:1/1 normal0.68s and1/1 ASanUB0.68s. Run serially after
compilation, no synthetic timing/notice injection. All4SDK builds pass at same
sizes15eb10/66600/15d720/36cc0. Target bodies/configs/capacities unchanged.
Model does not prove same-slot reselection, complete SDK metadata journal, valid
ESP-image boot, physical power-loss/rollback/heap behavior. No full suite claim.
Details:tools/BOOT_POLICY.md. No flash/eFuse/commit/push/physical test performed.


## Diagnostic console complete-line dispatch — 2026-12-16

Actual SDK USB VFS can return available prefixes or EWOULDBLOCK. Bench now
accumulates until CR/LF, retaining partial input across stdio gaps and yielding
one RTOS tick on EOF/error.127-byte payload and8-word bounds unchanged; overlong
or NUL lines are discarded through delimiter with one parameter error, excess
words reject instead of truncating. No incomplete prefix can dispatch a handler.
Actual hello/table/help/error paths preserved; no new task/heap buffer/protocol.

Same actual table/main fixture reproduces3old failures (partial prefix, overlong
prefix, dropped excess words).10new console cases +9diagnostics+7LED+9storage:
4/4 groups35cases pass normal0.86s and ASanUB1.36s. Character I/O/idle/HAL handlers
modeled; actual hello/lookup/table/help/dispatch executed. Initial test CMake used
a relative helper path; configuration failed before build/tests, corrected to
absolute list-relative path. No stale binary run. All4SDK builds pass at sizes
15eb10/66630/15d720/36cc0; bench-ready marker only in bench, USB console config
verified. Physical USB/stdin buffering/latency/idle CPU/stack remain final gates.
No full suite rerun claim. Details:tools/BENCH_CONSOLE.md. No flash/eFuse writes.


## Compiled ESP artifact through actual Flow/SIM — 2026-12-16

Added explicit host firmware_image_artifact runner and independent Python hash/
evidence wrapper. Actual SDK build/board/backbone.bin1436432B passes esptool4.14.0 read-only
image_info checksum/internal hash. Actual Flow/Comm/Runtime/writer/SIM path
transfers2806chunks (last272B),2809requests; stored readback SHA matches Python
683013c83ca006bb3bc038f359e2f329a0829d186e5bac8f8663f58e02989be5. Three cases
cover full transfer/readback/deferred simulated trial, wrong hardware manifest
without erase, disconnect halfway preserving original boot. No per-chunk reply
array, whole-image MCU allocation or injected HAL response. Version label empty;
actual ESP binary not executed.3/3 artifact cases normal+ASanUB pass; existing
38USB/boot/writer cases3/3groups normal0.34s/ASanUB0.54s. Initial audit compile
missed decisions.h hardware macro, fixed before running; no stale binary run.

CI board job now runs read-only esptool plus host artifact audit after its image
build, publishes JSON separately and preserves original firmware artifact path.
Workflow parses; local equivalent commands pass, not hostedCI execution proof.
No host-only CTest depends on an unavailable SDK image. No production/target
source, SDK config, partition, task, buffer capacity or binary changed here.
Physical firmware boot/new-version/flash/power-loss and this artifact's remote
CAN distribution not proved. Details:tools/FIRMWARE_IMAGE_AUDIT.md; JSON binds
input/runner hash and explicitly denies physical execution proof. Goal active.

The artifact wrapper's --validate-image now explicitly requires valid checksum
AND appended hash from SDK image_info (informational exit alone is insufficient).
A bit-corrupted copy was rejected before the Flow runner; original image stayed
unchanged. Normal/ASan reports both include performed=true SDK validation. CI
uses this strict option; no physical operation or production code change.


## Row-level LOG/BUS acceptance audit — 2026-12-16

Six authoritative ticket sources rechecked against current Vault hashes. Added
explicit software_acceptance_review mappings for19original LOG01/BUS01..05 rows,
actual test assertions and immutable reviewed-source hashes. Full/common/physical
completion flags unchanged. Source review confirms sizes/constants, leaf logger,
callbacks outside lock, IRQ-before-protothreads and intended100ms quality cadence.
Obsolete CAN/Flow-not-implemented comment corrected; runtime behavior unchanged.

32cooperative cases in2groups pass normal0.41s/ASanUB0.45s. New quota/filter tests
cover48subscribers/256pairs/full allocation refusal+unchanged existing delivery,
NaN filter/unknown topic refusal retaining valid filter. New actual POSIX native
integration passes normal1/1 and ASanUB1/1: reentrant publication from system
action,4x250 log producers=1000 unique time-ordered records,2event producers=200
commits,last8FIFO/publications193..200,dropped192. NativeCIregex nowselects37
cases; no full37-run claim. Discovery overwrote normal temporary log, so one
normalcase rerun verbose to preserve output. No assertion/deadline relaxation.
No new production capacity/task/buffer or SDK body change. Target100us callback,
IRQ cadence/PSRAM/cache/stack/worst-load/common criteria remain unproven by these
row checks. Details:tools/ACCEPTANCE_LOG_BUS.md. Goal active, not complete.


## VM/Scheduler row review — 16 December 2026

VM-00..07 and SCH-01..04:37 original rows individually mapped;36 software rows
pass, VM-07 physical PC/board10s comparison remains pending. Fresh7/7 normal
(1.94s) and ASan/UBSan(2.41s),53 C cases+6 assembler+2 twin integrations.
Four added C checks use exact10counter/topic400/50ms/pt2trap examples. Original
cases preserved, no production body/SDK change. Source snapshots retained in
acceptance_audit.json; prior LOG/BUS snapshots not refreshed. Common/physical
criteria remain open. Details:tools/ACCEPTANCE_VM_SCHEDULER.md. Goal active.


## Program acceptance review — 16 December 2026

PRG-01..05:15 original rows mapped,13 software pass;70KB rejection contradicts
the same ticket128KB total and remains unresolved. Direct observation of every
old/new swap boundary is not supplied here, despite reviewed detach/load/start
ordering.49 C cases/2groups pass normal2.10s and ASanUB2.73s; actual native
program_threads1/1 normal5.76s and sanitized5.83s, sequential runs. New verified
inactive-slot test proves old counter continues. Delete checks all16HiZ and
entire262144B erased; corrupt boot checks Idle/PRG_INTEGRITY log. No production
behavior/capacity change, new SDK build or physical evidence. Details:
tools/ACCEPTANCE_PROGRAMS.md. Original backlog preserved. Goal active.


## Direct swap-boundary observation — 16 December 2026

PRG-03/3 now has direct cooperative observations: old1 frozen while isolation
BUSY, no ack; pre-start binding sees exactlynew2 zeroed contexts, stopped/HiZ,
and delegates the real topology action. New10/100 sentinels then run alone and
commit slot1 after trial.50 C cases/2groups pass normal1.82s/ASanUB2.91s. Original
row tests rerun before deliberate PRG snapshots update; other18 review snapshots
unchanged.14/15PRG software rows pass;70KBvs128KB contradiction stays open.
Prior statement that direct observation is missing is superseded by this block.
No productionbody/SDK/hardware change. Details:tools/ACCEPTANCE_PROGRAMS.md.


## Communication acceptance rows — 16 December 2026

COM-01..06:12 original rows individually mapped, all software-pass.41Ccases in
2groups normal0.30s/ASanUB0.43s; nativeflow_threads1/1 normal0.30s/sanitized0.37s
delivers400 concurrent unique replies with5B HAL writes. New pressure test
observes actualreplyfirst/exactly1oldest eviction/63survivors without resetting.
Reconnectwithoutresubscribe proves old subscriptions removed. Duplicate12
replies encodebyte-identically. Codec now covers all56 currentbodytags10..65:
original159variants plus30extensionvariants (topology4armsx5actions,radio6actions,
handshake4stages). These encodefixtures do not certify authenticated requests.
No productionbody/capacity/deadline/SDK/hardware change.29immutable ticket-review
snapshots checked. Details:tools/ACCEPTANCE_COMMUNICATION.md. Goal active.


## Exact Safety/Idle examples — 16 December 2026

New original SAF-01 example uses350mA/default300: WARNING and enabled at5ms,
TRIPPED/disabled by12ms. Existing400mA cases preserved. Idle animation now
checks all16adjacent pairs,16phases/4s, every RGB channel min0/max25 and full
4s repeat.91Ccases/4groups pass normal0.67s/ASanUB1.49s. Test-only changes,
no production threshold or SDKbody change. Broader11-ticket/27-row review is
in progress; no extra matrix review/completion flag is set by this block.
Physical meter/gate/source/current/short timing remain pending. Details:
tools/SAFETY_ACCEPTANCE_EXAMPLES.md. Goal active.


## Power/Safety/row/LED original rows — 16 December 2026

11tickets/27originalrows individually mapped:21software pass,6explicit physical
measurements pending (100mA/multimeter±2mA, A0voltage/floating, P/Noscilloscope,
VPORT3.3V, LEDmeasuredcurrent, realshort~1ms).92Ccases/4groups normal0.80s/
ASanUB0.88s; native row_threads1/1 normal0.46s/sanitized0.53s with actual host
Safety/Runtime and modeled sensor/IRQ. New disconnected-sensor case proves
PowerReadFail->Safetytrip/outputoff/history+event. FaultLED checks exact orange
25/12/0, dark, orange. No physicalrow is certified from simulation/source.
40immutable ticket review snapshots checked; wholecompletionflags unchanged.
No productionbody/deadline/capacity/SDK change. Details:
tools/ACCEPTANCE_SAFETY_ROWS.md. Goal active.


## I/O/device original rows — 16 December 2026

8tickets/19originalrows individually mapped:15softwarepass,4physicalpending
(2V±30mV,100realQwiicreads,actualDS18ROM,actualTMP102/PC interval display).
98Ccases/6groups normal3.51s/ASanUB4.37s; native registry/health2/2normal3.59s/
sanitized6.13s sequential. New realFlow/bytecode LED-on fixture configuresdeclared
row2OUTPUT, writeshigh, returnsvalue1/statusOK; command99reject, other15rows
input/HiZ. Row5actualpin_read undeclared and fourth-errorstate explicit. DEV03
algorithmat3/D35 preserved despite beyond3 diagram; literal4throwholds. FivePRG
source snapshots deliberately updated afterall originalnamedassertions rerun;
other35unchanged,48total snapshots verified. No production/deadline/capacity/
SDK/hardware change. Details:tools/ACCEPTANCE_IO_DEVICES.md. Goalactive.


## Measurement/generator original rows — 16 December 2026

5tickets/10originalrows mapped:6softwarepass,4physicalpending(1.2V±30mV,
1kHz±0.1%,reference1V±50mV,10kHz30%oscilloscope). Existingexactcases cover
10ms/1MHz/row2pre20%10000samples/trigger2000/40chunks, secondCaptureBUSY,
100Hz1s100pubs,15mAmodelbound,5MHzreject.40Ccases/4groups normal1.44s/ASanUB
1.54s; meter/sampler/capture native3/3normal1.26s/sanitized1.43s sequential.
NativeCapture30ms1kHz/trigger6 is concurrentmodel evidence,notESP1MHzbenchmark.
Existing tests already cover originalexamples: no duplicate test or production
change.53immutable ticketreview snapshots verified; prior48unchanged,whole
completionflagsfalse. Details:tools/ACCEPTANCE_SIGNALS.md. Goalactive.


## Safe exit correction and System original rows — 16 December 2026

Real SYS03 mismatch fixed: confirmed ExitSafeMode now reaches canonicalSTANDBY,
notIdle. Saved code attaches through Runtime STOPPED/no instructions untillater
explicitStart. Durable next-safe fence protects partial counter/flag writes;
failedfinalcommit rolls backSafe and actualsimrestartkeepsSafe despitecount0.
WrongHiZ/NVSfailures preserveSafe/slot/stoppedstate. Emptyconfirmation alsoholds
canonicalwaitingstate. Requestreplyisepochscoped; pendingmutatorsblocked.
16rows/9SET-SYS-HLT-LOGticketsmapped.13affectedPRG/IO/DEV/DRVsource snapshots
deliberatelyrevalidated;40othersunchanged,62reviewedtotal/wholeflagsfalse.
Fullapp144/144normal431.78s/ASan553.17s;laterhostfaultcontrol/extraassertions
coveredby87currentcases/5groupsnormal2.49s/san3.28s. Core5hashesidentical.
Fullnative37/37normal210.13s/san212.21s sequential; realdemo0xFFF0test1/1pass.
All4SDKbuildsrollbackenabled; board1437072B(+640), demo1432016B(+688), bench/echo
byteidentical. Selectedtargetsymbols: manager280->288,+16Bsafe_exit+2x1Bflags,
26Bselectedstaticdelta only,notfreeheap/stackproof. NewactualboardimageSHA
77f4a62ea63f5731ec08c1c6a849bd88ba404f436c1daf7097c22b4a50d546d6 passesstrict
esptool andFlowSIMcopy/readback2807chunks/2810requests/3casesnormal+san. NoESP
imageexecution/newversion/physicalproof. Initialthirdcommitfaulttestwaslate
(deferredsettingsnotification); correctedSIMscheduledprewritefaultandownunit
casepass. FactoryresetnowcheckedafteractualSIMrestart/firmwarerecreate; Safe
RGBbreathcheckedthroughSystemall16LEDs. Details:tools/SAFE_EXIT.md and
tools/ACCEPTANCE_SYSTEM.md. Goalactive; noflash/eFuse/commitpush.


## Debug original rows — 16 December 2026

Five tickets/eight rows reviewed: seven software passes, DBG-01 million-
instruction <1% timing measurement remains open. Added exact zero-based PT2
one-byte Step and two independent running PTs;39cases/3groups normal0.57s/
ASan0.81s and existing native integration normal1.76s/san1.80s. No production
source change, no ESP rebuild/flash.67 immutable ticket reviews; whole flags
still false. Details:tools/ACCEPTANCE_DEBUG.md.


## Original CAN/topology/remote-device/quota rows — 16 December2026

17rows/10tickets mapped to actual tests.12groups/143Ccases normal13.38s/san15.77s;
newtwo-process remoteLEDVM->service201->realBbytecode/pin and targetedReadRows
normal4.51s/san5.20s;4nativeCAN/tunnel/discovery/quota groups/profile pass.
77immutableticketreviews, previous67unchanged; all106wholeflagsfalse.
New3testfiles+testCMake only, noapplication/SDKchange. Physical2boardCAN,
GPIO/sensor/current/timing/common gates deferred. See tools/ACCEPTANCE_CAN.md.


## Firmware/radio original rows — 16 December2026

8tickets/11rows reviewed:7softwarepass,4physicalnewimage/spike gates remain.
42groups/profile and2nativegroups/profile pass. Exact BLEStatusmatchesUSB;
TCP/BLEprogramloading,3processOTAorder/cut/corrupt/hang/disconnect and
actualsecurepairing/replaychecks covered. Modelnewslot is not ESPnewimage
execution; RADIOspikephysicalmemory/CPU/ADC2measurements unperformed.
85immutableticketreviews, previous77unchanged; all106wholeflagsfalse.
Noexecutablechange/newSDKbuild/flash. See tools/ACCEPTANCE_FW_RADIO.md.


## DBG01 million-instruction follow-up —16December2026

The original disabled-debug timing gap above is now covered by explicit host
measurements:21alternating paired1millioninstruction samples/path/profile,
absolute median delta<1percent normal and ASan/UBSan. All rawsamples retained;
defaultCTest checks identicalwork/state without a noisy timing gate. Isolated
test includes unchanged productionTU solely to expose staticrun_fast baseline;
noapplication/ESPproductionchange. OnlyDBG01review deliberately updated; other
84reviews current/unchanged. This is not deployedELF or physicalESPtiming proof.
Details:tools/DEBUG_COST.md.


## Original foundation and HAL rows — 16 December 2026

Reviewed 21 tickets and 65 original rows: 30 software/stage/build passes,
33 physical rows pending and 2 hosted CI rows pending. All 106 ticket reviews
are now current; the previous 85 are unchanged. Whole completion remains false.
Historical Git revisions prove the initial scaffold and the 22-test FND-04
stage. Separate current checks verify tagged/untagged banners, exact SDK include
rejections through presets, platform SDK configuration and compilation of an
added C file without a CMake edit. The 27 component groups (172 C cases) pass
normally and with ASan/UBSan; later strengthened entry/generator checks pass
in both profiles, with all 10 Python generator cases. Added full comparison of
16 BSP rows and 80 catalogue entries. No application or ESP production change.
UART expansion pins remain unconfirmed; GPIO43/44 overlap SPI and the console.
See tools/ACCEPTANCE_FOUNDATION_HAL.md. No hardware run, flash, eFuse or push.


## Final current local verification — 16 December 2026

All 106 ticket reviews and 256 original rows are mapped, with current source
snapshots. There are 201 software/stage/build passes, 52 physical rows pending,
2 hosted CI rows pending and 1 PRG-01 conflict. The complete current suites pass:
146/146 normal, 146/146 ASan/UBSan, and 37/37 native per profile. Four SDK profiles
rebuild; image integrity, IRAM placement and actual-image simulated transfer
checks pass. Three isolated SDK boot fixtures (0.1.0, 0.1.1 and stalled 0.1.2)
are prepared and have never been flashed. Whole completion remains unproven.
Current details: FINAL_VERIFICATION.md, final_verification.json and
PHYSICAL_ACCEPTANCE.md.
