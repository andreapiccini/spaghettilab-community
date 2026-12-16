# Power, Safety, rows and LED original acceptance review

Eleven original tickets contain27 acceptance rows.21 software rows pass fresh
normal/ASan/UBSan checks. Six rows explicitly require physical measurement and
remain pending. Their row results are not set to pass by modeled equivalents.
Whole-ticket completion flags stay false. Authoritative Vault hashes/row counts
are checked; per-row assertions and immutable source snapshots are recorded in
acceptance_audit.json. Existing29 review snapshots remain unchanged.

| Ticket/row | Actual test or pending measurement | Reviewed assertion/result |
|---|---|---|
| PWR-01/1 | PENDING physical measurement | Physical100mA load versus multimeter±2mA not measured. Modeled signed100mA conversion is supplementary only. |
| PWR-01/2 | test_disconnected_sensor_reports_read_failure_and_informs_safety | Remove modeled INA226 while VPORT enabled: within5ms PWR_READING_FAILED, SafetyTRIPPED, VPORT0, one history entry and8B fault event with exact code. |
| SAF-01/1 | test_exact_350ma_warns_at_5ms_and_trips_by_12ms | Default300mA limit:350mA for5ms yields WARNING while VPORT remains enabled. |
| SAF-01/2 | test_exact_350ma_warns_at_5ms_and_trips_by_12ms | Same continuous350mA input through12ms total yields TRIPPED and VPORT disabled. |
| SAF-01/3 | test_warning_and_short_pulse | 250mA against300mA limit yields WARNING;100mA restores NORMAL. Exact240mA threshold is separately tested. |
| SAF-03/1 | test_tripped_forbids_enable_but_allows_isolation | Tripped external allow_change(FREE) and enabling gate request both return SAF_OVERCURRENT; internal HiZ cleanup remains possible. |
| SAF-03/2 | test_queued_request_rechecks_lock | Row2 locked after admission: allow_change and eventual completion ROW_LOCKED; gates remainHiZ. |
| SAF-03/3 | test_gate_request_copy_and_completion | Healthy normal request row2VCC admitted, copied independently of caller mutation, then exact correlated completion and VCC gates. |
| ROW-01/1 | PENDING physical measurement | Physical A0 VCC/GND/HiZ5V/0V/floating multimeter sequence not measured; modeled row/gate checks cannot replace it. |
| ROW-01/2 | PENDING physical measurement | Physical oscilloscope observation excluding simultaneous P/N conduction not collected. Target source writes safe-off bank before target, rejects unsafe readback; not electrical proof. |
| ROW-02/1 | test_power_confirmation_event_and_settling | Free row2 configuredPOWER: CHANGING/HiZ before settling, CONNECTED/VCC afterward, one operation77 success and row-changed event. |
| ROW-02/2 | test_wrong_voltage_returns_to_hiz_and_fault | Wrong modeled row voltage gives FAULT/FREE/HiZ with ROW_CHANGE_FAILED. |
| ROW-02/3 | test_fault_callback_is_runtime_deferred_and_locks | Fault publication only latches until Runtime, then row2LOCKED/HiZ and new configure returns ROW_LOCKED. |
| ROW-03/1 | test_net_connection_excludes_other_drivers_and_detaches | Row3NET gives net1 and matrix(3,7)=1 with HiZ gates; row4 can join same Y7 net. |
| ROW-03/2 | test_net_connection_excludes_other_drivers_and_detaches | POWER/GROUND/OUTPUT attempts on connected NET row refused ROW_FORBIDDEN; detach clears all Y7 links before later OUTPUT allowed. |
| ROW-04/1 | PENDING physical measurement | Physical3.3V atVPORT with all rowsHiZ not measured. Modeled selection/verification/commit checks are supplementary. |
| ROW-04/2 | test_vport_refuses_connected_row_and_detach_cancels_switch | Connected row2OUTPUT refuses VPORT source change with ROW_FORBIDDEN; verified detach then allows switch; later detach cancels it. |
| LED-01/1 | test_fault_blinks_without_changing_other_rows | Actual renderer with modeled FAULT state: RGB25/12/0 orange at10% brightness, black at250ms, same orange at500ms; neighboring row stays unchanged. |
| LED-01/2 | PENDING physical measurement | Physical measured LED current with10% cap and all-white output not collected. Separate mathematical limiter cases at100%/50mA are supplementary, not measured current. |
| SAF-02/1 | PENDING physical measurement | Real short on energized row, physical alarm-to-isolation~1ms and actual SAF_SHORT_CIRCUIT confirmation not performed. Modeled IRQ/task/native checks are supplementary. |
| SAF-02/2 | test_fault_callback_is_runtime_deferred_and_locks | Actual Runtime fault callback locks row2 and subsequent configure returns ROW_LOCKED. Native integration additionally triggers modeled alert and waits for locked/confirmedHiZ. |
| SAF-04/1 | test_recovery_limit_flow_override_and_window_expiry | Three program recoveries within40s (fixture takes milliseconds) accepted, fourth program recovery SAF_RECOVER_REFUSED; rolling60s expiry later permits another. |
| SAF-04/2 | test_recovery_limit_flow_override_and_window_expiry | At same rate-limit state OWNER_FLOW recovery accepted; separate tests still require cleared cause and confirmed physical-isolation model. |
| SAF-04/3 | test_limit_hardware_then_comm_persistence_and_validation | set_user_limit3000mA returns SYS_INVALID_VALUE; accepted500mA needs hardware write then Comm persistence before effective limit changes. |
| LED-02/1 | test_idle_wave_is_spatial_and_repeats_after_four_seconds | All16adjacent pairs including15/0 differ;16phases over4s make every RGB channel of everyLED hit0 and25; exact full-frame repeat at4s. |
| LED-02/2 | test_update_progress_boundaries_and_boot_dark | UPDATING50% gives exactly8blue LEDs and8off; red/green0; other0/6/7/99/100 boundaries and darkBOOT also checked. |
| LED-02/3 | test_safe_breath_and_recovery_solid_red | SAFE red12 at0.5s,25 at1s,0 at2s with green/blue0; source computes2s cosine period; RECOVERY all16solid red. |

One new case removes the modeled INA226 while VPORT is enabled. Actual Power
and Safety bodies then report PWR_READING_FAILED, inhibit VPORT, latch Safety,
and emit the exact fault code in history and the internal event. This closes
the gap between a Power-only missing-sensor test and a Safety-only stale-clock
case. The fault LED case now checks actual default orange25/12/0, full RGB off,
and orange return at500ms, instead of merely a positive red channel.

Previous exact350mA/default300mA5ms-warning/12ms-trip and complete16LED/4s Idle
phase tests remain. Additional existing cases cover stale/repeated samples,
strict80% boundaries, negative currents, queued permission recheck, caller copy,
reply pressure, urgent isolation ahead of ordinary work, lost IRQ notices,
readback failures, rollback of settings, confirmed recovery and quotas.
Those tests support named limits but do not convert physical requirements to
host acceptance. LED current estimate uses20mA per full RGB channel; it is a
bound in the model, not a measured LED current or calibration guarantee.

Source inspection confirms paired V/I acquisition, two consecutive failures or
>3ms stale data refusing freshness, no overload accumulation from a repeated
sample or gap, strict>80% warning and>limit for>10ms trip. Permission is checked
again at dispatch. Fault inhibition/latching, locked-row history/event, and
urgent cleanup precede normal replies. Recovery requires cleared cause, fresh
current and all16confirmed isolated rows; OWNER_FLOW bypasses only3recoveries/
60s admission quota. It cannot bypass the cause/isolation checks. User limit
is bounded by fixed hardware limit before asynchronous apply/Comm persistence.

Rows use off/readback/settle/target/readback/voltage checks and Runtime-deferred
fault handling; NET connects Y7 only while gate and MCU drivers are isolated.
VPORT changes require all rows free, off5ms/select5ms/verify10ms, then Comm
persistence. The target gate source writes safe off bank before target and
refuses impossible readback. None of these source-order facts proves electrical
5V/0V/floating behavior, a real oscilloscope trace or physical alarm latency.

92 C cases in4groups pass normal0.80s and ASan/UBSan0.88s. Native row_threads
passes1/1 normal0.46s/sanitized0.53s, sequential runs, with actual Safety/Runtime
threads and modeled sensor/IRQ: connected row -> inhibited VPORT -> confirmed
locked/HiZ state and SAF_SHORT_CIRCUIT history. Its printed hardware-alert label
refers to the host HAL model; this was not a physical short. No sub-millisecond
native assertion exists in that test and no physical timing is claimed.
Logs/evidence use firmware-acceptance-safety. No production behavior, capacity,
deadline, SDK body or target image changed. No fresh SDK/full-suite/hosted-CI,
physical test, flash/eFuse write, commit or push is claimed for this block.
