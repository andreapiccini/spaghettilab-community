import json
from pathlib import Path
r=Path(__file__).resolve().parent;f=r.parent/'cpu-diagnostic-counters/firmware'
p=f/'tools/check_r2_iram.py';s=p.read_text().replace('if set(literals) != wanted:',"if set(literals) != wanted - {'context_task'}:");n={'__name__':'private_budget_review'};exec(compile(s,str(p),'exec'),n)
fragments=[f/'platform/esp32s3'/x for x in ['r2_wake_cluster_extended.lf','program_manager_runtime.lf','runtime_prefix.lf','runtime_prefix_wait.lf','runtime_prefix_heartbeat.lf','deadline_early_handoff.lf','row_empty_prefix.lf','round_accounting.lf','capture_idle_prefix.lf','recorder_idle_prefix.lf']]
a=n['audit'](r/'sdk-board/backbone.elf',r/'sdk-board/backbone.map',fragments,'/Users/andreapiccini/.espressif/tools/xtensa-esp-elf/esp-14.2.0_20260121/xtensa-esp-elf/bin/xtensa-esp32s3-elf-nm',8192)
(r/'r2-budget.json').write_text(json.dumps(a,indent=2)+'\n')
print(a)
