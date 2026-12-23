import json,subprocess,shlex,os,hashlib,shutil,re,time
from pathlib import Path
r=Path(__file__).resolve().parent;w=r.parent;f=w/'cpu-diagnostic-counters/firmware';b=w/'cpu-pass2-compiler-performance-2026-12-20/sdk-work';snap=r/'sdk-board';snap.mkdir(exist_ok=True);ref=w/'v1-r2-vport-comm-hint-2026-12-22/sdk-board';sdk='/Users/andreapiccini/.espressif/python_env/idf5.5_py3.15_env/bin/python';xt='/Users/andreapiccini/.espressif/tools/xtensa-esp-elf/esp-14.2.0_20260121/xtensa-esp-elf/bin/xtensa-esp32s3-elf-'
d={'completed':False,'scope':'Rapid physical experiment: e10 Q16 plus functional Registry worker Core1 priority1 and sole VM priority2, notification handoff; observer/hints OFF; not full service separation','steps':[],'source_commit':subprocess.check_output(['git','rev-parse','HEAD'],cwd=f,text=True).strip()}
changed=subprocess.check_output(['git','ls-files','-m','-o','--exclude-standard'],cwd=f.parent,text=True).splitlines();files=[x for x in changed if x.startswith('firmware/') and not x.startswith(('firmware/tools/evidence/','firmware/docs/')) and (Path(x).suffix in ('.c','.h','.inc','.cmake','.lf') or Path(x).name=='CMakeLists.txt')];d['source_files']={x:hashlib.sha256((f.parent/x).read_bytes()).hexdigest() for x in files}

for x in files:
 target=r/'source-overlay'/x;target.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(f.parent/x,target)
def save():(r/'candidate-build.json').write_text(json.dumps(d,indent=2)+'\n')
def run(n,args,export=False):
 actual=['/bin/zsh','-lc','set -e\n. /Users/andreapiccini/esp/esp-idf/export.sh > /tmp/causal-fast-env.log\nexec '+shlex.join(args)] if export else args;t=time.monotonic()
 with (r/(n+'.log')).open('w') as log:p=subprocess.run(actual,cwd=f,env=dict(os.environ,IDF_COMPONENT_MANAGER='0'),stdout=log,stderr=subprocess.STDOUT)
 d['steps'].append({'step':n,'args':args,'exit':p.returncode,'seconds':time.monotonic()-t});save();print(n,p.returncode,flush=True);assert p.returncode==0,n
try:
 prior=json.loads((w/'v1-r2-causal-ready-breakdown-2026-12-22/candidate-build.json').read_text());args=next(x['args'] for x in prior['steps'] if x['step']=='configure');args=[x.replace('SBB_EXPERIMENT_R2_REGISTRY_WORKER=OFF','SBB_EXPERIMENT_R2_REGISTRY_WORKER=ON').replace('SBB_RUNTIME_SERVICE_CORE=0','SBB_RUNTIME_SERVICE_CORE=1').replace('SBB_DIAG_R2_CAUSAL_TIMING=ON','SBB_DIAG_R2_CAUSAL_TIMING=OFF') for x in args];args.append('-DSBB_EXPERIMENT_R2_CORE1_SERVICE_PREEMPT=ON');run('configure',args,True);run('build',['cmake','--build',str(b),'-j6'],True)
 for name in ['backbone.bin','backbone.elf','sdkconfig','compile_commands.json','CMakeCache.txt','project_description.json']:shutil.copy2(b/name,snap/name)
 run('image',[sdk,'-m','esptool','--chip','esp32s3','image_info','--version','2',str(snap/'backbone.bin')]);assert '(invalid)' not in (r/'image.log').read_text()
 flags=lambda p:set(x for c in json.loads((p/'compile_commands.json').read_text()) for x in re.findall(r'-DSBB_[A-Z0-9_]+(?:=[^ ]+)?',c['command']))
 a,z=flags(ref),flags(snap);assert z-a=={'-DSBB_EXPERIMENT_R2_REGISTRY_WORKER=1','-DSBB_EXPERIMENT_R2_CORE1_SERVICE_PREEMPT=1','-DSBB_RUNTIME_SERVICE_CORE=1'} and a-z=={'-DSBB_RUNTIME_SERVICE_CORE=0'},(z-a,a-z);assert (snap/'sdkconfig').read_bytes()==(ref/'sdkconfig').read_bytes()
 sections=lambda p:{x.split()[0]:int(x.split()[1]) for x in subprocess.check_output([xt+'size','-A',str(p/'backbone.elf')],text=True).splitlines() if x.startswith('.') and len(x.split())==3};a,z=sections(ref),sections(snap);static=sum(z.get(k,0)-a.get(k,0) for k in ['.dram0.data','.dram0.bss','.noinit','.rtc.data','.rtc.bss']);iram=sum(v-a.get(k,0) for k,v in z.items() if k.startswith('.iram'));assert 0<=static<=1024 and 0<=iram<=512,(static,iram)
 image=snap/'backbone.bin';assert image.stat().st_size<=1572864;d['image']={'bytes':image.stat().st_size,'sha256':hashlib.sha256(image.read_bytes()).hexdigest(),'flow_version':'1.0.0'};assert all(hashlib.sha256((f.parent/x).read_bytes()).hexdigest()==h for x,h in d['source_files'].items());d['completed']=True;save();(r/'rapid-preflash.json').write_text(json.dumps({'completed':True,'scope':d['scope'],'static_bytes':static,'iram_delta':iram,'elf_sha256':hashlib.sha256((snap/'backbone.elf').read_bytes()).hexdigest()},indent=2)+'\n');print(d['image'])
except BaseException as e:d['error']=repr(e);save();raise
