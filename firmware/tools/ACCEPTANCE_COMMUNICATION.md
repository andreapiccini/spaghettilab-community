# COM-01..06 acceptance review

Six original tickets contain12 acceptance rows. Each row is mapped to actual
reviewed assertions, authoritative Vault hash and immutable source snapshots in
acceptance_audit.json. All12 software rows pass fresh normal/ASan/UBSan runs.
Whole-ticket completion flags remain false; common/target criteria remain open.

| Ticket/row | Actual test | Reviewed assertions |
|---|---|---|
| COM-01/1 | test_every_message_and_oneof_variant | Original Frame tags10..62, three nonzero field/oneof variants each, preserve envelope and named payload fields and reencode byte-identically; additional new test covers tags63..65/30variants. |
| COM-01/2 | test_bitflips_and_truncations_are_rejected | Each framed byte excluding delimiter individually bit-flipped: COM_INTEGRITY and decoded length0; every truncation refused. |
| COM-02/1 | test_hello_info_and_split_stream | Hello7 received one byte at a time gives Info7/backbone/exact UID/limits/protocol. |
| COM-02/2 | test_bad_packet_and_overflow_resynchronize | Malformed packet gives explicit Error/COM_INVALID_MESSAGE, overlong stream is discarded through delimiter and later Hello succeeds. |
| COM-03/1 | test_full_notification_queue_delivers_reply_and_drops_exactly_one | 64 queued16B log notifications: actual Result42/position123 exits first; exactly one oldest notification dropped; remaining1..63 retained in order; dropped remains1 after drain, no session reset. |
| COM-04/1 | test_chunks_missing_crc_and_repeated_ack | Chunks0/1 accepted; index3 yields Ack2 with handler call count unchanged, duplicate index1 Ack2, badCRC rejected and next correct2 accepted. |
| COM-04/2 | test_handler_duplicate_and_remote_target | Request12 twice: replies reencode byte-identically and handler runs once. Also unknown remote target does not execute local handler. |
| COM-05/1 | test_ping_and_link_timeout | After valid Ping, linked at2999999us inactivity, unlinked at3000000; hook changes1->11 and internal Flow-link state0. |
| COM-05/2 | test_ping_and_link_timeout | Ping returns Pong with exact modeled board timestamp2000000us. |
| COM-06/1 | test_values_batches_events_and_unsubscribe | Three subscribed value topics published every10ms for1s give exactly20 Values messages, each with3items; event emitted immediately. |
| COM-06/2 | test_subscription_limit_and_owned_write | Subscriptions1..64 accepted;65th BUS_TOO_MANY_SUBSCRIPTIONS. Writable owner topic accepted and unrelated owner refused. |
| COM-06/3 | test_values_batches_events_and_unsubscribe | After disconnect no send; after fresh Hello without resubscribe, republish all3values+event,50ms flush still yields no notification, proving old subscriptions stay cleared. |

The priority acceptance previously checked admission/drop count and then reset
the session, so it did not itself prove that the queued response came out. A
new case fills all64 descriptor slots with lower-priority16B notifications and
observes the actual Result42 first, exactly one eviction, then surviving
notifications1..63 FIFO. Existing byte-pressure/short-write/pinned-packet cases
remain. Duplicate request12 now checks byte-identical encoded replies as well
as one handler execution. The broken-packet case checks the actual Error union.

The subscription case now reconnects after disconnect and republishes all three
old value topics plus the old event without re-subscribing. Nothing is sent even
after the50ms batch flush; this distinguishes removal from temporary link gating.
Original20-batches-per-second/65th-refusal/write-ownership cases remain.

The original codec fixture enumerated tags10..62 only. Current Frame has56 tags
10..65 inclusive, independently checked against flow.proto. A second test adds
all four TopologyTransfer item union arms under all five action values (20),
all six RadioControl actions and all four RadioHandshake stages:30 new wire
roundtrips. Populated fields include boundary-width UIDs/indices, nested device
rows/topics, subscriber lists, binary zero bytes and16/32B secret-shaped test
payloads. Reencoding equals the original bytes and selected tags/arms/envelopes
are independently checked. The fixtures are serialization tests, not valid
requests/authentication proofs or evidence of deployed credentials.

Source review confirms bounded COBS/CRC, zero output length on unframe failure,
600B packets,4KiB TX storage,64descriptors,8reply cache and16pending slots. TX
preflights admission before eviction; lower importance/oldest is evicted while
in-flight/partially transmitted/retained packets stay pinned. HAL sends happen
outside the TX lock. Chunk sequence/CRC are checked before handler invocation;
handler failure cannot advance expected index. Link expiry clears queues,
subscriptions and upload state; bridge groups three values at50ms and emits
events immediately. All capacities/deadlines/production bodies are unchanged.

41 C cases in2 groups pass normal0.30s and ASan/UBSan0.43s. Native flow_threads
passes1/1 normal0.30s and sanitized0.37s, sequential runs: four producers deliver
400 unique intact correlated replies through5-byte HAL writes, all joined before
reset. Logs/evidence use firmware-acceptance-com. These are actual module bodies
on host HALs, not physical USB/OS/controller/SMP timing or every interleaving.
No fresh SDK build, full host-suite pass, hosted CI, flash/eFuse write, commit
or push is claimed for this host-only test/document addition.
