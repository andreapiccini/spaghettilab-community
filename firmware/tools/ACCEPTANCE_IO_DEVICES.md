# I/O and device-driver original acceptance review

Eight original tickets IO-01..04/DEV-01..03/DRV-01 contain19 acceptance rows.
15 software rows pass fresh normal/ASan/UBSan checks. Four analog accuracy or
sensor interoperability rows remain pending physical measurements. Original
Vault hashes/row counts are checked; per-row assertions and immutable snapshots
are recorded in acceptance_audit.json. Whole-ticket completion stays false.

| Ticket/row | Actual test or pending physical result | Reviewed assertions |
|---|---|---|
| IO-01/1 | test_row_permissions_and_current_state | Undeclared row5 actual pin_read and permission check both return IO_NOT_DECLARED. |
| IO-01/2 | test_bus_fifo_across_addresses | A owns physical bus; B/C on different addresses queue IO_BUSY; release grants B then C with exact operation IDs, no other owner can release. |
| IO-02/1 | PENDING physical measurement | Physical2V input read within±30mV not measured. Modeled2V conversion and current factory-gain behavior pass supplementary checks. |
| IO-02/2 | test_pin_reads_voltage_and_power_write_refused | pin_write on POWER row4 returns IO_ROW_MODE; ordinary OUTPUT write/read succeeds; stale/mode/declaration and output inhibit guarded. |
| IO-03/1 | test_fifo_syscall_retry_preserves_arguments_and_one_status | Actual SYSCALL on undeclared bus traps context2 with IO_NOT_DECLARED. |
| IO-03/2 | test_fifo_syscall_retry_preserves_arguments_and_one_status | Actual modeled chip returns bytes0x12/0x34; first caller wakes DONE/statusOK/value0x3412; private staging protects before completion. |
| IO-03/3 | test_no_ack_deadline_and_completion_backpressure | Modeled100us transfer exceeds explicit50us deadline: IO_TIMEOUT, RX sentinel unchanged, single completion. Separate cancel/late-completion case grants next bus owner without old release corrupting it. |
| IO-03/4 | test_fifo_syscall_retry_preserves_arguments_and_one_status | Two actual protothreads issue same-bus SYSCALL together: one runs while other waits with arguments preserved; then second completes correct bytes/status, stack empty. |
| IO-03/5 | PENDING physical measurement | 100 readings of an actual Qwiic sensor with plausible values have not been collected. |
| IO-04/1 | test_pulse_limit_permissions_and_receive_fixture | 257-item pulse send returns IO_SEQUENCE_TOO_LONG; valid2-item receive retains output until completion, returns count2 and exact fixture words. |
| IO-04/2 | PENDING physical measurement | Physical DS18B20 reset/ROM read and valid sensor data not collected. Modeled pulse words do not prove one-wire electrical/protocol interoperability. |
| DEV-01/1 | test_two_local_devices_start_separate_driver_instances | Two local and one remote registry entries; real loader starts app plus2local driver contexts with exact device/bus/address/owned topics; remote has no local instance. |
| DEV-01/2 | test_local_remote_and_unknown_ids | Unknown logical ID100 locate returns DEV_UNKNOWN; local/remote role and board identity preserved. |
| DEV-02/1 | test_led_on_command_executes_bytecode_and_sets_only_declared_output | Real Flow upload/trial -> app command1/on -> driver configure_row OUTPUT -> pin_write high -> correlated value1/statusOK. Row2 OUTPUT/CONNECTED, gatesHiZ, high pin; all other rows remain input/HiZ. |
| DEV-02/2 | test_led_on_command_executes_bytecode_and_sets_only_declared_output | Actual second bytecode caller sends command99 outside .command led1 descriptor: DEV_COMMAND_REJECTED; driver receives only1. Generic full-width-command test remains. |
| DEV-03/1 | test_three_errors_then_good_value_recovers_and_emits_exact_payload | After3 errors DEVICE_ERROR/retries3 and exact state event; fourth report explicitly remains DEVICE_ERROR/retries3 and does not duplicate unchanged event. |
| DEV-03/2 | test_three_errors_then_good_value_recovers_and_emits_exact_payload | New good publication then Runtime round restores READY/retries0/errorOK and emits next exact state event; old cached publication cannot undo later fault in separate test. |
| DRV-01/1 | PENDING physical measurement | Actual TMP102/Qwiic package upload with temperatures visible on PC every interval remains a physical bench requirement. Host Flow/bytecode/temperature fixture is supplementary only. |
| DRV-01/2 | test_temperature_conversion_application_and_unplug | Actual loaded TMP102 bytecode with modeled registers: unplug gives DEVICE_ERROR/retries3, no new sample timestamp/qualityGOOD; reconnect/good sample restores READY/retries0. |

The generic device-command example returned argument+1; it did not itself switch
an LED output. A new device_led_on.sbs fixture now configures declared row2 as
OUTPUT in the driver, receives descriptor-authorized command1, writes its pin
high, and replies with value1/statusOK. The actual Flow upload/trial path creates
caller/invalid-caller/driver contexts. The integration checks actual row state,
pin mode/high readback, HiZ gates and other15rows input/HiZ; command99 is rejected.
This is the modeled electrical output for an external LED, not an observed LED
or a physical wiring recommendation. No LED-specific behavior enters middleware.

The row5 acceptance now invokes actual pin_read as well as the permission helper.
The fourth-error case now explicitly checks state/retries, not only unchanged
event count. DEV-03 is internally inconsistent: its file algorithm says <3retry,
=3ERROR and D35=3; the diagram says beyond3. Existing at3 behavior is preserved,
and by the fourth error stateERROR/event already hold. No quota was relaxed or
source acceptance rewritten. TMP102 bytecode still checks three retries and
signed12bit conversion; original positive/negative/boundary fixtures remain.

Source inspection confirms one physical bus arbitration slot across addresses,
FIFO8waiters, retained grants under queue pressure,32bus jobs/private TX/RX
staging and canceled targets detached before late completion. Old canceled work
cannot release a new owner or write a new program buffer. Pulse256item limits,
aligned persistent staging and16jobs preserve RX storage until physical HAL
retirement; actual host bytecode tests cover all unaligned offsets. Registry
metadata snapshots lock whole entries; command descriptors govern local driver
commands, four-command FIFOs retain generation tokens across timeouts, and only
new admitted good publication restores health. Good old cached samples cannot
undo a later fault; remote reachability does not restart a local driver.

98 C cases in6groups pass normal3.51s and ASan/UBSan4.37s. This includes Power/
Safety-backed loader integration, verifier and the actual TMP102 driver over
modeled registers/Flow, not real Qwiic. Native registry_threads/health_threads
pass2/2 normal3.59s and sanitized6.13s, sequential runs: concurrent registry
rebuild/read snapshots and fresh->stale/retry/error->fresh recovery. No MCU
latency/analog accuracy/physical sensor proof is inferred. Logs/evidence use
firmware-acceptance-io-device. Earlier five PRG immutable test/dependency snapshots
are deliberately updated only after every named original PRG row assertion runs
again; all other35 prior snapshots remain unchanged. No production capacity,
behavior, deadline, SDK body or target image changes. No fresh SDK/full-suite/
hosted-CI, physical test, flash/eFuse write, commit or push is claimed here.
