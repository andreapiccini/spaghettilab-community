# CAN common time and source-domain leases

Status: production TimeSync, reboot reconciliation and bounded source-domain
leases implemented. Whole-ticket count stays102/106; this is not physical timing,
authentication, all-partition/data-matrix or full-goal certification.

## Precision clock and authority

Physical linked USB/WIFI/BLE Flow ownership is read as one atomic snapshot;
a CAN tunnel is never TimeSync authority. Standard subject7168 is priority3,
7-byte PREVIOUS successful actual-TX timestamp, nominal900ms period (100ms margin
against its1s maximum). Only the matching HAL actual completion supplies it.
Failure, owner/node loss, expiration and stale results cannot forge a timestamp.
Receivers correlate consecutive5-bit transfer IDs and original HAL RX times;
lower node-ID wins and freshness expires after three measured intervals.

Phase is a separate checked signed mapping. HAL monotonic clocks, local timers
and watchdog deadlines are unchanged. Standard510 reports MONOTONIC_SINCE_BOOT,
unknown variance(INFINITY), unknown TAI; it does not return current time.

After a3s boot guard, a physical owner surveys observed peers via unchanged
service203 spaghetti.ClockWitness.1.0 (request8B challenge; response24B challenge,
UID,56-bit common microseconds, mapped/authority flags). Exact size, reserved
bits, nonce, TID, source,100ms own lifetime and known management UID are checked.
One query stream gives >=3.2s TID reuse and recycles one response RX session,
without125 permanent destination sessions in the fixed16KiB Canard arena.

Observed unanswered peers block initial local epoch creation even after their
heartbeat expires. Round-robin census32s covers all124 remote IDs. An existing
mapped witness seeds an unmapped gateway; an authority continues discovery after
mapping and advances to a greater validated snapshot if ahead by >100ms. Older
or equal snapshots cannot rewind it. A mapped receiver rejects a standard phase
replacement backward by >100ms, retaining holdover for a rebooted owner to query.
This numeric maximum policy is not absolute-time ordering of independent epochs.

## Full-time source compatibility

New private subject2000 spaghetti.ClockDomain.1.0 carries56-bit common
microseconds, one stable bit and seven zero reserved bits (8B payload, two
classic CAN frames). It is priority1, nominal1Hz, with100ms original admission
lifetime. Every MAPPED node may announce; this does not grant TimeSync authority.
ClockWitness replies may prompt a snapshot, rate-limited to one per100ms.
No Value/Event wire format, HMAC/radio contract or existing ID is repurposed.

This is an enqueue-time compatibility snapshot, NOT precision synchronization.
The receiver requires exact size/reserved bits, valid bound node, original RX
age<100ms, stable state, a usable local map and full common time agreeing within
100ms at original RX. Node/UID/ownership still comes from existing management
binding. CAN is not authenticated: this is not proof against forged CAN traffic.
Older firmware lacking ClockDomain is unproved; all data participants must be
updated. Control/discovery protocols retain their formats.

A received Value/Event is usable only with a current source lease. Its lifetime
is <3s from ORIGINAL snapshot RX, not processing time. A16-bit millisecond lease
stamp fits existing source-table padding; a full64-bit maintenance boundary
clears expired proofs across long pauses, so65536ms cannot resurrect a lease.
A mismatched or unstable snapshot revokes proof. Old callbacks cannot undo a
newer source lifetime. New binding starts unproved; compatible continuous
snapshots renew expiry without replacing cached sample origins.

First proof/recovery creates a new RX lifetime through the existing binding
path. It invalidates Bus sharing scopes and Canard listener history before data
can commit, and rejects packets whose original RX predates proof. Expected source
generation guards a concurrent rebind. Quality callbacks can reenter binding:
no bridge lock is held through those callbacks. Previously converted cached
values retain their real local origins; expiry/revocation also marks them
UNREACHABLE and fences previously captured Bus sharing scopes. Expiry is
processed at the next CAN receive round, independently of incoming samples.

## Boot, phase and address fences

Outgoing DATA waits3.2s after boot and a stable snapshot admission. A significant
phase change similarly holds DATA and old RX for3.2s, purges encoded Canard
clock/value items, retires old completion correlation and clears announced state.
The guard exceeds the3s remote proof lease plus100ms old snapshot admission and
D34's10ms delivery target. Missing new announcements therefore cannot keep an
old proof valid when compliant peers resume new-domain data. This reasoning
assumes the declared software deadlines/delivery bound; physical ISR/worker and
bus timing remain final hardware gates.

The phase anchor detects cumulative corrections >100ms, not only one large
step. Probe-active node conflicts suspend data. Node reassignment preserves the
common map but restarts the fence and announcement, avoiding reuse of another
node number's old proof. Initial incoming data can work before our TX boot fence
if its source proves compatibility; a cold receiver has no old receive lifetime.
Pending32 local observations retain their original timestamps while held.

## Timestamp expansion

Value/Event stamps remain common16-bit milliseconds. Outgoing deadlines are
clipped before the32768ms ambiguity boundary with110ms snapshot/D34 margin and
at most1s after admission. Future/unrepresentable/expired samples are rejected,
never relabeled as newly sampled. Ingress expands around ORIGINAL HAL RX and
converts to receiver-local monotonic time. A future origin >100ms is rejected;
within bootstrap uncertainty it is retained but marked STALE, including Events.
Processing delay does not relax that check. Stale clock reference degrades GOOD;
normal application age/UNREACHABLE rules still apply. Command201/D36=100ms is
unchanged and is not certified by these clock tests.

## Capacity and verification

Target CanClock72B and ClockNetwork176B (fixed PSRAM) preserve all IDs, tickets
and widths: duplicate last_seen/previous_rx storage was removed, boolean flags
packed, and redundant query/queued deadlines derived from existing admission
state. CanSource remains16B; ReceiverState adds one64-bit maintenance timestamp.
The extra subscription preserves192 application subjects with14 startup and
five lazy response subscriptions in the existing192+20 capacity. CanSession
remains256x4B; internal HAL descriptors remain17x72=1224B. No new task/timer,
allocator outside Canard, buffer cut or reserve reduction.

Verified:108/108 full cooperative SIM (139.82s), scoped UBSan14/14 (27.70s),
17 pure core and33 binding cases, and three actual firmware-process clock
scenarios. New cases reproduce a65.536s alias as fresh data, then reject it;
cover matching/mismatched proof, old queued RX after proof, expiry/renewal,
65536ms lease wrap, unstable revocation, stale Bus scopes/callbacks, cumulative
phase changes, reserved ports and real UID-based node reassignment.

Native can_threads1/1 passes (16.65s) with all five real contexts: independent
peer TimeSync/Domain encoders,10s older network time, real3.4s startup warmup,
then original10s steady rate/counter checks, silence and actual clock/heartbeat
recovery. No state/clock pokes or weakened steady bounds. This one result does
not certify all native intermittent CAN/Safety/I2C/teardown cases or ASan.

ESP-IDF5.5.4 board/bench/demo pass:0x15d540/0x64d80/0x15c110. Logs
/tmp/can-domain-final3-*. Target audit hashes the ELF/config. Combined actual
2MiB model peak2088954 leaves8198B, only6B above the unchanged8192B reserve;
see platform/radio_core/MEMORY.md. This is raw requested-byte accounting, not
actual SDK/internal heap or fragmentation evidence. Maximum301-type-state graph
plus all workloads is still not proved.

Remaining clock acceptance: complete mixed-data/asymmetric-isolation process
matrix, physical precision/latency/ACK and interrupt/cache/recovery bounds. The
SIM completes TX at capture and later models delivery; it is not bit-accurate
arbitration or a real ISR. Other mandatory firmware audits and all physical gates
remain open. No flash/eFuse, commit or push.

## Directed data-loss audit, 2026-12-15

Three new actual firmware-process scenarios exercise the real USB topology,
loader, TMP102 polling, VM, clock proofs and GPIO: A publishes a Value, B runs
the LED consumer, C remains a live clock witness. Faults selectively remove
A-to-B ClockDomain frames, all B-to-A frames, or both A/B directions; unrelated
traffic continues. Data and heartbeats continue in the proof-only case. A
changed source reading cannot overwrite the invalid cache. Restoring delivery
reacquires the production proofs and recovers the application without reboot;
all three clocks agree within the fixture's10ms software tolerance.

The proof-only case exposed cached GOOD data surviving source-proof expiry:
clock_sweep previously cleared admission only. It now records one pending bit
inside the existing CanSource bitfield. The next receive round uses the normal
expected-generation binding transition to mark cached topics UNREACHABLE,
retire old Bus scopes and refresh listener history. No callbacks run under the
receiver lock; a new proof/rebind supersedes pending expiry. Two unit cases
cover cache/scope retirement and recovery before pending expiry maintenance.

Reverse-only loss also blocks the required full-topology challenge/reply; its
failure safely unbinds the source even while A-to-B data/clock frames arrive.
This fixture checks that conservative behavior and actual recovery. It does
not require continued consumption after the topology proof becomes invalid.
The existing heartbeat-only boundary case now renews its independent clock
proof without publishing new samples; its original exact3s notification and
SYSTEM_ACTION assertions are retained.

This matrix covers a Value/LED consumer and a third clock witness. It does not
certify mixed Value/Event graphs under independent authorities, every reboot
partition combination, physical ACK/arbitration, nor native/MCU timing.
CanSource remains16B and ReceiverState9728B in target DWARF; no persistent
allocation or data-capacity change. Additional acceptance gates remain open.

Verification: three new process scenarios plus clock unit group4/4 (33.19s);
UBSan can_bridge/clock_network/topology_discovery3/3 (0.32s:32/35/22 cases);
native can_threads1/1 (16.62s), scoped concurrency evidence only. Full SIM run
completed113/114 (184.69s), failing solely the old heartbeat fixture that let
its independent clock proof expire. After the fixture renewal above, the rebuilt
can_bridge group passes1/1 (0.29s), with all32 original cases/assertions retained.
Production source was unchanged between that full run and targeted rerun. This
is combined regression evidence, not a claimed single-run114/114 green result.
All three ESP builds pass: board0x15e770, bench0x65650, demo0x15d360. Audit
work/firmware-can-expiry-memory-audit.json hashes the actual board ELF/config;
all audited sizes and static section sizes match the preceding GPIO baseline.
No physical tests, flash/eFuse writes, commit or push.

## Independent authorities with live Value/Event applications, 2026-12-15

Two new three-process cases create independent common-time domains through
separate real physical Flow USB clients, with no clock/owner setter. A is
initially isolated from B/C; B has its own USB authority and C witnesses that
component. The measured phase difference exceeds100ms. Topology and programs
are loaded over each physical USB while separated, so no remote CAN setup
shortcut supplies a clock proof.

The intermediate stage permits actual heartbeat/discovery/topology, Value,
Event and ClockDomain traffic, while removing only cross-component7168 and203
clock-reconciliation frames. Both mapped domains remain different for4s.
Actual production Value/Event frames are counted at delivery; neither the
received cache nor the event-consuming protothread becomes usable. The mixed
program publishes sensor-driven events alongside the ordinary driver Value;
a separate receiver protothread republishes delivered events as event_seen.
This verifies event consumption, not just an empty local event cache.

After restoring reconciliation, each newly observed GOOD Value commit checks
that A/B common time agrees within the declared100ms admission bound and B is
fresh. All three eventually become mapped/fresh and agree within the fixture's
10ms tolerance while retaining the greater common-time epoch. A fresh32->28C
sensor change reaches both the Value/LED and Event consumer, without reboot.
The third witness can still be in holdover at B's first usable scalar; the
fixture separately requires all three fresh after1.5s of continued TimeSync.

Only test programs, observation tooling and registration changed in this audit;
no production firmware behavior/allocation changed. The read-only READ command
uses actual internal_bus_read; it does not set Bus values, quality or time.
Coverage is scalar Value+Event with one publisher and one consumer plus clock
witness. Byte events with partial transfers across domain changes, every reboot
partition combination, physical delivery/timing and other open audits remain
separate gates. The software scenario does not authenticate CAN traffic.

Final verification: full cooperative SIM116/116 (187.44s), single terminal
exit0 run /tmp/independent-mixed-full-tests.log. New independent Value/mixed
Value+Event cases also pass UBSan2/2 (30.94s), with153 actual cross-domain
Value frames and153 Event frames in the mixed case rejected as unusable, and
59 subsequent GOOD Value observations checked against matching/fresh clocks.
Evidence captured in work/firmware-independent-data-process-evidence.json.
Production sources/allocation unchanged; prior three ESP binaries/builds and
memory audit remain the production evidence, not newly rerun hardware tests.
No physical tests, flash/eFuse writes, commit or push.

## Mixed-event isolation, reboot and partial-transfer audit, 2026-12-15

The three directed-loss process scenarios now also run the mixed sensor Value
and scalar Event programs. With source ClockDomain-only loss, reverse-only
loss, and A/B bidirectional partition, received quality becomes unusable and
the LED turns off. The separate event-consuming protothread stops advancing:
a fresh32->28C source reading cannot reach either received cache while invalid.
Restoring delivery recovers both consumers with a new29C reading. Proof/reverse
cases count actual Event frames delivered despite the fault; partition cases
intentionally deliver none across the cut. The original Value-only cases stay.

A fourth mixed case isolates A from both surviving peers, reboots the actual
source firmware, resets its local time through the ordinary reboot path, then
uses a fresh physical USB Hello. Its persisted program resumes automatically
and is confirmed running through real Status (a redundant Start is correctly
rejected for an already active program). B/C retain common time. While isolated,
new source data cannot keep the old receiver usable. After reconnect all clocks
retain the surviving epoch, and both Value/LED and Event consumers recover.
No clock, handler, source lifetime, program state or Bus value is injected.

Five wire-level cases extend the actual bridge unit group to40 cases: a positive
control for an eight-byte/two-frame Event; first-frame admission just before
clock-proof expiry with tail after expiry/recovery; unstable-domain revocation;
a stable full snapshot in the65.536s alias domain; and a queued old first RX
processed only after the new proof. Old tails/old original RX cannot deliver an
event or update its cache, whereas a newly encoded transfer subsequently does.
Expiry is observed2us after the first frame; the tail follows2ms later,
avoiding a transport-timeout explanation.
CRC, start/end/toggle bits and original HAL timestamps are actual wire inputs.
These are protocol-boundary tests, not three running hardware devices.

The finite software matrix now covers original unequal boots, gateway/follower
reboot and synchronization loss, isolated gateway epoch retention, independent
USB authority convergence with Value/Event data, directed proof/reverse/partition
faults with both consumers, source reboot while isolated, and partial Event
lifetime fencing. This closes the listed mixed-data/asymmetric software coverage
gap for these contracts. It does not certify every possible fault interleaving,
physical timing/ACK/cache/IRQ, full native concurrency, or other radio audits.
Only test registration/fixtures and documentation changed in this audit;
production behavior, target binaries and memory allocation remain unchanged.

Verification: original Value cases + three mixed-loss cases +40-case unit group
pass SIM7/7 (74.78s) and UBSan7/7 (68.77s). Added source-reboot case passes SIM1/1
(13.20s); final UBSan source-reboot+40-case unit rerun2/2 (11.79s). These are
scoped results, not a claimed full120-group run. Prior full116/116 remains
regression evidence for unchanged production. Logs /tmp/mixed-partial-final-*
and /tmp/mixed-reboot-tests2.log, /tmp/mixed-reboot-final-ubsan-tests.log.
No physical tests, flash/eFuse writes, commit or push.
