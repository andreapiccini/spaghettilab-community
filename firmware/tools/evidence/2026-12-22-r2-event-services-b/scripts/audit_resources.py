import json,shlex,subprocess
from pathlib import Path
r=Path(__file__).resolve().parent;w=r.parent;f=w/'cpu-diagnostic-counters/firmware';ref=w/'v1-readiness-2026-12-20/sdk-board';b=r/'sdk-board';xt='/Users/andreapiccini/.espressif/tools/xtensa-esp-elf/esp-14.2.0_20260121/xtensa-esp-elf/bin/xtensa-esp32s3-elf-'
sec=lambda p:{x.split()[0]:int(x.split()[1]) for x in subprocess.check_output([xt+'size','-A',str(p/'backbone.elf')],text=True).splitlines() if x.startswith('.') and len(x.split())==3}
a,z=sec(ref),sec(b);static=['.dram0.data','.dram0.bss','.noinit','.rtc.data','.rtc.bss','.rtc_noinit','.rtc_reserved','.rtc.force_slow','.rtc.force_fast'];out={'completed':False,'scope':'Approved deadline trace phase1 plus R1 against25d53, no other observers or masks','static_section_deltas':{k:z.get(k,0)-a.get(k,0) for k in static},'text_delta':sum(v-a.get(k,0) for k,v in z.items() if 'text' in k),'frames':{},'config_identical':(ref/'sdkconfig').read_bytes()==(b/'sdkconfig').read_bytes()};assert 0<=sum(out['static_section_deltas'].values())<=4096,out;assert out['text_delta']<=65536 and out['config_identical']
commands=json.loads((b/'compile_commands.json').read_text())
def compile(label,module,name,baseline=False,off=False):
 src=f/module/(name+'.c')
 if baseline:
  dest=r/('baseline-'+name);dest.mkdir(exist_ok=True)
  for n in [name+'.c']+(['turn_loop.inc'] if name=='interpreter' else []):(dest/n).write_bytes(subprocess.check_output(['git','show','80e6af7:firmware/'+module+'/'+n],cwd=f))
  src=dest/(name+'.c')
 cmd=next(x for x in commands if x['file']==str(f/module/(name+'.c')));args=shlex.split(cmd['command']);o=r/(label+'-'+name+'.o');args[args.index('-o')+1]=str(o);args[args.index('-c')+1]=str(src)
 for flag in ('-MF','-MT'):
  if flag in args:i=args.index(flag);del args[i:i+2]
 args=[x for x in args if x!='-MD' and not(baseline and x.startswith(('-DSBB_EXPERIMENT_DEADLINE_CLOCK_BRACKET','-DSBB_EXPERIMENT_R2_FIRST_RESUME_DISPATCH','-DSBB_EXPERIMENT_R2_POST_WAKE_DISPATCH','-DSBB_EXPERIMENT_R2_DEADLINE_REENTRY','-DSBB_EXPERIMENT_R2_DEADLINE_FIRST_STEP','-DSBB_EXPERIMENT_R2_FINALIZE_BACKGROUND','-DSBB_EXPERIMENT_R2_DEADLINE_SAFEPOINTS','-DSBB_EXPERIMENT_BUS_SUBSCRIPTION_INDEX','-DSBB_DIAG_R2_ROW_LOCK_TRACE','-DSBB_DIAG_R2_PUBLISH_COST_TRACE','-DSBB_DIAG_R2_CRITICAL_WINDOW_TRACE','-DSBB_DIAG_R2_SYSCALL_CONTEXT_TRACE','-DSBB_DIAG_CPU_PROFILE','-DSBB_DIAG_RX_COMPARE','-DSBB_DIAG_RUNTIME_PROFILE','-DSBB_EXPERIMENT_DEADLINE_TIMER','-DSBB_DIAG_DEADLINE_TRACE','-DSBB_EXPERIMENT_ROW_ADMISSION_SNAPSHOT','-DSBB_EXPERIMENT_DEADLINE_BURST_BUDGET','-DSBB_DEADLINE_URGENT_INSTRUCTIONS','-DSBB_EXPERIMENT_RUNTIME_R2','-DSBB_RUNTIME_SERVICE_CORE','-DSBB_RUNTIME_FRAGMENT_INSTRUCTIONS')))]+['-I'+str(f/module),'-fstack-usage'];p=subprocess.run(args,cwd=cmd['directory'],capture_output=True,text=True);(r/(label+'-'+name+'-stack.log')).write_text(p.stdout+p.stderr);assert p.returncode==0,p.stderr
 stack={x.split('\t')[0].rsplit(':',1)[1]:int(x.split('\t')[1]) for x in o.with_suffix('.su').read_text().splitlines()};return stack,o
for module,name in [('app/entry','contexts'),('app/interpreter','interpreter'),('app/scheduler','scheduler')]:
 before,_=compile('baseline',module,name,True);after,_=compile('candidate',module,name);delta={k:v-before[k] for k,v in after.items() if k in before};new={k:v for k,v in after.items() if k not in before};
 if name=='receive':
  for renamed in ('receive_round_optimized','receive_round_reference'):
   assert after[renamed]-before['can_receive_round']<=256
   new.pop(renamed)
 assert all(v<=256 for v in delta.values()),(name,delta)
 for k,v in new.items():assert v-before.get('interpreter_run_turn',0)<=96 if k=='interpreter_run_turn_until' else v<=256,(name,new)
 out['frames'][name]={'baseline':before,'candidate':after,'deltas':delta,'new':new}
stack,_=compile('candidate','platform/esp32s3','hal_deadline_esp32s3');assert all(v<=256 for v in stack.values()),stack;out['frames']['hal_deadline']=stack
for name in ['hal_platform_services_esp32s3']:
 before,_=compile('baseline','platform/esp32s3',name,True);after,_=compile('candidate','platform/esp32s3',name);delta={k:v-before[k] for k,v in after.items() if k in before};assert all(v<=256 for v in delta.values());out['frames'][name]={'baseline':before,'candidate':after,'deltas':delta}
out['iram_text_delta']=sum(v-a.get(k,0) for k,v in z.items() if 'iram' in k and 'text' in k)
before,_=compile('baseline','middleware/health_supervisor','health_supervisor',True);after,_=compile('candidate','middleware/health_supervisor','health_supervisor');delta={k:v-before[k] for k,v in after.items() if k in before};assert all(v<=256 for v in delta.values());out['frames']['health_supervisor']={'baseline':before,'candidate':after,'deltas':delta}
stack,_=compile('candidate','app/interpreter','svc_time');assert all(v<=256 for v in stack.values());out['frames']['svc_time']=stack
before,_=compile('baseline','middleware/row_manager','row_manager',True);after,_=compile('candidate','middleware/row_manager','row_manager');delta={k:v-before[k] for k,v in after.items() if k in before};assert all(v<=256 for v in delta.values());new={k:v for k,v in after.items() if k not in before};assert all(v<=256 for v in new.values());out['frames']['row_manager']={'baseline':before,'candidate':after,'deltas':delta,'new':new}

# R2 is a new bounded worker architecture; its approved budgets replace the
# Burst-only64B chain constraint, not the existing256B per-function ceiling.
for module,name in [('app/mode_manager','mode_manager'),('app/program_manager','swap')]:
 before,_=compile('baseline',module,name,True);after,_=compile('candidate',module,name);delta={k:v-before[k] for k,v in after.items() if k in before};assert all(v<=256 for v in delta.values());out['frames'][name]={'baseline':before,'candidate':after,'deltas':delta}
for module,name in [('middleware/runtime_services','runtime_services')]:
 stack,_=compile('candidate',module,name);assert all(v<=256 for v in stack.values()),stack;out['frames'][name]=stack
assert out['iram_text_delta']<=4096,out['iram_text_delta']
out['scope']='Approved R2 against25d53; static4KiB,text64KiB,IRAM4KiB,frames+256B; SDK config unchanged; task+queue init heap12KiB still requires MCU measurement'
out['completed']=True;(r/'resource-audit.json').write_text(json.dumps(out,indent=2)+'\n');print({k:v for k,v in out.items() if k!='frames'})
