# Measurement/capture/generator original acceptance review

Five original tickets MEAS-01..03/GEN-01..02 contain10 acceptance rows. Six
software rows pass fresh normal/ASan/UBSan checks. Four rows require physical
accuracy/waveform measurements and stay pending. Their results are not inferred
from supplied timestamps, modeled ADC voltage or PWM return values. Authoritative
Vault hashes/row counts are checked; per-row assertions and immutable snapshots
are recorded in acceptance_audit.json. Whole-ticket completion stays false.

| Ticket/row | Actual test or pending measurement | Reviewed assertion/result |
|---|---|---|
| MEAS-01/1 | PENDING physical measurement | Physical1.2V input within±30mV not measured; modeled eight-sample mean1.2V and once-only calibration are supplementary. |
| MEAS-01/2 | test_busy_ownership_and_cancel | ADC resource held by another owner: second measurement MEAS_BUSY, no HAL reads or output mutation; only matching cancellation frees resource. |
| MEAS-02/1 | PENDING physical measurement | Actual1kHz square-wave frequency accuracy±0.1% not measured. Supplied rising-edge timestamps yield exact1000Hz in arithmetic test only. |
| MEAS-02/2 | test_continuous_cadence_pause_stop_and_invalid_owner | 100Hz stream:100rounds each10ms yield exactly100publications and800ADCreads; pause no publication, resume rearms, missed deadlines never fabricate catch-up samples. |
| MEAS-03/1 | test_rising_edge_twenty_percent_and_busy | Actual Flow request row2/1MHz/10ms/pre20%:10000samples,trigger2000,40chunks; all samples before edge0 then bit2=4; completed and resource quiescent. |
| MEAS-03/2 | test_rising_edge_twenty_percent_and_busy | Second Capture during first admission returns MEAS_BUSY while first finishes intact. |
| GEN-01/1 | PENDING physical measurement | Actual1.0V reference row4 within±50mV measured/published not collected. Modeled reference settling/actual readback/syscall publication are supplementary. |
| GEN-01/2 | test_all_net_loads_and_backfeed_are_checked | Another connected NET load/backfeed exceeds15mA modeled83ohm drop bound: output0, MEAS_CURRENT_LIMIT, confirmed quiescence. Separate exact threshold test accepts1245mV drop and rejects1246mV. |
| GEN-02/1 | PENDING physical measurement | Actual10kHz/30% oscilloscope waveform not collected. Model verifies requested10000Hz/duty300per-mille and returned actual9999Hz only. |
| GEN-02/2 | test_square_limits_modes_and_output_unchanged_on_failure | 5MHz request returns MEAS_OUT_OF_RANGE, leaves output off and caller actual-frequency sentinel unchanged; invalid duty/NaN/row mode also refused. |

The existing cases already use the exact10ms/pre20%/row2 capture and100Hz/1s
stream examples, so no duplicate test or production change is needed. A second
sampler pipeline test retains actual modeled edge history rather than inventing
samples at capture end. Analog trigger and payload use one factory-gain snapshot;
later calibration changes do not change an already acquired job. Separate
trigger rows are excluded from payload; overrun errors abort rather than send
an incomplete capture. Reply pressure retains samples and old sessions cannot
inject stale packets after reconnect.

Source inspection confirms input-only8sample mean/one gain snapshot and named
exclusive holders; cancellation of asynchronous frequency retains storage until
terminal notice. Continuous deadlines preserve phase and skip missed intervals,
without manufacturing samples. Capture validates counts with64bit arithmetic,
reserves sampler/transfer lease, tracks true trigger/prehistory, transmits256
samples per chunk and retains ownership through send/drain/cancel. A second
request is refused at admission. This is source/model correctness, not on-device
1MHz throughput or physical timestamp proof.

DC reference writes Y7, waits5ms, checks every connected NET row with an8sample
mean and83ohm-per-path15mA limit, then rechecks every10ms. ADC busy/read failure,
row loss, inhibit or excess drop shuts down. Failed shutdown retains ownership
and the first500ms cleanup deadline triggers health escalation exactly once;
SDK/PWM acknowledgement is still not electrical quiescence measurement.
Square generation requires direct OUTPUT, limits1Hz..1MHz/duty0..100, reports
HAL actual frequency and rejects5MHz before changing output. Target waveform
frequency/duty/tolerance and reference ripple/current calibration remain physical.

40 C cases in4groups pass normal1.44s and ASan/UBSan1.54s. Three native groups
meter_threads/sampler_threads/capture_threads pass3/3 normal1.26s and sanitized
1.43s, sequential runs, with actual host contexts and modeled analog/edge/USB
history. Native Capture uses30ms/1kHz and trigger index6; it is supplementary
concurrent lifecycle evidence, not the10ms/1MHz electrical acceptance or an ESP
sampling benchmark. Native sampler checks temporal values and retained terminal
notice under queue pressure. Logs/evidence use firmware-acceptance-signal.
All48 prior immutable ticket snapshots remain unchanged. No production/test
executable change, fresh SDK/full-suite/hosted-CI, physical operation, flash/eFuse
write, commit or push is claimed for this documentation/evidence block.
