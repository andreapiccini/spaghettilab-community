# Combined CAN/program/radio memory audit checkpoint

The full goal remains open. This checkpoint proves a bounded software capacity
case, not actual free heap or an all-workloads/physical acceptance claim.

## Repeatable software case

The entry integration fixture starts the complete firmware with a strict2MiB
hal_big_alloc limit, including the fixed768KiB VM zone, both512KiB capture and
recorder buffers, package/staging and both topology plans. It then declares192
received CAN topics, installs every real CAN subscription, receives one actual
wire transfer per subject and verifies each committed Bus value. These are
active libcanard RX sessions, not empty topic declarations or reserved bytes.

The fixture configures Wi-Fi, BLE and protected PAIR through the real USB Flow
handler, leaving both HAL links LISTENING. Common HAL/Flow buffers are actually
allocated. Since SIM has no platform SDK workers, it additionally charges two
512-byte private-backend bounds; both real ESP structs have matching compile
assertions against HAL_RADIO_BACKEND_PSRAM_MAX. This is a conservative platform
state charge, not a claim that SIM runs Wi-Fi/NimBLE or measures their SDK heaps.

With all that persistent state live, the real verifier checks65535-byte code
in three structural forms: long straight line, dense JMP chain and unreachable
RET tail. Every transient block is released, and192 new transfer IDs/values
still reach the Bus afterward. Allocation failures are checked for cleanup.
The reserved8192bytes is never reassigned to VM/samples or claimed as capacity.

Latest64-bit SIM accounting (raw requested bytes, not allocator overhead):

| State | Bytes |
| --- | ---: |
| Complete fixed startup | 1987695 |
|192 active receivers + paired Wi-Fi/BLE +1024 platform-state charge + real histories | 2030039 |
| Peak across tested verification shapes/headroom phases | 2088954 |
| Strict2MiB capacity | 2097152 |
| Difference at peak | 8198 |

The fixture now activates the actual lazy histories while192 receivers remain
installed: a confirmed management route, a real device-command RPC and tunnel
RPC (then cancellation), all five built-in response-service subscriptions, and
an independently encoded incoming device request through the real CAN handler.
That request allocates the real64-entry result cache before returning an unknown
device result. The inventory boundary uses a fixture resolver backed by the
actual management UID/node/lifetime table; it is not another command dispatcher.
Together these real allocations add11832bytes. Allocating one record triggers
the entire bounded table, including all unused entries; none of those table
capacities is cut. The earlier14KiB synthetic headroom phase is still a separate
regression, not substituted for these real allocations.

This proves the tested maximum-size structural forms with all these histories,
not every concurrent job or the301-distinct-type-state graph simultaneously
with192+RF+histories. That remaining diversity/workload combination and actual
physical radio-CAN application/OTA delivery remain audit items. TCP-to-CAN
application/OTA software now has three-board cases in test/radio_stream/RADIO_CAN.md. Resource exhaustion
must fail closed; passing shapes do not promise every possible65535-byte graph
fits a finite type pool.

## Changes that make the case possible

Canard subscriptions use sparse eight-state groups instead of128 empty pointers
per subject. All source IDs0..127 remain in libcanard; bridge identity rules are
unchanged. Five direct tests use a real16KiB O1Heap for all128 nodes, replay,
ID wrap, timeout, failed vector/chunk allocation, payload relocation, replacement
and complete release. The upstream pin and local adaptation are documented in
lib/libcanard/LOCAL_CHANGES.md. No outside/unaccounted session allocator is used.

The bridge now reserves20 protocol slots alongside192 application subjects:
fourteen subscriptions are installed at startup, including four clock services/
subjects, with five lazy built-in response services. The application limit is
preserved. ClockWitness uses one recycled response RX session, not124 permanent
ones, and its own rate-fenced TID stream rather than destination TX sessions.

The topology roster keeps its frozen board snapshot and compact request/error,
rebuilding retry pages in the existing shared Frame. That removes4752 persistent
PSRAM bytes. Diff pages use the same paired acquire/send API; snapshot, busy,
eviction, retry and stale-session tests still apply. Locks are taken only after
inventory snapshots, not around registry/Runtime operations.

Two lossless verifier indexes reduce temporary memory. Instruction boundaries
use the first validated instruction in each256-byte segment (256bytes for
65535bytecode), then bounded exact decoding to prove a requested boundary.
This replaces the8192-byte starts bitmap, saving7936bytes. All decoder work is
charged to the same budget; exhausted work/watchdog errors survive nested proofs.
Tests span a five-byte instruction crossing byte256 and two chapters sharing
a segment: all interior operand targets fail while valid targets pass.

The pending work bitmap is indexed by actual leader number, with a bounded
inverse rank/leader lookup for the PC, instead of reserving one bit per code
byte. A dense JMP chain uses2731pending bytes instead of8192, saving5461more.
Instruction/target/leader semantics, exact joins and procedure reachability do
not change. Both indexes share the original work budget and heartbeat points.

The verifier can retry a dense-table OOM using lossless compact IDs after all
first-pass blocks are freed. Both passes share the original20-million-step
budget; invalid joins/graphs and limit failures are not retried. Scratch/table
allocation also checks the unchanged8KiB reserve. A301-distinct-type-state graph
is checked across three budgets at/below2MiB, with exact mismatched-join rejection.
There is no255-state cap, unchecked control flow or weakened return proof.

## Target layout evidence

Use the SDK Python environment and an unstripped ESP ELF:

```sh
python tools/audit_esp_memory.py --elf build/board/backbone.elf --config build/board/sdkconfig
```

This reads actual32-bit target DWARF types, static sections and configuration,
and hashes both input files. It refuses host ELFs. The current board ELF reports:

| Type | Target bytes |
| --- | ---: |
| CanardRxSubscription |48 |
| CanSubscription |72 |
| CanardInternalRxSession |32 |
| CanardInternalRxChunk |264 |
| WifiBackend |240 |
| BleBackend |96 |
| CanTxSlot |72 |
| CanSession |4 |
| CanClock |72 |
| CanSource |16 |
| ReceiverState |9728 |
| ClockNetwork |176 |
| RecorderState (static internal control) |192 |

The two512-byte private bounds therefore cover actual336bytes on this target.
The64-bit model conservatively charges larger pointer-bearing subscription
objects. In the checked SDK configuration NimBLE allocation is INTERNAL, and
SPIRAM_TRY_ALLOCATE_WIFI_LWIP is disabled. None of that measures dynamic internal
heap. Startup-only RAM, ROM reservation/recycling and cache regions mean a
linker-region remainder cannot be called the runtime free heap.

At the earlier combined-memory checkpoint board/bench/demo linked and the
complete SIM suite passed95/95; targeted
UBSan and native checks are separate. Final added budget-sweep cases are also
run directly. See the saved task report for current logs/results.

## Remaining gates

The TCP-to-CAN application/OTA software path now has six three-board process
cases (test/radio_stream/RADIO_CAN.md), each with the raw2MiB model. Full maximum
state-diversity/workload coexistence and physical delivery remain required. ESP SDK dynamic Wi-Fi/NimBLE/netif buffers, worker
and firmware task stacks, allocator overhead/largest block/fragmentation, CPU
load and throughput require measurements with the real radio workload. Physical
ADC2 coexistence, protected root, failure/reconnect and all other board gates
remain deferred to the final hardware stage. No flash/eFuse or RF test has run.
Other open goal audits are not closed by this memory checkpoint.


## CAN completion driver checkpoint

The replacement CAN backend retains17 internal descriptors:16 waiting slots
plus one hardware in-flight slot, preserving the legacy capacity. Target DWARF
reports72bytes per CanTxSlot:1224bytes in one fixed MALLOC_CAP_INTERNAL|8BIT
allocation. None of these IRQ-visible descriptors/payloads is in PSRAM. Up to16
tracked results remain owned until consumed and exert bounded backpressure.
No Canard heap, VM/capture/recorder buffer or application limit was reduced.
The CAN worker remains4096bytes, priority3/core0. Its SDK interrupt is allocated
on that worker's core; SDK mounting queue depth1 is never intentionally used
for a second frame. The old SDK32-item RX queue is replaced by direct bounded
ISR delivery to the existing firmware receiver queue.

Callbacks follow the SDK TWAI_ISR_CACHE_SAFE configuration. All three current
configs disable cache-safe TWAI, so moving only our callbacks to IRAM would not
provide cache-off operation. Initial unconditional IRAM callbacks and a permanent
startup semaphore exceeded the linker region; matching the SDK configuration
and using a startup-only yielding readiness check removes those unused costs.
These changes do not enable cache-off operation or certify physical accuracy.

The memory-audit tool now includes this actual target type and fixed pool charge.
SDK node/event-group/interrupt allocations, internal heap availability with both
radios and CAN, worker stacks, fragmentation and throughput still need real-board
measurement. A successful link is not a runtime heap certificate. The combined
maximum state-diversity/workload coexistence gate remains open. See
`middleware/can_bridge/CAN_DRIVER.md` for lifecycle/timeout limits.

At this later CAN-driver checkpoint the full cooperative SIM suite passes
104/104 and all3 ESP builds pass. This adds regression evidence, not proof of
the remaining maximal state-diversity/workload or physical heap gates.


The later active-request abort adds one cancellation byte inside existing
descriptor padding. Real target DWARF still reports72bytes per slot,1224bytes
for17 slots. Queue16+1, tracked capacity16 and worker4096/core0 remain unchanged.
No timer, extra task or heap allocation is introduced by an abort. Physical
scheduling/cache/interrupt latency and radio coexistence remain unmeasured.

## Operational clock integration (15 December 2026)

The table above now includes the192B PSRAM ClockNetwork, added subscriptions
and a real ClockWitness bootstrap through actual USB authority and CAN request/
response handlers before all192 receivers are exercised. New values still reach
all192 topics after verifier pressure. Peak2088954 leaves8198B, only6B beyond
the unchanged8192B reserve. No allocator overhead or target SDK heap is modeled.

CanSession packs kind/TID/used into one byte, preserving all256 entries with
4B each (1024B static,512B saved). Invalid kinds are rejected before admission.
The internal17x72B descriptor pool and all other capacities remain unchanged.
Full SIM106/106 and scoped UBSan9/9 pass; all three ESP images link. This is
still not the301-type-state graph plus all workloads coexisting, actual runtime
heap or physical timing evidence. See middleware/can_bridge/CLOCK.md for merge
and precision limitations.

## Isolated-reboot reconciliation update

One additional64-bit local lifetime-fence timestamp raises ClockNetwork from
184 to192B on target and SIM. The current actual combined fixture peak is
2088954/2097152, leaving8198B,6B above the unchanged8192B reserve. No new
subscription, HAL result slot, task, timer, internal descriptor or wire field.
The full108-test SIM suite and11 scoped UBSan groups pass, with all3 ESP builds.
This remains raw requested-byte accounting, not SDK heap/fragmentation evidence.
Per-source timestamp-domain validation and all prior workload gates remain open.

## Timestamp and recorder boundary update

The full64-bit recorder cut changes no target control-state size: the earlier
ELF recorder symbol and current RecorderState DWARF both report192B. Alignment
absorbs the wider field. This static state is distinct from192B PSRAM clock
state. Existing512KiB trace,24B queued Event and all capacities remain unchanged.
The future-RX bound adds no allocation or state. Current actual combined model
peak stays2088954 (8198 free,6 beyond unchanged8192 reserve). Full108-test
SIM,13 scoped UBSan groups, native recorder_threads and3 ESP builds pass. This
does not certify dynamic SDK heap, all native scenarios or physical timing.

## Clock-domain lease checkpoint

The table now includes subject2000's actual subscription and full-width receiver
lease maintenance. Current raw model startup1987695, persistent2030039 and peak
2088954 leave8198B, SIX bytes beyond the unchanged8192 reserve. This narrow
margin is not actual target heap availability;32-bit target pointers differ
from the conservative host model and SDK overhead remains unmeasured.

Private control metadata preserves capacities: CanClock72B (duplicate RX time
removed, flags packed), ClockNetwork176B (two redundant deadlines derived),
CanSource16B with proof stamp in existing padding, ReceiverState9728B target.
One extra subscription is72B on target; startup protocol slots14 plus5 lazy
response slots preserve192 application subjects in192+20. The fixed16KiB Canard
arena covers actual incoming proof RX state; the maximum fixture uses real
ClockWitness AND raw ClockDomain proof, all192 received values, real histories
and both radios before verification. New values/proofs still work afterward.

Current full SIM108/108, UBSan14/14, native can_threads and three ESP builds pass.
No scope is substituted for301-type-state graph coexistence, native/ASan breadth,
SDK heap/stacks, callback timing, CPU/throughput or physical acceptance.


## Maximum type diversity with all modeled workloads

The301-state65,535-byte graph is now tested in the same actual192-receiver,
all-history and paired-radio fixture. Previously this combination returned OOM.
Call-free graphs release16KiB of structural traversal maps after preparing
leaders; graphs with validated CALL instructions retain the maps for exact
return summaries. No bitmap is omitted while still in use, and typed state,
anchors, literal proofs, full joins and work-budget checks are unchanged.

Request replay and message port callbacks share a union, with kind-gated reads;
generic monitor callbacks remain separate. On the host this saves1688B in the
full fixture: startup1987583B, persistent2028351B. The301-state combined peak is
2082545B and structural graph peak2083042B; minimum free14110B exceeds the same
8192B reserve by5918B. All192 topics deliver after pressure; radios still listen.
The standalone301-state reduced-budget sweep and invalid extended-ID join checks
remain, alongside the combined case and early/late allocation cleanup failures.

These are exact modeled cases, not certification of every possible program or
physical SDK heap/stack/fragmentation, native concurrency, throughput or timing.
Target DWARF confirms CanSubscription64B (was72B), with CanardRxSubscription48B,
CanSession4B, CanClock72B, ClockNetwork176B and ReceiverState9728B unchanged.
Three ESP32 builds pass; dynamic SDK allocation remains physically unmeasured.


## Identity contention backoff

Full-UID contention state adds8B static internal BSS (verified target ELF). The
existing heartbeat timestamp becomes a next-publication deadline; no additional
PSRAM/task/buffer is needed. Target control structure sizes remain unchanged.
Full SIM109/109 and combined301/max-structural fixtures retain2083042B peak
within2MiB,14110B free and the same8192 reserve. Native can_threads and three
ESP32 builds pass; dynamic SDK allocation/stack/physical timing remain unmeasured.


## Generator failed-stop deadline

The stopping state reuses its existing64-bit sampling timestamp for first-stop
time and a spare flag byte for sticky failure. Current target BSS and audited
control type sizes are unchanged, with no new PSRAM/task/buffer. Full SIM109/109
retains2083042B maximum modeled verification peak and the same8192 reserve.
The selected-pin PWM-stop fault state exists only in SIM, under its PWM lock.
Physical cleanup latency, SDK heaps/stacks and fragmentation remain unmeasured.


## Factory row ADC gain

Shared gain snapshots read existing settings cache, with no new allocation,
subscriber, task or data buffer. The capture job retains one f32 for consistent
trigger/payload units across acquisition. Target BSS+8B including padding;
audited control type sizes unchanged. Full SIM110/110 retains2083042B modeled
maximum verification peak in2MiB,14110B free and the same8192 reserve. Physical
sampling throughput, SDK heap/stacks, range and GPIO restoration remain open.


## ADC GPIO row leases

Sixteen32-bit atomic row words add64B internal metadata; removal of the old
8B ADC configured-channel cache yields net56B target BSS growth. Target ELF
confirms the row_state symbol size/address; other audited control sizes stay
the same. No task/data buffer/PSRAM allocation, capacity or sampling-rate cut.
Full SIM111/111 retains2083042B maximum modeled verification peak,14110B free
in2MiB and the same8192 reserve. SDK dynamic heap/stacks, GPIO/peripheral timing
and maximum sampling throughput still require physical measurements.

## Pulse alignment correction, 2026-12-15

IO pulse VM-facing pointers are now byte-addressable void pointers; HAL staging
remains the same aligned count*4 allocation. Target DWARF confirms PulseJob32B
before and after, sixteen static control jobs512B. The audited radio/CAN/recorder
control sizes are unchanged. No task, PSRAM buffer, queue depth, item capacity,
rate limit or8192B reserve was changed. Actual target ELF/config hashes and
sizes are in the checkpoint memory audit. The sanitizer's host overhead is not
part of the raw firmware allocation model and is not an ESP heap measurement.
