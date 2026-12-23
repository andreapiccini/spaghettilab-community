import json,subprocess,re
from pathlib import Path
r=Path(__file__).resolve().parent;w=r.parent;b=w/'v1-runtime-r2-2026-12-21/sanitized';f=w/'cpu-diagnostic-counters/firmware'
assert json.loads((w/'v1-r2-consolidation-2026-12-22/default-local-network-retry.json').read_text())['completed']
flags=['-D'+k+'=OFF' for k in re.findall(r'^(SBB_DIAG_[A-Z0-9_]+):BOOL=',(b/'CMakeCache.txt').read_text(),re.M)]
values={'SBB_DIAG_R2_CAUSAL_TIMING':'OFF','SBB_EXPERIMENT_RUNTIME_R2':'ON','SBB_EXPERIMENT_R2_ORDINARY_IRQ_PREEMPT':'OFF','SBB_EXPERIMENT_R2_INSTRUCTION_IRQ_POLL_ONLY':'OFF','SBB_EXPERIMENT_R2_OPERAND_CACHE':'OFF','SBB_EXPERIMENT_R2_RECOVERY_EMPTY_HINT':'OFF','SBB_EXPERIMENT_R2_EVENT_SERVICES_A':'OFF','SBB_EXPERIMENT_R2_EVENT_SERVICES_B':'OFF','SBB_EXPERIMENT_R2_HOT_CODE_IRAM':'OFF','SBB_EXPERIMENT_R2_VPORT_COMM_HINT':'ON','SBB_EXPERIMENT_DEADLINE_TIMER':'ON','SBB_EXPERIMENT_HEALTH_STOP_ATOMIC':'ON','SBB_EXPERIMENT_ROW_ADMISSION_SNAPSHOT':'ON','SBB_EXPERIMENT_DEADLINE_BURST_BUDGET':'OFF','SBB_RUNTIME_SERVICE_CORE':'0','SBB_RUNTIME_FRAGMENT_INSTRUCTIONS':'8','SBB_EXPERIMENT_R2_FIRST_RESUME_DISPATCH':'ON','SBB_EXPERIMENT_R2_DEADLINE_REENTRY':'ON','SBB_EXPERIMENT_R2_POST_WAKE_DISPATCH':'ON','SBB_EXPERIMENT_DEADLINE_CLOCK_BRACKET':'ON','SBB_EXPERIMENT_R2_FINALIZE_BACKGROUND':'ON','SBB_EXPERIMENT_BUS_SUBSCRIPTION_INDEX':'OFF','SBB_EXPERIMENT_R2_DEADLINE_FIRST_STEP':'OFF','SBB_EXPERIMENT_R2_DEADLINE_CONTINUATION':'OFF','SBB_EXPERIMENT_R2_DEADLINE_SAFEPOINTS':'OFF'}
flags+=['-D'+k+'='+v for k,v in values.items()]
assert values['SBB_RUNTIME_FRAGMENT_INSTRUCTIONS']=='8' and values['SBB_DIAG_R2_CAUSAL_TIMING']=='OFF' and values['SBB_EXPERIMENT_R2_EVENT_SERVICES_A']=='OFF'
names=['scheduler','interpreter','entry_health','runtime_services','platform_services_hal','deadline_clock_hal','internal_bus','row_manager','flow_channel','health_supervisor','debug_cost','debug_control','watchpoints','program_manager','safety_supervisor','io_access','device_registry','device_commands','remote_commands']
v={'completed':False,'scope':'ASan/UBSan functional regressions of selected R2/no-observer profile, not MCU performance or full hardware coverage','steps':[]}
for name,args in [('configure',['cmake','-S',str(f),'-B',str(b)]+flags),('build',['cmake','--build',str(b),'-j4','--target']+['test_'+x for x in names]),('ctest',['ctest','--test-dir',str(b),'-R','^('+'|'.join(names)+')$','--output-on-failure','--no-tests=error','-j1'])]:
 with (r/('host-'+name+'.log')).open('w') as log:p=subprocess.run(args,stdout=log,stderr=subprocess.STDOUT)
 v['steps'].append({'step':name,'args':args,'exit':p.returncode});(r/'host-result.json').write_text(json.dumps(v,indent=2)+'\n');print(name,p.returncode,flush=True)
 if p.returncode:break
v['completed']=len(v['steps'])==3 and all(x['exit']==0 for x in v['steps']);(r/'host-result.json').write_text(json.dumps(v,indent=2)+'\n')
