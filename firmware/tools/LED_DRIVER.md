# LED driver ownership and diagnostics

HAL-13 uses one atomically reserved private48-byte GRB snapshot. Admission copies
all16 RGB triplets before publishing work. A concurrent/reentrant caller gets
HAL_BUSY; null input is rejected without creating work. A failed worker creation
releases the reservation and returns SYS_OUT_OF_MEMORY without a terminal notice.
The worker may preempt its creator safely: PREPARING is not published work.
Cold admission still creates a FreeRTOS task; no physical admission latency is
claimed. Successful admission returns ERR_OK; subsequent SDK failures are terminal
status, rather than a refusal after part of a frame has already been queued.

One persistent task,3072 requested stack bytes, priority3/core0 (approved DEC-SYSTEM-FAIRNESS-20261216), owns SDK handles.
It sleeps on notification when idle. RMT configuration stays16 pixels,10MHz,
4/8 and8/4 ticks, GRB/MSB first, queue depth4, followed by300us low reset. The two
transmits are nonblocking SDK submissions. Only this worker uses the channel.
No custom ISR publishes application notices or changes shared admission state.

After submission, rmt_tx_wait_all_done polls in10ms waits. In the actual local
SDK5.5.4 source, a partial wait timeout preserves the remaining inflight count.
The worker does not retransmit data or reset while draining. A reset submission
failure therefore drains the already accepted data before cleanup and HAL_IO.
A50ms recovery guard is checked after waits; SDK waits can span more than one
transaction, so it is not a hard50ms retirement bound. On a stuck wait, status
is HAL_TIMEOUT, followed by checked disable/delete before terminal publication.
Other SDK wait failures use HAL_IO. The original error is retained if cleanup
must be retried. There is no replay of a possibly transmitted prefix.

Partial initialization and failed transmission clean up in ownership order:
disable if enabled, delete channel, delete encoders. Each successful release
clears only that handle. SDK refusal retains the owner for a later worker round;
new work remains busy, buffers are not overwritten and no terminal falsely
asserts completed cleanup. Permanent cleanup failure can therefore retain the
job indefinitely. After cleanup/normal drain, a full application queue retains
the exact operation/status and retries publication without replaying hardware.
With a valid queue exactly one terminal notice is sent, length0. A null queue
requests no notice and retires internally. A receiver must tolerate transient
HAL_BUSY if it preempts the sender between notice enqueue and state retirement.

The local SDK implementation of enable, disable, delete and wait was inspected
in addition to their headers. This reasoning is specific to the pinned5.5.x
SDK; it does not replace physical interruption/cache/SMP/power-loss testing.

## Diagnostic commands

`leds R G B` accepts complete unsigned bytes0..255. `leds_rainbow S` accepts
positive seconds with a checked50-frame multiplication. Missing/extra arguments,
negative/trailing-junk/overflow values are rejected before hardware calls.
Both use a private correlated completion queue. A single write's diagnostic wait
is1s; rainbow also respects its absolute requested duration. Timeout, queue error
or unrelated notices retain the pending operation. A later command polls its
terminal notice before admitting another; old results cannot complete new work.
RGB arrays may be local because both target and SIM copy them during admission.
CPU-load errors are reported rather than printing a successful-looking value.
Fifty updates/second and the existing quarter-brightness wheel are unchanged.

## Evidence and limits

The archived old source reproduces dropping a notice under queue pressure and
admitting another operation (firmware-led-hal-before-tests.log). Seven new cases
compile the actual target body against modeled SDK/task effects: queue pressure
and exact retirement; failed worker creation/retry/preemption/reentrancy; copied
GRB/warm reuse/null notice and reentrant SDK calls; each partial initialization
failure with retry; data/reset failure without prefix replay; timeout with failed
disable retaining ownership; wait/delete/encoder cleanup errors retaining owners.
Each case starts from a modeled cold boot; explicit warm paths remain within
cases. Controlled scheduler yields are not a real FreeRTOS/SMP scheduler proof.

Seven actual bench-body cases cover arguments/setup, all16 RGB bytes, errors,
invalid lengths, late/unrelated notices, exact50 frames/1s and500 frames/10s,
CPU-load failure and bounded duration. Nine PWM/IRQ diagnostic and ten existing
LED-manager cases also pass:4/4 groups,33cases normal0.37s and ASan/UBSan0.49s.
No full cooperative/native suite rerun is claimed for this target-only driver
and bench change; SIM runtime behavior is unchanged.

SDK builds: board0x15eb10, bench0x664d0, demo0x15d720, usb_echo0x36cc0. Bench marker
appears only in bench. Actual board ELF contains88B of named driver state,
including48B snapshot, three4B handles,4B task handle,4B atomic state,8B deadline,
8B Completion,2B result and two1B flags. This sum excludes linker padding and
SDK runtime allocations. The new3072B requested worker stack and its task control
block consume internal runtime memory: free heap, fragmentation and stack peak
remain physical acceptance gates. Waveform/flicker/<5% load are not certified
by the host model, successful build, image size or static object sizes.
