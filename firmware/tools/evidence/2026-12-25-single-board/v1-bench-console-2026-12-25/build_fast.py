import json,subprocess,shlex,os,hashlib,shutil,re,time
from pathlib import Path
r=Path(__file__).resolve().parent;w=r.parent;f=w/'cpu-diagnostic-counters/firmware';b=w/'v1-bench-final-2026-12-25/sdk-work';ref=w/'v1-single-board-consolidated-2026-12-25/sdk-board';snap=r/'sdk-board';snap.mkdir(exist_ok=True)
sdk='/opt/espressif/python_env/idf5.5_py3.15_env/bin/python';xt='/opt/espressif/tools/xtensa-esp-elf/esp-14.2.0_20260121/xtensa-esp-elf/bin/xtensa-esp32s3-elf-'
d={'completed':False,'scope':'R20 diagnostic console unbuffered only; same SDK/protections, unconfirmed30s bench, normal R19 unchanged','source_commit':subprocess.check_output(['git','rev-parse','HEAD'],cwd=f,text=True).strip(),'steps':[]}
changed=subprocess.check_output(['git','ls-files','-m','-o','--exclude-standard'],cwd=f.parent,text=True).splitlines();files=[x for x in changed if x.startswith('firmware/') and not x.startswith(('firmware/tools/evidence/','firmware/docs/')) and (Path(x).suffix in ('.c','.h','.inc','.cmake','.lf') or Path(x).name=='CMakeLists.txt')];d['source_files']={x:hashlib.sha256((f.parent/x).read_bytes()).hexdigest() for x in files}
for x in files:
 p=r/'source-overlay'/x;p.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(f.parent/x,p)
def save():(r/'candidate-build.json').write_text(json.dumps(d,indent=2)+'\n')
def run(n,args,export=False):
 actual=['/bin/zsh','-lc','set -e\n. /opt/esp-idf/export.sh > /tmp/sbb-radio-fairness-env.log\nexec '+shlex.join(args)] if export else args;t=time.monotonic()
 with (r/(n+'.log')).open('w') as stream:p=subprocess.run(actual,cwd=f,env=dict(os.environ,IDF_COMPONENT_MANAGER='0'),stdout=stream,stderr=subprocess.STDOUT)
 d['steps'].append({'step':n,'args':args,'exit':p.returncode,'seconds':time.monotonic()-t});save();print(n,p.returncode,flush=True);assert p.returncode==0,n
try:
 args=['cmake','--preset','v1-candidate','-DSBB_BENCH=ON','-DSDKCONFIG_DEFAULTS='+str(f/'sdkconfig.v1-candidate.defaults')+';'+str(f/'sdkconfig.bench'),'-B',str(b),'-DSDKCONFIG='+str(b/'sdkconfig'),'-DPython3_EXECUTABLE='+sdk,'-DCMAKE_EXPORT_COMPILE_COMMANDS=ON'];run('configure',args,True);run('build',['cmake','--build',str(b),'-j6'],True)
 for name in ['backbone.bin','backbone.elf','sdkconfig','compile_commands.json','CMakeCache.txt','project_description.json','backbone.map']:shutil.copy2(b/name,snap/name)
 run('image',[sdk,'-m','esptool','--chip','esp32s3','image_info','--version','2',str(snap/'backbone.bin')]);assert '(invalid)' not in (r/'image.log').read_text()
 def cfg(p):
  out={}
  for line in (p/'sdkconfig').read_text().splitlines():
   if line.startswith('CONFIG_'):k,v=line.split('=',1);out[k]=v
   elif line.startswith('# CONFIG_') and line.endswith(' is not set'):out[line[2:-11]]='n'
  return out
 a,z=cfg(ref),cfg(snap);delta={k:(a.get(k),z.get(k)) for k in a.keys()|z.keys() if a.get(k)!=z.get(k)};assert delta and all(k.startswith(('CONFIG_ESP_CONSOLE_','CONFIG_CONSOLE_')) or (k=='CONFIG_APPTRACE_DEST_UART0' and z.get(k)=='n') for k in delta),delta;d['sdkconfig_delta']=delta
 flags=lambda p:set(x for c in json.loads((p/'compile_commands.json').read_text()) for x in re.findall(r'-DSBB_[A-Z0-9_]+(?:=[^ ]+)?',c['command']))
 a,z=flags(ref),flags(snap);assert z-a=={'-DSBB_BENCH=1'} and not a-z,(z-a,a-z);d['macro_delta']=sorted(z-a);assert not any('SBB_RADIO_DEV' in x for x in z)
 d['placement']={'scope':'Existing diagnostic entrypoint does not link ordinary runtime; no ordinary CPU/RAM inference'}
 image=snap/'backbone.bin';assert image.stat().st_size<=1572864;d['image']={'bytes':image.stat().st_size,'sha256':hashlib.sha256(image.read_bytes()).hexdigest(),'flow_version':'1.0.0'};assert all(hashlib.sha256((f.parent/x).read_bytes()).hexdigest()==h for x,h in d['source_files'].items());d['completed']=True;save();(r/'rapid-preflash.json').write_text(json.dumps({'completed':True,'scope':d['scope'],'elf_sha256':hashlib.sha256((snap/'backbone.elf').read_bytes()).hexdigest(),'placement':d['placement'],'radio_auth_scope':'Not applicable to console bench; normal R19 protected path verified separately'},indent=2)+'\n');print(d['image'],flush=True)
except BaseException as e:d['error']=repr(e);save();raise
