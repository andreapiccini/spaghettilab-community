# Signal recorder: publication and generation boundaries

Recorder commands remain Runtime-owned. The bounded publisher-side callback is
an existing SYSTEM_ACTION observer, registered with internal_bus_add_observer.
It uses the exact64-bit PublishObservation.publication and full32-bit program
epoch captured under the Bus lock. Start samples the full observation cursor
before and after subscription. Delayed callbacks at/before that cut, or from
another user-program generation, cannot enter the new trace.

The earlier signed32-bit distance from a fixed cut could reject valid new
observations after2^31 unrelated global publications. A low16-bit program epoch
could also alias after65536 changes before Runtime cleanup. The full metadata
fixes both without rolling the cut forward: new callbacks may arrive out of
order and are retained in callback commit order with their original timestamps.

No wire/storage format changes. Each record is12bytes: original timestamp low
u32 microseconds, networku16, zerou16, raw scalar4bytes. The trace remains512KiB;
duration/started use the full64-bit monotonic clock. The Event queue remains24B.
No production test hook, additional subscriber slot or callback allocation.
RecorderState is192B STATIC target control before and after the change; field
alignment absorbs the wider cut. ClockNetwork is a different192B PSRAM object.

Verified:13 recorder cases with actual Flow commands/downloads; five added
boundary cases use the exact production callback via a test-only adapter for
large serial/generation jumps and real-clock duration wrap. The adapter does
not replace the production callback or expose a state setter. It does NOT
simulate billions of actual publications or prove all download ordinal wraps.
The ordinary Bus/USB cases still test three topics for60s, ring overwrite,
partial downloads, lease/backpressure, disconnect and topology lifetimes.

Full cooperative SIM108/108 (149.09s), scoped UBSan13/13 (28.64s), and existing
native recorder_threads1/1 (0.34s) pass. This last result is only that concurrent
recorder scenario, not the whole native suite. Three ESP builds pass: board
0x15cbf0, bench0x64d80, demo0x15b820. Logs /tmp/timestamp-recorder-final-*.
Target DWARF and symbol sizes agree at192B; actual callback timing<=100us,
SDK heap/stacks, interruption/power loss and physical workloads are not measured.

Download ordinal audit (2026-12-15): begin_download now calls the same private,
stateless recorder_window arithmetic exercised directly by two boundary tests.
They cover empty/current/future cursors, distances immediately below/at/above
2^31, the first u32 wrap, multiple wraps, stale-window clamping, ring slot wrap,
and the zero sentinel. The prior 13 Flow/Bus/download cases remain intact.
No production state setter or simulated billions of publications is involved.
The output remains untouched on invalid cursor. Arithmetic and wire behavior
are unchanged; there is no new persistent state or storage allocation.

The wire carries only a u32 cursor: clients must stay within half its range;
a cursor from another full wrap cannot be distinguished. Zero always requests
all retained records, so an exact ordinal-zero incremental request is not
representable. trigger_sample reports the first retained ordinal modulo u32;
Samples.index is a bounded packet ordinal, not the record cursor. The PC client
already validates a u32 request and does not increment a record cursor internally.

Scoped SIM recorder and UBSan recorder tests pass (15 cases each). These are
boundary and regression checks, not physical throughput or whole-suite native
certification. Other firmware audits and all physical gates remain open;
whole-ticket count stays102/106.
