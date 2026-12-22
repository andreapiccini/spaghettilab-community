# Backlog: SCH-01..04.
sbb_test_program(scheduler test/programs/scheduler_cases.sbs)
sbb_test_program(scheduler test/programs/services.sbs)
sbb_test_program(scheduler test/programs/vm_acceptance.sbs)

sbb_test_program(scheduler test/programs/deadline_burst.sbs)
if(SBB_EXPERIMENT_DEADLINE_BURST_BUDGET)
  target_compile_definitions(test_scheduler PRIVATE SBB_EXPERIMENT_DEADLINE_BURST_BUDGET=1
      SBB_DEADLINE_URGENT_INSTRUCTIONS=${SBB_DEADLINE_URGENT_INSTRUCTIONS})
endif()

sbb_test_program(scheduler test/programs/deadline_continuation.sbs)

sbb_test_program(scheduler test/programs/deadline_first_step.sbs)

sbb_test_program(scheduler test/programs/deadline_reentry.sbs)

sbb_test_program(scheduler test/programs/deadline_post_wake.sbs)
sbb_test_program(scheduler test/programs/deadline_ordinary_irq.sbs)
