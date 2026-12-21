import json,subprocess,shlex,hashlib,time,os,shutil
from pathlib import Path
w=Path(__file__).resolve().parent.parent;src=w/'cpu-diagnostic-counters/firmware';r=w/'v1-r2-publish-cost-2026-12-21';b=w/'cpu-pass2-compiler-performance-2026-12-20/sdk-work';snap=r/'sdk-board';snap.mkdir(exist_ok=True);main=w/'v1-readiness-2026-12-20';sdk='/Users/andreapiccini/.espressif/python_env/idf5.5_py3.15_env/bin/python';py='/Users/andreapiccini/Documents/Codex/2026-12-12/new-chat/work/venv/bin/python';xt='/Users/andreapiccini/.espressif/tools/xtensa-esp-elf/esp-14.2.0_20260121/xtensa-esp-elf/bin/xtensa-esp32s3-elf-';d={'completed':False,'scope':'Approved publish-cost diagnostic on unchanged R2, worker core0 comparison, direct wake,16-instruction fragments, trace compiled; physical/resource gates pending, not adopted','steps':[],'source_commit':subprocess.check_output(['git','rev-parse','HEAD'],cwd=src,text=True).strip()}
# Freeze all changed/new project source inputs against the recorded base commit.
changed=subprocess.check_output(['git','ls-files','-m','-o','--exclude-standard'],cwd=src.parent,text=True).splitlines()
source_files=[x for x in changed if x.startswith('firmware/') and (Path(x).suffix in ('.c','.h','.inc','.cmake') or Path(x).name=='CMakeLists.txt')]
source_hashes={x:hashlib.sha256((src.parent/x).read_bytes()).hexdigest() for x in source_files}
d['source_files']=source_hashes;d['r2']={'service_core':0,'fragment_instructions':16,'direct_wake':True,'worker_stack_bytes':4096,'migration':'telemetry preparation only; other Runtime services retain their owners'}
def save():(r/'candidate-build.json').write_text(json.dumps(d,indent=2)+'\n')
def run(n,a,export=False):
 actual=['/bin/zsh','-lc','set -e\n. /Users/andreapiccini/esp/esp-idf/export.sh > /tmp/timing-reference-env.log\nexec '+shlex.join(a)] if export else a
 with (r/(n+'.log')).open('w') as f:p=subprocess.run(actual,cwd=src,stdout=f,stderr=subprocess.STDOUT,env=dict(os.environ,IDF_COMPONENT_MANAGER='0'))
 d['steps'].append({'step':n,'args':list(map(str,a)),'exit':p.returncode});save();print(n,p.returncode,flush=True);assert p.returncode==0,n
try:
 baseline=r/'baseline-board';baseline.mkdir(exist_ok=True)
 run('baseline-configure',['cmake','-S',str(src),'-B',str(b),'-DSBB_EXPERIMENT_RUNTIME_R2=ON','-DSBB_EXPERIMENT_R2_DEADLINE_CONTINUATION=OFF','-DSBB_DIAG_R2_PUBLISH_COST_TRACE=ON','-DSBB_RUNTIME_SERVICE_CORE=0','-DSBB_RUNTIME_FRAGMENT_INSTRUCTIONS=16','-DSBB_EXPERIMENT_DEADLINE_BURST_BUDGET=OFF','-DSBB_DEADLINE_URGENT_INSTRUCTIONS=64','-DSBB_EXPERIMENT_ROW_ADMISSION_SNAPSHOT=ON','-DSBB_EXPERIMENT_HEALTH_STOP_ATOMIC=ON','-DSBB_DIAG_DEADLINE_TRACE=ON','-DSBB_DIAG_R2_SYSCALL_CONTEXT_TRACE=ON','-DSBB_DIAG_R2_CRITICAL_WINDOW_TRACE=ON','-DSBB_EXPERIMENT_DEADLINE_TIMER=ON','-DSBB_FIRMWARE_OPTIMIZATION=sdk-default'],True)
 for n in ('sdkconfig','CMakeCache.txt','compile_commands.json','project_elf_src_esp32s3.c','project_description.json'):shutil.copy2(b/n,baseline/n)
 shutil.copytree(b/'toolchain',baseline/'toolchain',dirs_exist_ok=True)
 for n in ('CMakeCache.txt','compile_commands.json','project_description.json'):
  q=baseline/n;q.write_text(q.read_text().replace(str(b),str(baseline)))
 run('configure',['cmake','-S',str(src),'-B',str(b),'-DSBB_EXPERIMENT_RUNTIME_R2=ON','-DSBB_EXPERIMENT_R2_DEADLINE_CONTINUATION=OFF','-DSBB_DIAG_R2_PUBLISH_COST_TRACE=ON','-DSBB_RUNTIME_SERVICE_CORE=0','-DSBB_RUNTIME_FRAGMENT_INSTRUCTIONS=16','-DSBB_EXPERIMENT_DEADLINE_BURST_BUDGET=OFF','-DSBB_DEADLINE_URGENT_INSTRUCTIONS=64','-DSBB_EXPERIMENT_ROW_ADMISSION_SNAPSHOT=ON','-DSBB_EXPERIMENT_HEALTH_STOP_ATOMIC=ON','-DSBB_DIAG_DEADLINE_TRACE=ON','-DSBB_DIAG_R2_SYSCALL_CONTEXT_TRACE=ON','-DSBB_DIAG_R2_CRITICAL_WINDOW_TRACE=ON','-DSBB_EXPERIMENT_DEADLINE_TIMER=ON','-DSBB_FIRMWARE_OPTIMIZATION=performance'],True)
 run('build-final',['cmake','--build',str(b),'-j4'],True)
 for n in ('backbone.bin','backbone.elf','sdkconfig','compile_commands.json','CMakeCache.txt','project_description.json','sbb-compiler-profile.json'):shutil.copy2(b/n,snap/n)
 run('compiler-audit',[sdk,'tools/check_compiler_profile.py',str(b),'--baseline',str(baseline),'--require-elf','--nm',xt+'nm','--output',str(r/'compiler-audit.json')])
 for tool in ('check_alert_iram.py','check_sampler_iram.py'):run(tool,[sdk,'tools/'+tool,str(b/'backbone.elf'),'--nm',xt+'nm','--objdump',xt+'objdump'])
 run('image',[sdk,'-m','esptool','--chip','esp32s3','image_info','--version','2',str(b/'backbone.bin')]);text=(r/'image.log').read_text();assert 'Checksum:' in text and 'Validation hash:' in text and '(invalid)' not in text
 image=snap/'backbone.bin';assert image.stat().st_size<=1572864;d['image']={'bytes':image.stat().st_size,'sha256':hashlib.sha256(image.read_bytes()).hexdigest(),'flow_version':'1.0.0'};assert all(hashlib.sha256((src.parent/x).read_bytes()).hexdigest()==v for x,v in source_hashes.items()),'Source changed during build';d['completed']=True;save();(r/'comm-audit.json').write_text(json.dumps({'completed':True,'scope':d['scope'],'sdk_config_unchanged':True,'other_diagnostic_flags_off':True,'deadline_trace_on':True,'deadline_experiment_on':True,'image':d['image']},indent=2)+'\n')
 print(d['image'],flush=True)
except BaseException as e:d['error']=repr(e);save();raise
