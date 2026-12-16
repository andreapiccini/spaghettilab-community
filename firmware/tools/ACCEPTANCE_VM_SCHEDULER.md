# VM-00..07 and SCH-01..04 acceptance review

Twelve original Vault tickets contain37 acceptance rows.36 software rows are
mapped to actual assertions and freshly revalidated. VM-07 row2 requires a
physical board run and remains pending. Whole-ticket completion_proven flags
remain false: these scoped checks do not certify common criteria, all later
cross-ticket functionality, hardware timing or target memory margins.

Authoritative backlog hashes and row counts were checked before recording this
review. software_acceptance_review stores each row, test, reviewed assertion and
immutable source SHA-256 snapshots. Existing LOG/BUS snapshots are preserved.
Legacy evidence entries are current source pointers, not row-proof snapshots.

| Ticket/row | Actual test | Reviewed assertion/result |
|---|---|---|
| VM-00/1 | test_halt_package | SBBP/version/header, one HALT chapter, total size and independent zlib CRC. |
| VM-00/2 | test_unknown_label_reports_line | Missing jump label raises AsmError naming label and source line3. |
| VM-00/3 | test_roundtrip_counter | Assemble/disassemble/reassemble yields byte-identical package. |
| VM-01/1 | test_three_protothreads | Three contexts: entry0/2/6 and chapters0/1/3, READY/READY/DONE, empty stack, no device. |
| VM-01/2 | test_too_many_protothreads | 33 protothreads refused with PRG_LIMITS. |
| VM-02/1 | test_mod_7_3 | 7 remainder3 equals1. |
| VM-02/2 | test_f2i_1_5 | Float1.5 truncates to integer1. |
| VM-02/3 | test_load_l_16_out_of_bounds | Local index16 returns VM_OUT_OF_BOUNDS. |
| VM-02/4 | test_dup_on_full_stack | Full32-cell DUP returns VM_STACK and keeps sp32. |
| VM-02/5 | test_add_wraps | INT32_MAX+1 equals INT32_MIN. |
| VM-02/6 | test_f2i_minus_1_7 | Float-1.7 truncates toward zero to-1. |
| VM-03/1 | test_turn_instruction_budget | 2500NOP/HALT yields READY pc1000, READY pc2000, FINISHED pc2501, then not runnable. |
| VM-03/2 | test_turn_yield | First turn stack1, next stack1/2, preserving values across yield. |
| VM-03/3 | test_turn_traps | DIV zero reports VM_DIVISION_BY_ZERO and exact pc10. |
| VM-03/4 | test_turn_traps | Opcode0xEE reports VM_INVALID_CODE and exact pc13. |
| VM-03/5 | test_turn_error_is_isolated | Faulted context stays ERROR while healthy context advances through three READY turns to FINISHED. |
| VM-04/1 | test_exact_jnz_counter_reaches_ten | Exact10-iteration JNZ fixture finishes with local0=10, local1=0. |
| VM-04/2 | test_call_nesting | CALL beyond VM_RETURN_LEVELS traps VM_NESTING. |
| VM-04/3 | test_ret_without_caller | RET with empty caller stack finishes context. |
| VM-05/1 | test_time_now | time_now returns modeled123456us on stack. |
| VM-05/2 | test_unknown_service | Unknown service returns VM_UNKNOWN_SERVICE. |
| VM-05/3 | test_wait_ms | wait10ms at5000us enters WAIT_TIME with wake15000us. |
| VM-05/4 | test_publish_not_declared | Undeclared publish returns IO_NOT_DECLARED and retains arguments. |
| VM-06/1 | test_exact_pt2_division_trap_reports_full_position_and_isolates_healthy_pt | Protothread2 DIVzero atpc39: ERROR code/position, exact8B event including code/32bitpc, one interpreter log with pt2/pc39. |
| VM-06/2 | test_exact_pt2_division_trap_reports_full_position_and_isolates_healthy_pt | Healthy protothread3 remains runnable through three turns after pt2 trap; pt2 remains ERROR. |
| SCH-01/1 | test_fairness_and_infinite_loop | 100 rounds give three ready contexts300 turns; both counters100. |
| SCH-01/2 | test_fairness_and_infinite_loop | Infinite context consumes bounded turns, reaches20000; counters still100 each. |
| SCH-02/1 | test_time_boundary_and_wrap | 10ms wait: at9ms remains WAITING; also checks uint64 wrap. |
| SCH-02/2 | test_time_boundary_and_wrap | 10ms wait: at10ms becomes runnable and executes the next counter increment. |
| SCH-02/3 | test_exact_topic400_event_at_20ms_resumes_waiter | Topic400 wait deadline50000us; event42 at20000us resumes READY after YIELD with value42/statusOK. |
| SCH-02/4 | test_exact_topic400_timeout_at_50ms_not_before | No event: still WAITING at49999us, at50000us resumes READY with IO_TIMEOUT. |
| SCH-03/1 | test_operations_and_late_completion | Operation deadline100ms completed at5ms resumes READY with length7 and OK. |
| SCH-03/2 | test_operations_and_late_completion | Next operation times out at100ms; stale and late completions cannot resume it twice or grow stack. |
| SCH-04/1 | test_stop_at_turn_boundary_and_slow_round_log | STOP queued during active turn takes effect before next ready context: next instruction count0. |
| SCH-04/2 | test_stop_at_turn_boundary_and_slow_round_log | Modeled15000us turn records max and slow-round log0xF004. |
| VM-07/1 | twin_loop_and_counter | Actual twin runs same entry/runtime for10s modeled time:99..101 publications on topic256, valuesi+1, timestamps within1ms. |
| VM-07/2 | PENDING physical board | Physical board trace not collected; PC/board10s comparison and real timing remain pending. |

The new vm_acceptance.sbs fixture makes the exact backlog examples explicit:
JNZ10 ends at10 (the previous CALL example intentionally doubles to20), topic400
waits50ms (the previous512/500ms cases remain), and protothread2 divides by zero
atpc39 while healthy protothread3 keeps yielding. The event check verifies all
8 bytes, full error/pc, and the matching interpreter log. All previous cases and
limits remain; this change adds four C tests and no production behavior.

Source inspection confirms1000-instruction turns, bounds/opcode checks before
operand access, separate bounded return stack, unsigned integer wrapping and
F2I truncation/saturation. Trap affects one context and emits event/log; scheduler
runs each ready context once per round, drains commands at turn boundaries,
checks topic delivery before timeout, and logs slow rounds. These are source/
model checks; a deadline cannot preempt a single blocking service in this VM.
Independent watchdog and target measurements remain separate requirements.

Seven selected CTest groups pass normal1.94s and ASan/UBSan2.41s:53 C cases,
6 Python assembler cases and2 twin integrations. Twin integrations each produce
100 correctly ordered/timestamped publications in10s of modeled time, including
an infinite competing context. demo.c has a portable trace hook and the compare
tool can compare captured board output, but no physical trace was collected.
The current target demo package is a later example; a board comparison must use
the identical loop_and_counter package and actual captured serial output.

Only host fixture/test/documentation files change. No new SDK build, full host
suite, hosted CI, flash, eFuse operation, commit or push is claimed for this
block. Previous compiled target artifacts remain unchanged. No native timing
threshold was relaxed and no previous failing assertion was removed.
