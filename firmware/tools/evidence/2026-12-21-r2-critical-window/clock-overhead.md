# Clock and overlap accounting

The new window has256B static,zero additional IRAM and no allocations/tasks.
Phase transition: one additional hal_time_us only while a PT0 window is active.
Syscall entry/exit: one additional clock each with the syscall gateON, including
calls crossing creation/end of the wait. Fragment entry/end reuse the two
existing r2_run timestamps; Wait/Armed/Ready/Resume reuse existing observer time.
Reset/cancel/program identity add no clock reads. IRQ is unchanged.
Measured phase times contain fragments, which contain syscalls. Do not add these
groups. Call/fragment times include waiting/preemption and some instrumentation,
not exclusive CPUcycles. Resume timestamp precedes diagnostic close/copy work:
the next real opcode follows the hook. ON is attribution only,not an OFF
performance guarantee. Frame ID plus Scheduler epoch disambiguates stale data.
