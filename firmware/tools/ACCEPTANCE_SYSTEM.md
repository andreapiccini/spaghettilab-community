# Settings/System/Health/diagnostics original-row review

Nine original tickets SET-01/SYS-01..03/HLT-01..02/LOG-02..04 contain16 rows.
All16 software rows are mapped below. Vault hashes/row counts are checked;
immutable reviewed source snapshots live in acceptance_audit.json. Whole-ticket
completion remains false: modeled reset/time/retention are not physical proof.

| Ticket/row | Actual test | Reviewed assertions |
|---|---|---|
| SET-01/1 | test_read_default_write_live_led_and_reject_calibration | Flow write of factory calibration returns SYS_KEY_NOT_ALLOWED. |
| SET-01/2 | test_read_default_write_live_led_and_reject_calibration | Normalized brightness0.1 is encoded by authoritative u8 percent key as10; write succeeds and actual INPUT-row green LED becomes25, versus2 at1percent; zero refused. |
| SET-01/3 | test_factory_preserves_all_calibration_stops_vm_and_erases_packages | Confirmed factory reset stops VM/reference, erases packages/topology/blackbox, preserves known gain0.95 and unknown calibration0x6F; actual sim_restart and whole firmware recreation recheck default brightness10/calibration/no user contexts. |
| SYS-01/1 | test_empty_boot_publishes_idle_and_logs_transition | Empty boot selects Idle, tells real LED interface Idle, publishes mode and logs BOOT->IDLE; full renderer Idle cycle covered separately. |
| SYS-01/2 | test_complete_upload_trial_commit_and_boot | Real saved package restarts without new PC upload, becomes ACTIVE/NORMAL with one waiting context. |
| SYS-01/3 | test_all_canonical_transitions_and_self_loops | Independent canonical7x7 transition matrix including STANDBY->UPDATING refusal, self loops and actual state after allowed/refused request; private firmware/safe-rollback edges remain separately scoped. |
| SYS-02/1 | test_missing_each_chip_is_logged_and_has_no_runtime | Missing modeled expander0x22 (also40/20/21) yields Recovery/log with failed address, no Runtime/CAN, Safety/Comm/System alive and VPORT0; separate Recovery case checks red-only16LEDs and read-only diagnosis. |
| HLT-01/1 | test_registration_and_exact_timeout_boundary | Runtime500ms exact boundary healthy, +1us SYS_WATCHDOG; cleanup then restart requested, retained capsule identifies Runtime and confirmed isolation. Native entry watchdog additionally pauses actual Runtime thread. |
| HLT-01/2 | test_one_hour_alive_has_no_restart_or_hardware_expiry | 360000steps x10ms = one modeled hour, all registered parts beat within limits; no restart/watchdog expiry/cleanup. Not a real-time physical hour soak. |
| SYS-03/1 | test_three_real_reboots_latch_safe_and_clean_boot_does_not_clear | Three actual modeled reset/recreate cycles count1/2/3 and latch Safe. All five cooperative contexts drive actual System rendering: all16LEDs red-only, common red level rises between0.5s and1s, no further reset. Clean command reboot keeps crash latch. |
| SYS-03/2 | test_three_crashes_exit_safe_to_standby_without_executing_saved_program | After three saved-program crash resets, unconfirmed Flow request refused; confirmed request attaches saved code STOPPED, repliesOK in STANDBY, zero locals and allHiZ remain until explicit Start. Empty-safe confirmation also stays Standby through later polls. |
| HLT-02/1 | test_internal_pressure_is_not_hidden_by_free_psram | Internal memory85percent used gives exact warning event/percentage and topic85 even while PSRAM free; no repeated warning storm; recovery event0 and no watchdog/reset. |
| LOG-02/1 | test_all_two_hundred_fit_pages_and_legacy_returns_latest | After237records/causeSYS_WATCHDOG/Runtime and actual modeled reboot, real ReadBlackBox USB pages retrieve last200ordered args37..236 with reason/cause/detail/boot/generation; legacy query returns latest32. |
| LOG-03/1 | test_levels_commit_then_apply_reject_partial_or_failed_changes | Flow enables DEBUG for internal bus, actual debug123 arrives while PowerDEBUG filtered; durable32byte table verified, failed write preserves enabled level and reboot reloads it. |
| LOG-03/2 | test_slow_reader_counts_refused_records_and_reports_final_loss_only | Blocked/slow Flow with many logs: actual received records and final lost count account for all5000 exactly; lost-only notice retained/retried without inflated losses. |
| LOG-04/1 | test_three_topics_for_sixty_seconds_keep_time_topic_and_raw_values | 3topics x6000ticks/10ms over modeled60s: download18000records/216000bytes, exact ordered timestamps/topic IDs/raw values and no extra record after stop. |

The audit found a real SYS-03 behavior mismatch: ExitSafeMode selected Idle,
contrary to the canonical Safe->Standby edge. A saved-program/three-reset
regression failed on the old source (expected3/Standby, got1/Idle). The fix now
verifies/attaches saved code through Runtime with the scheduler stopped; no
instruction or driver init executes until an explicit Start. Confirmation with
no saved program still enters the canonical waiting state and stays there until
an explicit lifecycle change; a later clean empty boot returns Idle.

A durable next-safe=1 flag fences the transaction before clearing crash count;
only after transition succeeds is it cleared. Final-write failure rolls back to
Safe and reboot honors the flag even with crash_count=0. Pending requests block
new mutators; replies are scoped to the original Flow epoch. NVS failure and bad
HiZ readback preserve Safe, saved slot and stopped code. See SAFE_EXIT.md.

The first extra fault test used settings_changed as an injection point, but
notifications are deferred until after writes, so that test injected too late
and correctly failed. The corrected test uses an explicit SIM-only scheduled KV
failure before the third valid set. A separate model case proves one-shot/no
mutation, invalid/protected writes not consuming the schedule, invalid maximum
preserving it, and reset clearing it. No hardware storage interface was changed.
Factory reset is now checked after actual sim_restart/full firmware recreation,
not solely the old settings cache. Three-reset red breathing is observed through
all actual cooperative contexts/System renderer for all16 LEDs.

Local validation:144/144 normal431.78s and144/144ASan553.17s for the application
correction. The later SIM-only fault scheduling and extra assertions are covered
by current87cases/5groups normal2.49s/ASan3.28s. Five application production file
hashes are identical to the full runs. All37 native groups pass normal210.13s and
sanitized212.21s sequentially; actual demo0xFFF0 watchdog passes1/1 in1.14s.
Four ESP images compile. Board image1437072B SHA77f4a62ea63f5731ec08c1c6a849bd88ba404f436c1daf7097c22b4a50d546d6
passes esptool checksum/hash and actual host Flow transfer/readback in2807chunks/
2810requests;3cases pass normal/ASan. That image is copied, not executed on ESP.
No physical boot/new version/flash/eFuse write/commit/push/hosted CI is claimed.

Thirteen prior PRG/IO/DEV/DRV test/source snapshots were deliberately re-reviewed
only after their named assertions passed; the other40 prior snapshots remain
unchanged. This block raises reviewed software-row coverage to62tickets, not
62whole accepted tickets. Original70KB/128KB contradiction stays open.
