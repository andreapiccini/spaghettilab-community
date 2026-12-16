# LOG-01 and BUS-01..05 software acceptance review

This review covers the19 original acceptance rows for six tickets, not the
whole106-ticket goal. Each original backlog file hash was compared to the
current Vault before recording results. The primary acceptance_audit.json now
contains per-row test names, reviewed assertions and immutable source hashes
under software_acceptance_review. A future source change requires re-review;
these snapshots must not be silently refreshed just because a new file exists.
Whole-ticket completion_proven flags remain false: common definition-of-done,
later cross-ticket functionality and required target integration are separate.

| Ticket | Original acceptance condition | Actual test/observed assertion |
|---|---|---|
| LOG-01 | DEBUG at INFO is discarded | test_debug_filtered_at_info: zero records, then one when enabled, expected level/boot/message/arguments |
| LOG-01 | Full ring overwrites oldest, lost+1 | test_full_ring_overwrites_oldest:4096 fill, next overwrites index0, lost1, oldest argument1 |
| LOG-01 |1000 logs read in time order | test_thousand_records_in_time_order:1000 records/cursor1000, nondecreasing times, ordered arguments, next read empty |
| BUS-01 | Owner publishes23.5 on300 | test_owner_publishes: exact23.5, current SIM time, GOOD |
| BUS-01 | Other owner refused | test_not_owner_refused: BUS_NOT_OWNER, value unchanged, catalogued warning and topic/owner arguments |
| BUS-01 | Undeclared999 refused | test_unknown_topic: BUS_UNKNOWN_TOPIC |
| BUS-01 | Two publications give one changed indication | test_changed_once: true then false; latest value2.0 |
| BUS-01 |256 topics, next refused | test_table_full: system+user entries total256, BUS_TABLE_FULL, sorted index still usable |
| BUS-02 | Event400 reaches both subscribers | test_event_reaches_every_queue: X/Y data42, timestamp/wakes, system action once |
| BUS-02 | Ninth event drops oldest | test_full_queue_drops_oldest: queue8, dropped1, first remaining2, BUS_QUEUE_FULL log |
| BUS-02 | Three events in FIFO order then empty | test_events_in_order:10/11/12 then BUS_EMPTY |
| BUS-03 | Deadband0.5 | test_deadband:20.0 accepted,20.3 rejected,20.6 accepted against last delivered |
| BUS-03 | Maximum10Hz | test_max_rate:100 publications in1s give10 deliveries |
| BUS-03 | Upward threshold crossing | test_threshold:24-to26 accepted,26-to27 rejected |
| BUS-03 | Downward threshold crossing | test_threshold:27-to24 accepted |
| BUS-04 | IRQ order and original times | test_dispatch_irq_keeps_order_and_time: modeled1/0/1 at100/200/300us, dispatched5ms later, exact timestamps retained |
| BUS-04 | Empty IRQ ring does no work | test_dispatch_irq_empty: no queued event |
| BUS-05 | Period100ms,1.2s old becomes STALE | test_quality_stale_then_good: GOOD at0.9s, STALE at1.2s |
| BUS-05 | Publish restores GOOD | same test: immediate GOOD after new publication |

Additional named-interface checks cover duplicate declarations, unsubscribe,
source-board loss becoming UNREACHABLE and staying so through quality checks,
invalid log levels and atomic level-table rejection. Two added tests fill all48
subscriber slots and256 subscription pairs, verify the next distinct allocation
fails without changing its output, and verify an existing pair still works and
can be replaced at capacity. Negative/NaN filter errors and an unknown-topic
subscription preserve the previous valid deadband rather than partially replacing it.

Source inspection confirms32-byte Topic,24-byte Event and16-byte LogRecord
static assertions; D58 ring4096records/64KiB; D26 queues8/drop-oldest; D28
max(3xperiod,1s). The diagnostic timestamp/write and ring operations share one
lock. Bus actions, observers, forwarding and wake callbacks run after releasing
the bus lock. Runtime dispatches IRQ before scheduler protothreads; System
starts a10ms timer and requests quality checks every10 ticks. This is source
ordering/cadence intent, not physical scheduling/performance proof. Diagnostics
remains a leaf relative to higher-level controllers; its CMake dependencies are
common/generated/HAL/checksum. The obsolete comment claiming CAN/Flow forwarding
was absent is corrected; CAN observers and Flow subscriptions already exist.

The new bus_log_threads integration uses actual POSIX mutexes and actual module
bodies: a system action reenters publication, four released-together producers
write1000 uniquely identified ordered log records without loss, and two event
publishers commit200 events. The final queue contains publication193..200 in
FIFO order, dropped192, then BUS_EMPTY. Threads join before model reset. This
checks real host contention/reentrancy, not every interleaving or MCU timing.

Cooperative diagnostics/internal_bus:2/2 groups,32cases, normal0.41s and
ASan/UBSan0.45s. Native group passes1/1 normal and1/1 ASan/UB. Native CI discovery
now selects37 _threads groups including this test; the full37 were not rerun
here. CTest discovery overwrote the normal temporary runtime log, so that single
normal case was rerun verbosely and its output copied before further discovery.
No runtime failure or acceptance assertion was removed. Evidence/logs are saved
with the firmware-acceptance-log-bus prefix in the working audit area.

No production behavior, table/queue/ring capacity, IRQ HAL, task priority or
firmware deadline changed. New executable/source files are host tests. No fresh
SDK build or whole simulator/native-suite pass is claimed for this test/document
addition. Target100us action time, IRQ timing, real System cadence, cache/PSRAM/
stack and worst-load behavior remain outside these row proofs. No hardware
operation, flash, eFuse write, commit or push was performed.
