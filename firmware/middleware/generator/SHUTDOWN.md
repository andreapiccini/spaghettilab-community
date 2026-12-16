# Generator shutdown ownership and deadline

A failed stop retains ownership of the DC source or row PWM. A failed initial
write/start also owns possibly changed hardware until zero/stop is confirmed.
`generator_quiescent()` stays busy and a new start is rejected during cleanup.
ADC errors, including HAL_BUSY, request shutdown immediately; they do not let an
unmonitored reference continue for500ms. Settling5ms, monitoring10ms and the
matrix current limit remain unchanged.

Every first shutdown request records its64-bit local start time in the existing
sampling timestamp, which is no longer used while stopping. Stop retries and
repeated cancellation requests cannot refresh it. Recovery before500ms confirms
shutdown normally. At the first Runtime poll at or after500ms without confirmed
shutdown, the generator calls `health_supervisor_force_restart(HAL_TIMEOUT,
PART_RUNTIME)` exactly once. Runtime heartbeats can remain healthy throughout:
this is a failed device cleanup, not necessarily a stalled context.

The existing supervisor inhibits outputs, requests its shutdown path, records
the retained fault capsule and requests restart. It does not claim verified
isolation when readback has not completed. If the restart call returns, the
generator fault remains latched: further starts return HAL_TIMEOUT, results are
not consumed and no later stop retry silently releases unsafe ownership. Only
startup initialization clears the local fault. The supervisor independently
retains its global stopping/admission guard and watchdog fallback.

The added flag fits existing control padding; no new PSRAM allocation, task,
data buffer or reduced capability is introduced. Actual physical cleanup and
restart latency depend on the HAL, Runtime scheduling, Safety and hardware.
This code is not proof of a physical500ms end-to-end bound.

## Evidence

Unit cases record the supervisor call for permanent DC HAL_BUSY, repeated stop
calls, failed square-wave start/cleanup, recovery at499999us and a32-bit local
clock boundary. Existing failure/current-limit/ownership/queue tests remain.
The unit supervisor stub is not evidence that hardware was cut.

The entry-health integration uses the actual firmware's five contexts, real
generator and health supervisor, a real configured output row and simulated
PWM. The SIM HAL fault holds stop on only the selected pin; no generator or
health state is set by the test. At499ms no restart is requested; after500ms the
retained cause is HAL_TIMEOUT/PART_RUNTIME, inhibition and input modes are set,
restart is requested, isolation remains unconfirmed and new generation is
refused. The persistent fault resets with simulated restart/power-on.
