import json,subprocess,shlex,os,hashlib,shutil,re,time
from pathlib import Path
r=Path(__file__).resolve().parent;w=r.parent;f=w/'cpu-diagnostic-counters/firmware';b=w/'cpu-pass2-compiler-performance-2026-12-20/sdk-work';snap=r/'sdk-board';snap.mkdir(exist_ok=True);ref=w/'v1-r2-vport-comm-hint-2026-12-22/sdk-board';sdk='/Users/andreapiccini/.espressif/python_env/idf5.5_py3.15_env/bin/python';xt='/Users/andreapiccini/.espressif/tools/xtensa-esp-elf/esp-14.2.0_20260121/xtensa-esp-elf/bin/xtensa-esp32s3-elf-'
d={'completed':False,'scope':'Rapid physical60s: e10 Q16 plus user-approved extended22-symbol IRAM cluster, total R2<=8KiB only; no C semantic/task/priority/config change; observer/worker/hints OFF','steps':[],'source_commit':subprocess.check_output(['git','rev-parse','HEAD'],cwd=f,text=True).strip()}
changed=subprocess.check_output(['git','ls-files','-m','-o','--exclude-standard'],cwd=f.parent,text=True).splitlines();files=[x for x in changed if x.startswith('firmware/') and not x.startswith(('firmware/tools/evidence/','firmware/docs/')) and (Path(x).suffix in ('.c','.h','.inc','.cmake','.lf') or Path(x).name=='CMakeLists.txt')];d['source_files']={x:hashlib.sha256((f.parent/x).read_bytes()).hexdigest() for x in files}

for x in files:
 target=r/'source-overlay'/x;target.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(f.parent/x,target)
def save():(r/'candidate-build.json').write_text(json.dumps(d,indent=2)+'\n')
def run(n,args,export=False):
 actual=['/bin/zsh','-lc','set -e\n. /Users/andreapiccini/esp/esp-idf/export.sh > /tmp/causal-fast-env.log\nexec '+shlex.join(args)] if export else args;t=time.monotonic()
 with (r/(n+'.log')).open('w') as log:p=subprocess.run(actual,cwd=f,env=dict(os.environ,IDF_COMPONENT_MANAGER='0'),stdout=log,stderr=subprocess.STDOUT)
 d['steps'].append({'step':n,'args':args,'exit':p.returncode,'seconds':time.monotonic()-t});save();print(n,p.returncode,flush=True);assert p.returncode==0,n
try:
 prior=json.loads((w/'v1-r2-causal-ready-breakdown-2026-12-22/candidate-build.json').read_text());args=next(x['args'] for x in prior['steps'] if x['step']=='configure');args=[x.replace('SBB_DIAG_R2_CAUSAL_TIMING=ON','SBB_DIAG_R2_CAUSAL_TIMING=OFF') for x in args];args.extend(['-DSBB_EXPERIMENT_R2_CORE1_SERVICE_PREEMPT=OFF','-DSBB_EXPERIMENT_R2_WAKE_CLUSTER_IRAM=ON','-DSBB_EXPERIMENT_R2_WAKE_CLUSTER_EXTENDED_IRAM=ON']);run('configure',args,True);run('build',['cmake','--build',str(b),'-j6'],True)
 for name in ['backbone.bin','backbone.elf','sdkconfig','compile_commands.json','CMakeCache.txt','project_description.json']:shutil.copy2(b/name,snap/name)
 run('image',[sdk,'-m','esptool','--chip','esp32s3','image_info','--version','2',str(snap/'backbone.bin')]);assert '(invalid)' not in (r/'image.log').read_text()
 flags=lambda p:set(x for c in json.loads((p/'compile_commands.json').read_text()) for x in re.findall(r'-DSBB_[A-Z0-9_]+(?:=[^ ]+)?',c['command']))
 a,z=flags(ref),flags(snap);assert z==a,(z-a,a-z);assert (snap/'sdkconfig').read_bytes()==(ref/'sdkconfig').read_bytes()
 sections=lambda p:{x.split()[0]:int(x.split()[1]) for x in subprocess.check_output([xt+'size','-A',str(p/'backbone.elf')],text=True).splitlines() if x.startswith('.') and len(x.split())==3};a,z=sections(ref),sections(snap);static=sum(z.get(k,0)-a.get(k,0) for k in ['.dram0.data','.dram0.bss','.noinit','.rtc.data','.rtc.bss']);iram=sum(v-a.get(k,0) for k,v in z.items() if k.startswith('.iram'));assert 0<=static<=1024 and 0<iram<=6912,(static,iram)

 def symbols(p):
  rows=[]
  for line in subprocess.check_output([xt+'nm','-S',str(p/'backbone.elf')],text=True).splitlines():
   x=line.split()
   if len(x)==4 and x[2].lower()=='t':
    addr=int(x[0],16);rows.append({'name':x[3],'address':x[0],'bytes':int(x[1],16),'region':'IRAM' if 0x40370000<=addr<0x403e0000 else 'FLASH' if 0x42000000<=addr<0x44000000 else 'OTHER'})
  return rows
 aa,zz=symbols(ref),symbols(snap)
 wanted=set(re.findall(r':([A-Za-z0-9_]+) \(noflash_text\)',(f/'platform/esp32s3/r2_wake_cluster_extended.lf').read_text()))
 assert len(wanted)==22,wanted
 for name in wanted:
  old=[x for x in aa if x['name']==name];new=[x for x in zz if x['name']==name]
  assert len(old)==len(new)==1 and old[0]['region']=='FLASH' and new[0]['region']=='IRAM',(name,old,new)
 from collections import Counter
 old=Counter(x['name'] for x in aa if x['region']=='IRAM');new=Counter(x['name'] for x in zz if x['region']=='IRAM')
 assert new-old==Counter(wanted) and not old-new,(new-old,old-new)
 d['placement']={'completed':True,'exact_symbols':[x for x in zz if x['name'] in wanted],'new_iram_functions':dict(new-old),'extra_iram_bytes':iram,'total_r2_iram_bytes':1280+iram,'static_delta_bytes':static,'dram_alias_delta':z.get('.dram0.dummy',0)-a.get('.dram0.dummy',0)}
 shutil.copy2(b/'backbone.map',snap/'backbone.map')
 image=snap/'backbone.bin';assert image.stat().st_size<=1572864;d['image']={'bytes':image.stat().st_size,'sha256':hashlib.sha256(image.read_bytes()).hexdigest(),'flow_version':'1.0.0'};assert all(hashlib.sha256((f.parent/x).read_bytes()).hexdigest()==h for x,h in d['source_files'].items());d['completed']=True;save();(r/'rapid-preflash.json').write_text(json.dumps({'completed':True,'scope':d['scope'],'static_bytes':static,'iram_delta':iram,'placement':d['placement'],'elf_sha256':hashlib.sha256((snap/'backbone.elf').read_bytes()).hexdigest()},indent=2)+'\n');print(d['image'])
except BaseException as e:d['error']=repr(e);save();raise
