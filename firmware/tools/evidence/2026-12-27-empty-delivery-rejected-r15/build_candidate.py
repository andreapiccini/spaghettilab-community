import json,subprocess,shlex,os,hashlib,shutil,re,time
from pathlib import Path
r=Path(__file__).resolve().parent;w=r.parent;f=w/'cpu-diagnostic-counters/firmware';b=w/'v1-single-board-final-2026-12-25/sdk-work';ref=w/'timer-round-accounting-r13b-2026-12-27/sdk-board';snap=r/'sdk-board';snap.mkdir(exist_ok=True)
sdk='/Users/andreapiccini/.espressif/python_env/idf5.5_py3.15_env/bin/python';xt='/Users/andreapiccini/.espressif/tools/xtensa-esp-elf/esp-14.2.0_20260121/xtensa-esp-elf/bin/xtensa-esp32s3-elf-'
d={'completed':False,'scope':'R15 empty delivery tail returns after original full commit and unlock','source_commit':subprocess.check_output(['git','rev-parse','HEAD'],cwd=f,text=True).strip(),'steps':[]}
files=list(dict.fromkeys(list(json.loads((w/'v1-sb20-quiet-guard-2026-12-25/candidate-build.json').read_text())['source_files'])+['firmware/app/scheduler/drain_nonempty.inc','firmware/app/scheduler/scheduler.c','firmware/platform/esp32s3/runtime_prefix_wait.lf','firmware/platform/esp32s3/runtime_prefix.lf','firmware/platform/esp32s3/timer_mini_trace.inc','firmware/platform/esp32s3/runtime_prefix.lf','firmware/app/interpreter/svc_time.c','firmware/CMakePresets.json','firmware/platform/esp32s3/Kconfig.projbuild','firmware/platform/esp32s3/program_manager_runtime.lf','firmware/middleware/internal_bus/publish_subscription_body.inc','firmware/middleware/internal_bus/include/internal_bus.h','firmware/platform/latency_light.inc','firmware/app/interpreter/turn_loop.inc','firmware/app/interpreter/svc_bus.c','firmware/middleware/meter/continuous.c','firmware/app/program_manager/swap.c','firmware/middleware/safety_supervisor/safety_supervisor.c','firmware/app/entry/contexts.c','firmware/app/interpreter/debug.c','firmware/app/interpreter/include/interpreter.h','firmware/app/interpreter/interpreter_private.h','firmware/middleware/device_registry/commands.c','firmware/middleware/runtime_services/runtime_services.c','firmware/lib/common/include/sbb_types.h','firmware/middleware/runtime_services/include/runtime_services.h','firmware/middleware/runtime_services/CMakeLists.txt','firmware/app/interpreter/CMakeLists.txt','firmware/app/scheduler/include/scheduler.h','firmware/app/debug_control/debug_control.c','firmware/app/program_manager/reconfigure.c','firmware/middleware/internal_bus/publish_subscriptions.inc','firmware/cmake/firmware_optimization.cmake','firmware/platform/esp32s3/CMakeLists.txt','firmware/CMakeLists.txt','firmware/app/program_manager/manual_rows.c','firmware/app/program_manager/reconfigure.c','firmware/middleware/flow_channel/tx.c','firmware/middleware/flow_channel/include/flow_channel.h','firmware/platform/deadline_trace.inc','firmware/platform/esp32s3/hal_platform_services_esp32s3.c','firmware/platform/esp32s3/hal_deadline_esp32s3.c','firmware/hal/platform_services/include/hal_platform_services.h']));files=list(dict.fromkeys(files+json.loads((w/'style-cleanup-2026-12-27/manifest.json').read_text())['files']+['firmware/tools/format_firmware.py','firmware/tools/code_style_audit.py']))
files += ['firmware/app/program_manager/pending_body.inc','firmware/platform/esp32s3/runtime_prefix_heartbeat.lf']
files += ['firmware/platform/esp32s3/row_empty_prefix.lf','firmware/middleware/safety_supervisor/include/safety_supervisor.h']
files += ['firmware/middleware/meter/recorder.c','firmware/tools/readable_layout.py', 'firmware/platform/esp32s3/deadline_early_handoff.lf']
files += ['firmware/platform/esp32s3/round_accounting.lf']
files += ['firmware/middleware/internal_bus/CMakeLists.txt']
d['source_files']={x:hashlib.sha256((f.parent/x).read_bytes()).hexdigest() for x in files}
for x in files:
 p=r/'source-overlay'/x;p.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(f.parent/x,p)
def save():(r/'candidate-build.json').write_text(json.dumps(d,indent=2)+'\n')
def run(n,args,export=False):
 actual=['/bin/zsh','-lc','set -e\n. /Users/andreapiccini/esp/esp-idf/export.sh > /tmp/sbb-radio-fairness-env.log\nexec '+shlex.join(args)] if export else args;t=time.monotonic()
 with (r/(n+'.log')).open('w') as stream:p=subprocess.run(actual,cwd=f,env=dict(os.environ,IDF_COMPONENT_MANAGER='0'),stdout=stream,stderr=subprocess.STDOUT)
 d['steps'].append({'step':n,'args':args,'exit':p.returncode,'seconds':time.monotonic()-t});save();print(n,p.returncode,flush=True);assert p.returncode==0,n
try:
 shutil.copy2(ref/'sdkconfig',b/'sdkconfig')
 args=['cmake','--preset','timer-bus-empty-wake-candidate','-B',str(b),'-DSDKCONFIG='+str(b/'sdkconfig'),'-DPython3_EXECUTABLE='+sdk,'-DCMAKE_EXPORT_COMPILE_COMMANDS=ON','-DSBB_EXPERIMENT_VM_CODE_FAST_TAIL=ON','-DSBB_EXPERIMENT_RUNTIME_PREFIX_IRAM=ON','-DSBB_EXPERIMENT_COMMAND_DRAIN_COLD_SPLIT=ON','-DSBB_EXPERIMENT_RUNTIME_PREFIX_WAIT_IRAM=ON','-DSBB_EXPERIMENT_PREFIX_HEARTBEAT_COLD_SPLIT=ON','-DSBB_DIAG_DEADLINE_ACK_HISTOGRAM=OFF','-DSBB_EXPERIMENT_EARLY_WAKE_HANDOFF=ON','-DSBB_EXPERIMENT_WATCH_ROUND_ACTIVE_MASK=ON','-DSBB_EXPERIMENT_SAFETY_RECHECK_ATOMIC=ON','-DSBB_EXPERIMENT_R2_RECOVERY_EMPTY_HINT=ON','-DSBB_EXPERIMENT_ROUND_ACCOUNTING_IRAM=ON','-DSBB_EXPERIMENT_BUS_EMPTY_DELIVERY_TAIL=ON','-DSBB_DIAG_NATIVE_TIMER_PHASE=OFF','-DSBB_DIAG_TIMER_PAIRED_STAGES=OFF','-DSBB_EXPERIMENT_DEADLINE_LEAD192_DIAGNOSTIC=OFF','-DSBB_DIAG_CORE1_TICK_PHASE=OFF'];run('configure',args,True);run('build',['cmake','--build',str(b),'-j6'],True)
 for name in ['backbone.bin','backbone.elf','sdkconfig','compile_commands.json','CMakeCache.txt','project_description.json','backbone.map']:shutil.copy2(b/name,snap/name)
 run('image',[sdk,'-m','esptool','--chip','esp32s3','image_info','--version','2',str(snap/'backbone.bin')]);assert '(invalid)' not in (r/'image.log').read_text()
 def cfg(p):
  out={}
  for line in (p/'sdkconfig').read_text().splitlines():
   if line.startswith('CONFIG_'):k,v=line.split('=',1);out[k]=v
   elif line.startswith('# CONFIG_') and line.endswith(' is not set'):out[line[2:-11]]='n'
  return out
 a,z=cfg(ref),cfg(snap);delta={k:[a.get(k),z.get(k)] for k in a.keys()|z.keys() if a.get(k)!=z.get(k)};d['sdkconfig_delta']=dict(delta);save();assert delta=={},delta
 flags=lambda p:set(x for c in json.loads((p/'compile_commands.json').read_text()) for x in re.findall(r'-DSBB_[A-Z0-9_]+(?:=[^ ]+)?',c['command']))
 a,z=flags(ref),flags(snap);assert z-a=={'-DSBB_EXPERIMENT_BUS_EMPTY_DELIVERY_TAIL=1'} and not a-z,(z-a,a-z);d['macro_delta']=sorted(z-a);assert not any('SBB_RADIO_DEV' in x for x in z)
 sections=lambda p:{x.split()[0]:int(x.split()[1]) for x in subprocess.check_output([xt+'size','-A',str(p/'backbone.elf')],text=True).splitlines() if x.startswith('.') and len(x.split())==3};a,z=sections(ref),sections(snap);static=sum(z.get(k,0)-a.get(k,0) for k in ['.dram0.data','.dram0.bss','.noinit','.rtc.data','.rtc.bss']);iram=sum(v-a.get(k,0) for k,v in z.items() if k.startswith('.iram'));assert static==0 and -512<=iram<=1024,(static,iram)
 nm=subprocess.check_output([xt+'nm','-S',str(snap/'backbone.elf')],text=True);assert 'esp_hmac_calculate' in nm
 wanted=set(re.findall(r':([A-Za-z0-9_]+) \(noflash_text\)',(f/'platform/esp32s3/r2_wake_cluster_extended.lf').read_text()+(f/'platform/esp32s3/program_manager_runtime.lf').read_text()+(f/'platform/esp32s3/runtime_prefix.lf').read_text()+(f/'platform/esp32s3/runtime_prefix_wait.lf').read_text()+(f/'platform/esp32s3/runtime_prefix_heartbeat.lf').read_text()+(f/'platform/esp32s3/deadline_early_handoff.lf').read_text()+(f/'platform/esp32s3/row_empty_prefix.lf').read_text()+(f/'platform/esp32s3/round_accounting.lf').read_text()));assert len(wanted)==31
 rows=[]
 for line in nm.splitlines():
  x=line.split()
  if len(x)==4 and x[3] in wanted:
   assert 0x40370000<=int(x[0],16)<0x403e0000;rows.append({'name':x[3],'address':x[0],'bytes':int(x[1],16)})
 assert len(rows)==31 and sum(x['bytes'] for x in rows)<=8192;d['placement']={'completed':True,'exact_symbols':rows,'total_r2_iram_bytes':sum(x['bytes'] for x in rows),'static_delta_bytes':static,'iram_delta_bytes':iram};d['protected_hmac_linked']=True
 image=snap/'backbone.bin';assert image.stat().st_size<=1572864;d['image']={'bytes':image.stat().st_size,'sha256':hashlib.sha256(image.read_bytes()).hexdigest(),'flow_version':'1.0.0'};assert all(hashlib.sha256((f.parent/x).read_bytes()).hexdigest()==h for x,h in d['source_files'].items());d['completed']=True;save();(r/'rapid-preflash.json').write_text(json.dumps({'completed':True,'scope':d['scope'],'elf_sha256':hashlib.sha256((snap/'backbone.elf').read_bytes()).hexdigest(),'placement':d['placement'],'protected_hmac_linked':True},indent=2)+'\n');print(d['image'],flush=True)
except BaseException as e:d['error']=repr(e);save();raise
