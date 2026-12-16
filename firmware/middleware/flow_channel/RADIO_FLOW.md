# Authenticated Flow radio integration

The production Comm round now receives actual HAL radio events and uses the
existing Flow dispatcher, loaders, deduplication, subscriptions and gateway.
Wi-Fi uses the ESP TCP worker. BLE uses an encrypted, authenticated NimBLE
GATT peripheral; see tools/RADIO_BLE.md for its profile and remaining gates.
Radio remains disabled at boot. Only the local USB owner may configure,
pair or revoke it. An authenticated radio cannot issue RadioControl.

## Admission and ownership

FlowChannel values USB0/CAN1 remain unchanged; WIFI2/BLE3 were appended.
The internal controller codes126/127 represent radios, not CAN receive-node
limits. LibCanard's128 receive-node slots were not reduced. A handshake
establishes keys but does not open Flow. Only a MAC-verified local Hello
(protocol1, nonzero request id) claims the single free controller. USB has
priority; a foreign USB Hello cannot steal it. Other radio/CAN contenders
cannot mutate an active controller. Pre-authentication accepts only canonical
BEGIN/AUTH with exact roles, lengths and HAL-proven connection generation.
A pending or authenticated-but-unclaimed peer expires after5seconds.

Comm drains at most16 HAL events per round. Each lazy PSRAM link has one
600-byte COBS accumulator and one600-byte wire output, never another Frame.
Oversized input discards through a delimiter. CRC, canonical decode, MAC and
monotonic counter all precede dispatch, dedup, keepalive and CAN forwarding.
The shared Comm request Frame is reused, then its security field is stripped
and canonical unsigned bytes are passed to Flow. Bad MAC/replay cannot keep
the session alive. Physical disconnect, replacement generation, timeout and
USB takeover wipe keys and partial bytes; an old event cannot affect a new peer.

A fresh logical Hello within the same connection resets the Flow epoch and
application state but preserves crypto counters. If that reset drops an
already-emitted COBS prefix, TX inserts a delimiter before the next packet.
Physical replacement does not inherit that delimiter or old keys.

## Queues, counters and gateway

Radio entries and remembered replies contain unsigned canonical protobuf.
Only Comm signs, after priority selection. Per-channel pins protect immutable
partial wire packets; zero progress allows a new urgent packet to win and
unused counters may be skipped. A radio Flow entry reports full raw acceptance
only after the whole signed/CRC/COBS packet is copied into the HAL. An emitted
wire prefix pins it even while its raw accepted count is still zero. No Frame
scratch is acquired while holding TX lock. Cached replies receive fresh counters.

558 unsigned bytes always leave room within the600-byte wire bound for the
34-byte security field, CRC and worst COBS expansion. Board-list paging uses
that budget on CAN/radio. Non-USB black-box pages return at most30 records,
keeping all200 records accessible by next_offset. Full512-byte Samples fit
with maximum metadata permitted by the capture/recorder contract; code,
program size, sample buffers and row/node limits were not reduced.

Authenticated requests may use the existing single-hop CAN gateway. Foreign
firmware chunks are staged by the physical gateway, as with USB. CAN replies
and notifications are canonicalized from their decoded Frame before sealing;
opaque CAN bytes may append target_board after the body. Cache destination,
request id, epoch and delivery receipts retain their existing namespaces.
Power quota and gateway master recognition include authenticated radios.

## Destructive lifecycle and drain

Factory reset quarantines the radio owner while retaining its current keys
for the final Result. Other links close; ordinary queued/future radio output
is removed/refused. Only Ping and retry of the final request remain admitted.
Persistent PSK revocation does not make its own final ACK unsignable. Failure
also retires that connection after reporting its error. Committed radio OTA
uses the same final-response quarantine. Both wait for HAL-ring drain and a
100ms drain opportunity before close/reboot. hal_radio_tx_pending is a
non-consuming, generation-fenced snapshot. This is not a claim of physical TCP
or GATT acknowledgement; physical delivery/failure tests remain mandatory.

## Evidence and remaining work

13 actual Flow/HAL-stream cases cover mutual proofs before Hello, USB priority,
no-owner expiry, replay/MAC keepalive rejection, cached replies with fresh
counters, backpressure/partial pins, logical-reset resync, reconnect generation,
CAN proxy/reseal/receipts, privileged-control denial, both SIM transports,
maximum512-byte Samples, oversized RX recovery and factory-reset final-ACK
quarantine/drain. These are software byte-stream tests, not hardware RF tests.
Existing SIM/UBSan regressions and two native queue-concurrency groups also run.

The production TCP Client/CLI is now connected; see tools/RADIO_TCP.md.
The full-firmware loopback also checks local capture, loader and OTA/reset
lifecycle. The production NimBLE backend has SDK-boundary software coverage;
the desktop BLE adapter is connected, and physical interoperability is still
required. Full TCP-to-CAN application/OTA software cases now use three actual
firmware processes and the real socket pump (test/radio_stream/RADIO_CAN.md).
Both TCP and BLE now have three-firmware application/OTA software coverage.
The combined192 subscriptions, maximum typed graph, histories and radio raw
allocation model is covered separately in platform/radio_core/MEMORY.md; it
does not measure ESP allocator/SDK runtime overhead. Physical RF/CAN delivery,
remaining listed audits and all physical RF/ADC2,
entropy/root provisioning, timing/throughput and restart/failure gates remain
open. No flash, eFuse provisioning or physical validation has been performed.
