import json,subprocess,shlex,os,hashlib,shutil,re,time
from pathlib import Path
r=Path(__file__).resolve().parent;w=r.parent;f=w/'cpu-diagnostic-counters/firmware';b=w/'cpu-pass2-compiler-performance-2026-12-20/sdk-work';ref=w/'v1-power-pair-job-2026-12-23/sdk-board';snap=r/'sdk-board';snap.mkdir(exist_ok=True)
sdk='/Users/andreapiccini/.espressif/python_env/idf5.5_py3.15_env/bin/python';xt='/Users/andreapiccini/.espressif/tools/xtensa-esp-elf/esp-14.2.0_20260121/xtensa-esp-elf/bin/xtensa-esp32s3-elf-'
d={'completed':False,'scope':'Approved DEC-LED-OTA-CACHE-SAFE: next progress pixel pulses; SDK cache-safe TX and complete project Pulse TX ISR chain, same capacities/tasks/limits; maximum4KiB combined static+IRAM and2KiB extra internal heap','source_commit':subprocess.check_output(['git','rev-parse','HEAD'],cwd=f,text=True).strip(),'steps':[]}
changed=subprocess.check_output(['git','ls-files','-m','-o','--exclude-standard'],cwd=f.parent,text=True).splitlines();files=[x for x in changed if x.startswith('firmware/') and not x.startswith(('firmware/tools/evidence/','firmware/docs/')) and (Path(x).suffix in ('.c','.h','.inc','.cmake','.lf') or Path(x).name=='CMakeLists.txt')];d['source_files']={x:hashlib.sha256((f.parent/x).read_bytes()).hexdigest() for x in files}
for x in files:
 p=r/'source-overlay'/x;p.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(f.parent/x,p)
def save():(r/'candidate-build.json').write_text(json.dumps(d,indent=2)+'\n')
def run(n,args,export=False):
 actual=['/bin/zsh','-lc','set -e\n. /Users/andreapiccini/esp/esp-idf/export.sh > /tmp/sbb-radio-fairness-env.log\nexec '+shlex.join(args)] if export else args;t=time.monotonic()
 with (r/(n+'.log')).open('w') as stream:p=subprocess.run(actual,cwd=f,env=dict(os.environ,IDF_COMPONENT_MANAGER='0'),stdout=stream,stderr=subprocess.STDOUT)
 d['steps'].append({'step':n,'args':args,'exit':p.returncode,'seconds':time.monotonic()-t});save();print(n,p.returncode,flush=True);assert p.returncode==0,n
try:
 shutil.copy2(ref/'sdkconfig',b/'sdkconfig');text=(b/'sdkconfig').read_text();assert '# CONFIG_RMT_TX_ISR_CACHE_SAFE is not set' in text;text=text.replace('# CONFIG_RMT_TX_ISR_CACHE_SAFE is not set','CONFIG_RMT_TX_ISR_CACHE_SAFE=y');(b/'sdkconfig').write_text(text);prior=json.loads((ref.parent/'candidate-build.json').read_text());args=list(next(x['args'] for x in prior['steps'] if x['step']=='configure'));args.append('-DSBB_EXPERIMENT_LED_OTA_CACHE_SAFE=ON');run('configure',args,True);run('build',['cmake','--build',str(b),'-j6'],True)
 for name in ['backbone.bin','backbone.elf','sdkconfig','compile_commands.json','CMakeCache.txt','project_description.json','backbone.map']:shutil.copy2(b/name,snap/name)
 run('image',[sdk,'-m','esptool','--chip','esp32s3','image_info','--version','2',str(snap/'backbone.bin')]);assert '(invalid)' not in (r/'image.log').read_text()
 def cfg(p):
  out={}
  for line in (p/'sdkconfig').read_text().splitlines():
   if line.startswith('CONFIG_'):k,v=line.split('=',1);out[k]=v
   elif line.startswith('# CONFIG_') and line.endswith(' is not set'):out[line[2:-11]]='n'
  return out
 a,z=cfg(ref),cfg(snap);delta={k:(a.get(k),z.get(k)) for k in a.keys()|z.keys() if a.get(k)!=z.get(k)};assert set(delta)<={'CONFIG_RMT_TX_ISR_CACHE_SAFE','CONFIG_RMT_TX_ISR_HANDLER_IN_IRAM','CONFIG_RMT_ENCODER_FUNC_IN_IRAM','CONFIG_RMT_OBJ_CACHE_SAFE'},delta;assert z['CONFIG_RMT_TX_ISR_CACHE_SAFE']=='y';d['sdkconfig_delta']=delta
 flags=lambda p:set(x for c in json.loads((p/'compile_commands.json').read_text()) for x in re.findall(r'-DSBB_[A-Z0-9_]+(?:=[^ ]+)?',c['command']))
 a,z=flags(ref),flags(snap);assert z-a=={'-DSBB_EXPERIMENT_LED_OTA_CACHE_SAFE=1'} and not a-z,(z-a,a-z);d['macro_delta']=sorted(z-a);assert not any('SBB_RADIO_DEV' in x for x in z)
 sections=lambda p:{x.split()[0]:int(x.split()[1]) for x in subprocess.check_output([xt+'size','-A',str(p/'backbone.elf')],text=True).splitlines() if x.startswith('.') and len(x.split())==3};a,z=sections(ref),sections(snap);static=sum(z.get(k,0)-a.get(k,0) for k in ['.dram0.data','.dram0.bss','.noinit','.rtc.data','.rtc.bss']);iram=sum(v-a.get(k,0) for k,v in z.items() if k.startswith('.iram'));assert 0<=static+iram<=4096,(static,iram)
 nm=subprocess.check_output([xt+'nm','-S',str(snap/'backbone.elf')],text=True);assert 'esp_hmac_calculate' in nm
 wanted=set(re.findall(r':([A-Za-z0-9_]+) \(noflash_text\)',(f/'platform/esp32s3/r2_wake_cluster_extended.lf').read_text()));assert len(wanted)==22
 rows=[]
 for line in nm.splitlines():
  x=line.split()
  if len(x)==4 and x[3] in wanted:
   assert 0x40370000<=int(x[0],16)<0x403e0000;rows.append({'name':x[3],'address':x[0],'bytes':int(x[1],16)})
 assert len(rows)==22 and sum(x['bytes'] for x in rows)<=8192;d['placement']={'completed':True,'exact_symbols':rows,'total_r2_iram_bytes':sum(x['bytes'] for x in rows),'static_delta_bytes':static,'iram_delta_bytes':iram};d['protected_hmac_linked']=True
 image=snap/'backbone.bin';assert image.stat().st_size<=1572864;d['image']={'bytes':image.stat().st_size,'sha256':hashlib.sha256(image.read_bytes()).hexdigest(),'flow_version':'1.0.0'};assert all(hashlib.sha256((f.parent/x).read_bytes()).hexdigest()==h for x,h in d['source_files'].items());d['completed']=True;save();(r/'rapid-preflash.json').write_text(json.dumps({'completed':True,'scope':d['scope'],'elf_sha256':hashlib.sha256((snap/'backbone.elf').read_bytes()).hexdigest(),'placement':d['placement'],'protected_hmac_linked':True},indent=2)+'\n');print(d['image'],flush=True)
except BaseException as e:d['error']=repr(e);save();raise
