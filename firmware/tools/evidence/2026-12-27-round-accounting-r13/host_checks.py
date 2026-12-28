import json,subprocess,re
from pathlib import Path
r=Path(__file__).resolve().parent;w=r.parent;b=r/'host';f=w/'cpu-diagnostic-counters/firmware'
b.mkdir(exist_ok=True)
flags=['-DSBB_TARGET=sim','-DPython3_EXECUTABLE=/Users/andreapiccini/Documents/Codex/2026-12-12/new-chat/work/venv/bin/python','-DSBB_BUILD_TESTS=ON','-DCMAKE_C_FLAGS=-O2 -g -fsanitize=undefined -fno-omit-frame-pointer']
values={'SBB_EXPERIMENT_RUNTIME_R2':'ON','SBB_EXPERIMENT_R2_ORDINARY_IRQ_PREEMPT':'OFF','SBB_EXPERIMENT_R2_INSTRUCTION_IRQ_POLL_ONLY':'OFF','SBB_EXPERIMENT_R2_OPERAND_CACHE':'OFF','SBB_EXPERIMENT_R2_RECOVERY_EMPTY_HINT':'ON','SBB_EXPERIMENT_R2_HOT_CODE_IRAM':'OFF','SBB_EXPERIMENT_R2_VPORT_COMM_HINT':'ON','SBB_EXPERIMENT_DEADLINE_TIMER':'ON','SBB_EXPERIMENT_HEALTH_STOP_ATOMIC':'ON','SBB_EXPERIMENT_ROW_ADMISSION_SNAPSHOT':'ON','SBB_EXPERIMENT_DEADLINE_BURST_BUDGET':'OFF','SBB_RUNTIME_SERVICE_CORE':'0','SBB_RUNTIME_FRAGMENT_INSTRUCTIONS':'16','SBB_EXPERIMENT_R2_FIRST_RESUME_DISPATCH':'ON','SBB_EXPERIMENT_R2_DEADLINE_REENTRY':'ON','SBB_EXPERIMENT_R2_POST_WAKE_DISPATCH':'ON','SBB_EXPERIMENT_DEADLINE_CLOCK_BRACKET':'ON','SBB_EXPERIMENT_R2_FINALIZE_BACKGROUND':'ON','SBB_EXPERIMENT_BUS_SUBSCRIPTION_INDEX':'OFF','SBB_EXPERIMENT_R2_DEADLINE_FIRST_STEP':'OFF','SBB_EXPERIMENT_R2_DEADLINE_CONTINUATION':'OFF','SBB_EXPERIMENT_R2_DEADLINE_SAFEPOINTS':'OFF'}
values['SBB_EXPERIMENT_ROUND_ACCOUNTING_IRAM']='ON'
values['SBB_EXPERIMENT_SAFETY_RECHECK_ATOMIC']='ON'
values['SBB_EXPERIMENT_RECORDER_IDLE_GUARD']='ON'
values['SBB_EXPERIMENT_POST_SCHEDULER_CHECKPOINT']='ON'
values['SBB_EXPERIMENT_DEBUG_EMPTY_GUARD']='ON'
values['SBB_EXPERIMENT_BUS_WAKE_BITS']='OFF'
values['SBB_EXPERIMENT_ROW_RUNTIME_PENDING_HINT']='ON'
values['SBB_EXPERIMENT_ROW_EMPTY_PREFIX']='ON'
values['SBB_EXPERIMENT_BUS_EMPTY_WAKE_GUARD']='ON'
values['SBB_EXPERIMENT_RECORDER_COMPACT_STORAGE']='ON'
values['SBB_EXPERIMENT_RECORDER_IDLE_GUARD']='ON'
values['SBB_EXPERIMENT_POST_SCHEDULER_CHECKPOINT']='ON'
values['SBB_EXPERIMENT_DEBUG_EMPTY_GUARD']='ON'
values['SBB_EXPERIMENT_BUS_WAKE_BITS']='OFF'
values['SBB_EXPERIMENT_RECORDER_INDEX_STORAGE']='ON'
values['SBB_EXPERIMENT_RECORDER_NIBBLE_STORAGE']='ON'
flags+=['-D'+k+'='+v for k,v in values.items()]
names=['scheduler', 'program_manager']
v={'completed':False,'scope':'R13 original accounting and cold trial completion scheduler/program manager UBSan regressions','steps':[]}
for name,args in [('configure',['cmake','-S',str(f),'-B',str(b)]+flags),('build',['cmake','--build',str(b),'-j4','--target']+['test_'+x for x in names]),('ctest',['ctest','--test-dir',str(b),'-R','^('+'|'.join(names)+')$','--output-on-failure','--no-tests=error','-j1'])]:
 with (r/('host-'+name+'.log')).open('w') as log:p=subprocess.run(args,stdout=log,stderr=subprocess.STDOUT)
 v['steps'].append({'step':name,'args':args,'exit':p.returncode});(r/'host-result.json').write_text(json.dumps(v,indent=2)+'\n');print(name,p.returncode,flush=True)
 if p.returncode:break
v['completed']=len(v['steps'])==3 and all(x['exit']==0 for x in v['steps']);(r/'host-result.json').write_text(json.dumps(v,indent=2)+'\n')
