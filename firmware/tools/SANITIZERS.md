# Host sanitizer and concurrency checks

Use a separate build directory; do not replace the ESP toolchain or the Mac's
selected developer directory. These checks cover host memory/UB and the listed
concurrent software scenarios, not ESP heap/stack/RF/cache/IRQ/timing behavior.

## Check the runtime before a long test run

On this Mac, AppleClang17 from Xcode hung before main even in a freshly compiled
minimal program. An actual live stack sample shows ASan's initialization lock
being reentered through its memory-map walk, dyld's Swift block allocation and
malloc. This matches the upstream [LLVM runtime issue200447](https://github.com/llvm/llvm-project/issues/200447).
Do not treat that startup hang as a firmware test failure, suppress sanitizer
checks, or merely keep increasing timeouts.

The already installed Command Line Tools compiler AppleClang21.0.0.21000101,
with its MacOSX26.5 SDK explicitly selected, passed a safe probe and detected a
deliberate heap overflow. No installation, global CC change or xcode-select
change was needed. Verify any other compiler/runtime independently, rather than
assuming a version number alone proves that sanitizers execute.

A minimal runtime control is:

```c
#include <stdlib.h>
#include <stdio.h>
int main(int argc, char **argv) {
    (void)argv;
    volatile size_t index = argc > 1 ? 8 : 7;
    char *p = malloc(8);
    if (!p) return 2;
    p[index] = 42;
    printf("ASan control: %d\n", p[index]);
    free(p);
    return 0;
}
```

Compile with the same compiler/SDK and -fsanitize=address. Running without an
argument must succeed; running with any argument must fail with an actual
heap-buffer-overflow report. A safe-only successful probe is insufficient.

## Reproduce the verified local configuration

From the firmware root, use the installed compatible compiler explicitly:

```sh
cmake -S . -B build/asan-clt21 -G Ninja \
  -DSBB_TARGET=sim -DSBB_BOARD=backbone \
  -DCMAKE_C_COMPILER=/Library/Developer/CommandLineTools/usr/bin/clang \
  -DCMAKE_OSX_SYSROOT=/Library/Developer/CommandLineTools/SDKs/MacOSX26.5.sdk \
  '-DCMAKE_C_FLAGS=-fsanitize=address,undefined -fno-omit-frame-pointer -g -O1' \
  '-DCMAKE_EXE_LINKER_FLAGS=-fsanitize=address,undefined'
cmake --build build/asan-clt21 -j4
UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1 \
  ctest --test-dir build/asan-clt21 --output-on-failure
```

Select a Python environment containing the repository's generator dependencies
with -DPython3_EXECUTABLE=/path/to/python if necessary. Existing Unity sources
can be reused with -DFETCHCONTENT_SOURCE_DIR_UNITY=/path/to/unity-src to avoid a
new download. The verified run used the same local Python/dependency versions
as the existing SIM build. Some cases require loopback socket access.

For all five real POSIX context threads, configure a second directory with the
same flags and -DSBB_SIM_THREADS=ON, then build it and run:

```sh
SBB_SIM_TRACE_RESET=1 UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1 \
  ctest --test-dir build/asan-native-clt21 -R '_threads$' --output-on-failure
```

SBB_SIM_TRACE_RESET records each context/engine join; it does not change the
shutdown order, firmware deadlines, fault policy or test assertions. Normal
native checks use build/twin with the same thread-group selection. The CAN
proxy fixture's existing /4 clock contract and all count/rate/deadline bounds
are retained. An observation timeout does not prove a running process stopped.

No ASan checks were disabled in the verified configuration; leak-detection
policy was left at the runtime default. These results do not certify
LeakSanitizer, ThreadSanitizer, every interleaving, or physical ESP execution.
The registered i2c_shutdown_threads case removes the actual simulated INA226
after a powered row and enabled VPORT are confirmed. It requires the public
PWR_READING_FAILED intervention, row2 affected, output inhibit and VPORT cut;
then immediately resets without waiting for Runtime cleanup-complete. All five
contexts and the engine must join. The15s test watchdog diagnoses a hang without
changing firmware deadlines. The standalone forensic precursor also passed
ASan/UBSan with a175us maximum engine sleep and all joins observed.

Historical CAN/Safety/I2C/teardown episodes still require their own reproducible
cause/evidence; this observed successful fault path and a passing run are not
retrospective explanations of every old intermittent episode.

## Findings corrected during this audit

- CAN test reassembly now reserves604 wire bytes, validates capacity/CRC, then
  copies only the payload. The maximum602-byte payload assertions remain.
- The partial boot-confirmation fixture reinitializes health after simulated
  restart, before using its lock. It retains the original trial deadline test.
- Native quota uses its declared gateway-status boundary; native meter performs
  actual settings initialization for factory ADC gain. The remote native peer
  now supplies real independent7168/2000 wire proofs and matching sample time.
- CLI sequence/snapshot tests still check every application message, while
  allowing legitimate gateway-addressed keepalive PINGs during slower C-codec
  subprocess runs. They do not suppress unknown commands or page checks.
- Production pulse middleware accepts byte-addressable, potentially unaligned
  VM buffers. It still supplies the same aligned count*4 staging to the HAL;
  its input/output copy operations no longer carry an invalid word-pointer
  alignment promise. Tests cover offsets1/2/3, snapshot/guard/completion
  semantics and the existing actual VM/native pulse program.

Physical tests, flash/eFuse writes and global machine reconfiguration are not
part of these host checks.

Final verification: full cooperative ASan+UBSan126/126 (553.60s), normal native
26/26 (97.66s), ASan+UBSan native26/26 (98.77s), plus changed ordinary SIM
regressions5/5 (5.33s). All final process handles terminated0. Native groups
include the added I2C-fault reset; every traced context/engine join completed.
These are all registered *_threads cases, not a claim that every generic
cooperative unit is meaningful under wall-clock native HAL, or that every race
or historical failure has been explained. No checks were suppressed; ASan
runtime options were unset and UBSan halted on first error. LSan/TSan/physical
coverage is not claimed. Logs /tmp/asan-clt21-final-full-tests.log,
/tmp/causality-final26-native-tests.log, /tmp/asan-native-clt21-final26-tests.log.
Three ESP builds pass with unchanged image sizes15e770/65650/15d360; target
PulseJob32B/16jobs512B and other audited control sizes unchanged. No flash/eFuse,
commit or push. Host evidence and exact limits are in tools/SANITIZERS.md.


## Active-capture I2C and Safety scheduling audit — 2026-12-15

Eight native CAN cases use actual firmware contexts, a real wire peer and the
existing capture program: missing/delayed INA226 during analog/digital capture,
immediate reset after the public Safety fault (four cases), terminal CAN abort
before reset (two cases), and a controlled Safety-context gap (two cases).
The last pair pauses only Safety until its current snapshot is at least5ms old;
an actual HAL I2C read still returns the expected sensor bytes while paused.
After resume, the public PWR_READING_FAILED fault inhibits the row, removes
VPORT, and produces actual CAN MEAS_ROW_NOT_READY (0x0401), without samples.
Every case verifies all contexts are gone after real reset. Firmware3ms snapshot
freshness,50ms watchdog and existing native clock ratio remain unchanged.

This establishes a causal stale-snapshot route matching the historical error
signature, including an old run with only996us maximum HAL-engine sleep. It
does not identify the exact scheduling gap in every historical run, prove an
old teardown timeout's cause, or certify physical ESP scheduling. No speculative
shutdown-order patch or relaxed firmware deadline was introduced.

Final native verification:34/34 normal (199.75s) and34/34 ASan+UBSan
(201.31s), including all eight added capture-fault cases. No sanitizer errors.
Production source is unchanged from the prior sanitizer checkpoint; its three
ESP builds and target memory audit remain applicable, with no new hardware
claim. This finite audit adds causal evidence; ticket count remains102/106.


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
