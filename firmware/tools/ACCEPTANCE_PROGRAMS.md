# PRG-01..05 acceptance review

Five original tickets contain15 rows.14 now pass fresh software checks. PRG-01 row2
is contradictory: its original acceptance asks to reject70KB, while its same
algorithm sets128KB total and64KB code. The loader correctly retains128KB total;
the unchanged test accepts70000 and rejects131073. This row is explicitly open,
not silently rewritten or certified. PRG-03 row3 now has direct cooperative boundary observations as described below;
all native/target interleavings remain outside that proof.
Whole completion flags remain false; physical power/flash/HiZ/timing are pending.

| Ticket/row | Test | Reviewed assertion/result |
|---|---|---|
| PRG-01/1 | test_verified_inactive_slot_keeps_old_program_running | Verified multichunk loader_large bytes match inactive slot1 while old slot0 counter keeps increasing and PACKAGE_READY stays pending Start. software_SIM_pass |
| PRG-01/2 | test_digest_failure_and_size_boundary | Original row requires70KB rejection, but same authoritative ticket explicitly sets128KB total. Actual test accepts70000 and rejects131073. No limit reduced. conflicting_authoritative_requirements |
| PRG-01/3 | test_old_program_runs_during_receive_and_disconnect | Half of1024B sent, old counter progresses; USB disconnect restores ACTIVE slot0 and exact old package bytes. software_SIM_pass |
| PRG-02/1 | test_bad_codes_jumps_and_indexes | Invalid relative jump rejected with position0; opcode, local, service, topic and truncated operands also refused. software_SIM_pass |
| PRG-02/2 | test_header_versions_crc_and_overlapping_sections | ISA major2 returns PRG_INCOMPATIBLE; CRC/header/section overlap invalid cases checked. software_SIM_pass |
| PRG-02/3 | test_stack_underflow_overflow_and_types | 33pushes rejected with position64; underflow, scalar types and branch stack mismatch also rejected. software_SIM_pass |
| PRG-02/4 | test_valid_packages_and_repeated_scratch_release | Counter verified100times; functions/control/recursive fixtures verify successfully. software_SIM_pass |
| PRG-02/5 | test_global_conflict_and_resource_permissions | Two chapters writing same global with conflicting types rejected atposition10; samechapter conflict at9. software_SIM_pass |
| PRG-03/1 | test_complete_upload_trial_commit_and_boot | Healthy trial commits active slot/digest after5.2s driven including asynchronous isolation; correlated ResultOK. Native test additionally requires>=5s real host elapsed. software_SIM_pass |
| PRG-03/2 | test_bad_new_program_rolls_back_old | New trap after1s: correlated PRG_TRIAL_FAILED; previous slot0 ACTIVE and old topicGOOD. software_SIM_pass |
| PRG-03/3 | test_swap_stops_old_before_binding_and_starting_only_new_contexts | Existing Runtime binding boundary observes exactly2 new zeroed contexts while stopped/HiZ; prior old1 was frozen awaiting isolation. Actual topology hook retained. New10/100 sentinels then run and slot1 commits. software_SIM_pass |
| PRG-04/1 | test_stop_resume_delete_and_reboot | Confirmed Delete yields EMPTY/Idle, all16gatesHiZ, both entire131072B slots erased, active255. Separate tests enforce isolation before ack/erase and preserve flash on bad readback. software_SIM_pass |
| PRG-04/2 | test_stop_resume_delete_and_reboot | After sim_restart, no saved package starts: PACKAGE_EMPTY. This is modeled reboot, not physical power cycling. software_SIM_pass |
| PRG-05/1 | test_complete_upload_trial_commit_and_boot | After sim_restart and firmware startup without a new Hello, saved program is ACTIVE with one waiting context. software_SIM_pass |
| PRG-05/2 | test_corrupt_saved_slot_does_not_boot | Corrupt saved byte then sim_restart: EMPTY/Idle, zero contexts and program-manager PRG_INTEGRITY log. software_SIM_pass |

One new case uploads and verifies a valid multichunk replacement, compares the
inactive slot bytes and proves the old counter still advances before Start.
Two existing cases now assert all16 HiZ states/full262144B erased storage after
Delete and the explicit PRG_INTEGRITY boot log/Idle after saved-slot corruption.
Original valid/negative cases remain. No production behavior/limit changed.

49 C cases pass in2 groups normal2.10s and ASan/UBSan2.73s. Separate native
program_threads runs actual concurrent contexts and maximum-code upload, checks
healthy watchdog and five-second commit/automatic Fault; normal and sanitized
runs are sequential. Its host modeled PSRAM peak2077093B is not physical heap
availability or fragmentation evidence. Logs and immutable source snapshots are
saved under firmware-acceptance-prg. No full simulator/native-suite pass, fresh
SDK build, physical test, flash, eFuse write, commit or push is claimed here.

The original authoritative backlog is preserved. Its128KB total limit and70KB
acceptance contradiction is recorded for reconciliation; dropping capacity to
64KB would also contradict existing native maximum-code upload behavior.
Actual source enforces isolation and outstanding-operation quiescence before
unloading old code. Scheduler invokes swap commands between turns, unload
clears contexts and load creates the replacement before scheduler start. These
source facts and lifecycle tests do not certify all native interleavings.


## Follow-up: observed old/new swap boundaries

A new swap_pair fixture distinguishes new chapter0/1 with10/100 counters from
the old single running context. After queued Start, one real Runtime step leaves
the old context unchanged, scheduler disabled, detach statusHAL_BUSY and no
success reply. The existing topics-ready binding hook is temporarily decorated
in this test: it asserts exactly2 new contexts, zero locals/stacks/instruction
counts, scheduler disabled and all16gatesHiZ, then calls the original real
topology_discovery_topics_ready action. No production hook or behavior is added.
After100ms both new contexts alone have10/100 and are waiting in trial; after
another5.1s, correlated success commits slot1. The hook is restored after the
case; ordinary fixture reinitialization also clears/rebinds it between tests.

Fresh50 C cases in2 groups pass normal1.82s and ASan/UBSan2.91s. All prior PRG
row test names pass again before affected review snapshots are deliberately
updated. Earlier native logs remain evidence for unchanged native lifecycle
sources; those native runs were not repeated for this host-only fixture change.
PRG-03/3 is now software-proven within the stated cooperative/source scope,
not every MCU interleaving. PRG-01's contradictory70KB row remains unresolved.
There is no production capacity/deadline/task change, fresh SDK build or hardware
proof. Whole-ticket completion flags remain false.
