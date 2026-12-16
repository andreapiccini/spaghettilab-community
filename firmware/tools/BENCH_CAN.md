# HAL-09 CAN bench commands

The bench image starts a receiver task in the background before printing
bench ready. It allocates one64-frame queue and one3072-byte task, priority2 on
core0. An absent/failed CAN controller does not turn hello into a blocking CAN
initialization call. While initialization is in progress, CAN commands return
HAL_BUSY; other commands remain available. Queue/task-creation failures are
reported, and an explicit later command can retry them without another queue.
A receiver/driver failure is retained until reset, rather than pretending ready.

For the final two-board, correctly terminated CAN setup, wait for can_state to
report ACTIVE on both boards. Read can_count on B, run can_send 1000 on A, then
read can_count on B again: the expected difference on an otherwise quiet bus
is1000. The counter is atomic and cumulative since boot; reading it does not
reset it. No Flow/Cyphal application runs in this diagnostic image.

can_send defaults to one frame; N is a positive decimal uint32. Frames have
extended ID0x123 and a four-byte little-endian counter starting at0 per command.
The command waits for the actual tracked HAL result for each frame; queue
admission alone never reports success. A link-layer ACK does not prove that B's
application consumed a frame: the independent can_count check is still needed.

Each frame has a200ms diagnostic budget, including queue admission and result
wait. The entire command has a5s budget, so a long sequence of slow acknowledgments
also returns. These limits apply only to this interactive bench command, not
the firmware CAN protocol's rates, deadlines or capacities. Errors return the
catalogued code to the command loop, allowing the next hello after return.
The final cable-removal test must verify this physically on the real controller.

The diagnostic is the only TX producer in bench and uses private tracked token1.
If a result has not retired when the command times out, token ownership remains
pending. A subsequent command returns busy while HAL still owns it, or consumes
the late result before admitting a new frame. No automatic replay, premature
reuse or forgotten active descriptor is introduced. A new explicit command
starts its own counter again.

Eight software cases compile the actual bench source with modeled HAL/RTOS
boundaries. They verify exact printed1000-frame count, task/queue failure and
reuse, asynchronous readiness, all1000 payload counters and terminal results,
full-queue deadline, unresolved-token retention/reuse after retirement, admission
and terminal bus failures, invalid state/counts, a whole-command timeout and
sticky receiver failure. They do not execute the UART/USB console parser or
prove real interrupts, ACK timing, frame loss, wiring or CPU load. The production
CAN HAL's independent SDK-boundary tests remain separate evidence.
