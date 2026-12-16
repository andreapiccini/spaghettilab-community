# CAN identity and contention backoff

The durable setting0x0040 and automatic address rule remain unchanged:
1+CRC32(little-endian64-bit board UID)%120. Address range is1..125. Heartbeat
alone never changes an address: the bridge probes standard GetInfo430 from a
temporary free source address and compares the complete16-byte returned UID.
The lexicographic winner keeps its address; the other selects the next free
address. Only Comm writes settings, with the existing durable retry behavior.

Simultaneous boot requires desynchronizing the presence messages themselves,
not just the probes. Two equal-ID/equal-payload transmissions can be invisible
to the transmitting peers in the model. The first Heartbeat waits1..100ms;
subsequent successful publications schedule the next after901..1000ms. This
varies every publication, so an initially equal phase is not permanent. Normal
presence still has at most a1s scheduled interval. Scheduler delay, transport
congestion and an active collision probe remain separate timing limitations.

Collision probes wait1..100ms before their first attempt, then501..600ms
between attempts, at most three queued attempts. The actual GetInfo TX lifetime
remains500ms. A full transmit queue retries after another1..100ms without
spending a queued attempt. Recheck the temporary address immediately before
queueing: another peer may have appeared during backoff. A response before the
first queued attempt, after the current waiting window, or with another
transfer ID cannot commit an identity change. No reply means no reassignment.

Backoff uses a private Xorshift64* sequence seeded with the full hardware UID,
under BridgeLock. It adds one64-bit internal control variable, no task, buffer
or PSRAM allocation. It does not activate RF or consume security entropy, and
is not used for authentication. CRC32 alone is insufficient as a seed: two
different64-bit UIDs can have the same complete CRC and remain synchronized.
The wire messages, settings format, D35 three attempts and3s absence rule,
100ms D36 command deadline, and clock-domain/data quarantine are unchanged.

## Evidence and limits

`test_can_bridge` checks bounded unequal retry intervals, exactly three
unanswered attempts without changing the saved address, stale pre-attempt
response rejection, rechecking an address occupied during backoff, actual UID
comparison and Comm-only persistence/retry. Heartbeat checks preserve its wire
status snapshot and upper1s scheduled interval, allowing its intended jitter.

`can_collision_processes` starts separate whole firmware processes with real
CRC-colliding automatic addresses and all five contexts. Five cases cover two
and three peers, a lost first probe, different UIDs with identical complete
CRC32, and initially coalesced equal-phase heartbeats. Within3s the tested
peers separate, and after10s each actual USB Client reads the full matching
board roster and saved setting. Whole-firmware reboot preserves the address.
Clock mapping/quarantine and the complete192-receiver memory fixture are also
covered by their existing tests.

The process test selects one frame per modeled1ms arbitration slot, coalesces
identical bytes from equal identifiers without transmitter loopback, and drops
conflicting bytes. SIM capture already completed TX: this is no evidence for
physical ACK, error retransmission, bus-off, arbitration duration, electrical
behavior, every possible UID set, or worst-case convergence time. Physical
simultaneous boots and loss tests remain part of the final board session.
