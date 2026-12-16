# Debug original acceptance review — 16 December 2026

Five tickets / eight original rows: seven software rows pass, one performance
measurement remains explicitly open. Whole-ticket completion stays false.

The new exact DBG-03 test uses actual zero-based PT2 and a one-byte NOP.
Initial test wrongly assumed third chapter starts at PC0; actual package offsets
are absolute (PC22). Corrected to initial PC+1 without changing production code.
39 current cases/3 groups pass normally (0.57s) and ASan/UBSan (0.81s).
Existing production native integration passes normal1.76s/sanitized1.80s: actual
Comm/Runtime/Safety/System, conditional break, single step, variable pages,
independent paused/running publishers, disconnect resumes execution.
Native executables use same unchanged production and existing native source;
new PT2 assertion is in cooperative test only. No ESP rebuild needed for these
three test-only changes. SDK image77f4a62... from Safe exit remains unchanged.

Disabled debug is dispatched once per turn to an instantiation with empty debug
macros, so no debug hook/table check exists inside its instruction loop. This
source fact and functional tests do not replace the required million-instruction
<1% timing comparison; that row remains unproven. No noisy benchmark threshold
has been added or claimed passed. Physical/common criteria remain deferred.

| Ticket/row | Actual assertion | Result |
|---|---|---|
| DBG-01/1 | Actual Flow rejects operand address, outside-chapter position, absent/wide PT and UINT32_MAX with DBG_INVALID_POSITION. | software pass |
| DBG-01/2 | Empty debug selects run_fast once per turn; its macro-instantiated loop has no per-instruction debug branch/table/hook. Functional fast-path test passes; original million-instruction timing comparison <1% NOT measured. | measurement pending |
| DBG-02/1 | Condition x>10 evaluated for11,5,11,5,11; neither x=5 visit pauses/counts, exactly third true visit pauses. Separate condition suite verifies eight-cell private stack and read-only state. | software pass |
| DBG-02/2 | Count target3 stops exactly at third qualifying visit, with one StoppedAt. | software pass |
| DBG-03/1 | Actual zero-based PT2 paused through Flow, Step executes exactly one NOP, StoppedAt reports initial absolute PC+1, instr_count1 and paused flag retained. | software pass |
| DBG-03/2 | While PT2 stays paused before/after single step, PT0 and PT1 actual bytecode increment locals1 then2; native test independently checks running publisher under paused peer. | software pass |
| DBG-04/1 | Actual Flow watch topic>30, action capture:25 does not trigger;31 starts owned10ms/1kHz analog capture,10 samples1200/2400 in exact order, matching generation and completed/quiescent. No physical temperature/ADC timing claim. | software pass |
| DBG-05/1 | Actual modeled USB disconnect while stopped clears breakpoint/debug pause at Runtime boundary and program finishes without manual Resume. Separate timeout test verifies linked at2999999us and cleanup at3000000us; native real contexts resume after modeled USB detach. | software pass |


## DBG01 million-instruction follow-up —16December2026

The original disabled-debug timing gap above is now covered by explicit host
measurements:21alternating paired1millioninstruction samples/path/profile,
absolute median delta<1percent normal and ASan/UBSan. All rawsamples retained;
defaultCTest checks identicalwork/state without a noisy timing gate. Isolated
test includes unchanged productionTU solely to expose staticrun_fast baseline;
noapplication/ESPproductionchange. OnlyDBG01review deliberately updated; other
84reviews current/unchanged. This is not deployedELF or physicalESPtiming proof.
Details:tools/DEBUG_COST.md.
