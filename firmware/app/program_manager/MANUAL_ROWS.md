# Manual row control

`SetRows` (existing Frame body23) accepts1..16 distinct row/mode pairs.
Comm validates and copies only32bytes of row/mode data into one bounded job;
`CMD_SET_ROWS` uses the existing16-place Runtime command queue. Runtime alone
admits physical transitions, between VM turns. No extra Frame or heap is used.

Manual operation is permitted only in Idle or Standby, with no executing/busy
program, pending loader verification, factory reset or health shutdown. Runtime
rechecks these conditions, session epoch and every row before admitting any
change. Active measurement, generation or I/O work blocks admission. Cleanup
cancels a manual capture and waits for its terminal release before isolating
rows. Other owners' non-free rows cannot be taken over. NET requires an
existing topology net. Malformed/duplicate rows do not partially execute.

Success Result means every requested row completed real row-manager readback,
not just queue acceptance. Result.position is the zero-based failing input
index (zero for a successful batch or batch/session-level failure). Requests
remain deduplicated while pending and completed replies are cached normally.
Each admitted batch has a500ms monotonic deadline. Failure isolates all rows
owned by this manual controller and waits for the isolation barrier before
reporting the original failure. A failed isolation is never reported as success.
This is a safety rollback, not an electrically atomic multi-row switch.

Disconnect, new Hello, USB takeover, reconfiguration, firmware update or reset
invalidates pending work. Old-session replies cannot enter a newer epoch.
Previously completed manual rows are also isolated on session loss. A new
controller receives HAL_BUSY until those rows have been isolated; retry with a
new request id. Start/Stop/Delete requests first request manual release and
return HAL_BUSY while cleanup is outstanding; they must likewise be retried
with a new id. Invalid/unconfirmed lifecycle commands do not release rows.
During an admitted transition, later session loss cancels/isolates that work;
it cannot grant the next session the old operation or its reply.

The CLI supports `set-rows 2:input 3:output`. For capture, call
`Client.set_rows` and `Client.capture` on the same connection: a separate CLI
invocation sends a fresh Hello and releases the previous session’s rows.
Mode names: free, power, ground, input, output, net. The normal HAL/Safety
voltage/current checks remain active. Power/ground tests here use a simulator;
physical board validation remains a final gate.
