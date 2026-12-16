# PWM/capture and IRQ diagnostic commands

HAL-07/HAL-12 bench handlers validate complete unsigned input before narrowing
row IDs, duty, reference voltage or duration. Rows are0..15, duty0..1000,
reference0..3300mV; frequency must be a nonzero uint32 (the HAL decides physical
support). Capture accepts1..4294967ms and multiplies only after checking against
the uint32 microsecond limit. Extra/missing arguments and negative, whitespace,
overflow or trailing-junk input are rejected before reaching the HAL.

Capture retains the existing1024-edge static buffer and two-notice queue.
The diagnostic wait is the requested window plus1s; this is not a new hardware
capture deadline. On timeout/queue error/unrelated notice the descriptor and
buffer stay reserved. Another command polls the previous correlated notice;
while it is still missing, no new capture is admitted. After retirement a new
operation ID is used, and a previous result cannot complete the new command.
Terminal errors and impossible lengths are reported; only successful valid
completion prints a count. No cancellation/quiescence is inferred from timeout.
A lost terminal notice can leave this diagnostic busy until reset; the platform
LED completion path still requires its separate audit, and is not certified here.

IRQ checks queue creation and notification registration. Registration failure
attempts to detach notifications; queue/read errors also leave through that
cleanup path. Successful observation lasts10s. Ring consumption is bounded to64
items per round, so a continuously refilled ring cannot prevent the deadline
check forever. Notification detachment is checked on normal exit; on an earlier
error that original error is retained. The API has no interrupt unregister:
detaching notifications does not disable/remove the configured GPIO interrupt.
IRQ statistics now returns the lost-counter read error instead of printing a
successful-looking result. No ring size, ISR timing or target IRQ HAL changed.

`test/bench_diagnostics` compiles the actual two bench source files, modeling
only the HAL boundary. Nine cases cover input/range rejection without hardware
calls, PWM/reference routing and failures, capture allocation/admission/range,
terminal errors and count bounds, timed-out retained-buffer/late-notice reuse,
queue/unrelated-notice ownership, IRQ setup/registration cleanup, bounded normal
and failed IRQ observation, and statistics errors. The model advances diagnostic
time and emits test notices; it is not an ESP scheduler or electrical capture.
LED functions are link stubs, not LED evidence. Two focused checks against the
archived previous source reproduce invalid-row acceptance and masked statistics
errors; the corrected complete nine-case test passes.

These host tests do not certify PWM frequency/duty,200 physical capture edges,
reference accuracy, IRQ <5us or LED flicker/load. Those remain final board gates.
