import json,subprocess,shlex,os,hashlib,shutil,re,time
from pathlib import Path
r=Path(__file__).resolve().parent;w=r.parent;f=w/'cpu-diagnostic-counters/firmware';b=w/'cpu-pass2-compiler-performance-2026-12-20/sdk-work';snap=r/'sdk-board';snap.mkdir(exist_ok=True);ref=w/'v1-r2-vport-comm-hint-2026-12-22/sdk-board';sdk='/Users/andreapiccini/.espressif/python_env/idf5.5_py3.15_env/bin/python';xt='/Users/andreapiccini/.espressif/tools/xtensa-esp-elf/esp-14.2.0_20260121/xtensa-esp-elf/bin/xtensa-esp32s3-elf-'
d={'completed':False,'scope':'Radio SDK PSRAM-first experiment, same frozen7adc protected source/flags, sdkconfig MALLOC_ALWAYSINTERNAL16384to0 and WiFi SDK IRAM/RX_IRAM speed placementOFF, plus NimBLE host allocator EXTERNAL and private temporary radio start observer; DMA/internal explicit, protectedHMAC and buffer model unchanged. Baseline: f0 wake IRAM profile plus full Registry token bitmap in startup-owned PSRAM plus compact recorder, existing22-symbol IRAM and32us early wake plus channel-owned RMT buffers plus bounded Power retry, idle notification True, CPU observer False with true-deadline settle; no task/priority/config change','steps':[],'source_commit':subprocess.check_output(['git','rev-parse','HEAD'],cwd=f,text=True).strip()}
changed=subprocess.check_output(['git','ls-files','-m','-o','--exclude-standard'],cwd=f.parent,text=True).splitlines();files=[x for x in changed if x.startswith('firmware/') and not x.startswith(('firmware/tools/evidence/','firmware/docs/')) and (Path(x).suffix in ('.c','.h','.inc','.cmake','.lf') or Path(x).name=='CMakeLists.txt')];d['source_files']={x:hashlib.sha256((f.parent/x).read_bytes()).hexdigest() for x in files}

for x in files:
 target=r/'source-overlay'/x;target.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(f.parent/x,target)
def save():(r/'candidate-build.json').write_text(json.dumps(d,indent=2)+'\n')
def run(n,args,export=False):
 actual=['/bin/zsh','-lc','set -e\n. /Users/andreapiccini/esp/esp-idf/export.sh > /tmp/causal-fast-env.log\nexec '+shlex.join(args)] if export else args;t=time.monotonic()
 with (r/(n+'.log')).open('w') as log:p=subprocess.run(actual,cwd=f,env=dict(os.environ,IDF_COMPONENT_MANAGER='0'),stdout=log,stderr=subprocess.STDOUT)
 d['steps'].append({'step':n,'args':args,'exit':p.returncode,'seconds':time.monotonic()-t});save();print(n,p.returncode,flush=True);assert p.returncode==0,n
try:
 shutil.copy2(w/'v1-pulse-idle-final-2026-12-22/sdk-board/sdkconfig',b/'sdkconfig');prior=json.loads((w/'v1-pulse-idle-final-2026-12-22/candidate-build.json').read_text());args=list(next(x['args'] for x in prior['steps'] if x['step']=='configure'));args.extend(['-DSBB_DIAG_RADIO_START_REASON=ON','-DSBB_EXPERIMENT_RECORDER_INDEX_STORAGE=ON','-DSBB_EXPERIMENT_COMPACT_BOOKKEEPING=ON','-DSBB_EXPERIMENT_SAMPLER_FIFO_PSRAM=ON','-DSBB_EXPERIMENT_REGISTRY_TABLES_PSRAM=ON','-DSBB_EXPERIMENT_DISCOVERY_TABLES_PSRAM=ON','-DSBB_EXPERIMENT_RECORDER_NIBBLE_STORAGE=ON','-DSBB_EXPERIMENT_FLOW_FRAMES_PSRAM=ON']);run('configure-baseline',args,True)
 config=b/'sdkconfig';text=config.read_text();assert 'CONFIG_SPIRAM_MALLOC_ALWAYSINTERNAL=16384' in text;config.write_text(text.replace('CONFIG_SPIRAM_MALLOC_ALWAYSINTERNAL=16384','CONFIG_SPIRAM_MALLOC_ALWAYSINTERNAL=0').replace('CONFIG_ESP_WIFI_IRAM_OPT=y','# CONFIG_ESP_WIFI_IRAM_OPT is not set').replace('CONFIG_ESP_WIFI_RX_IRAM_OPT=y','# CONFIG_ESP_WIFI_RX_IRAM_OPT is not set').replace('CONFIG_ESP32_WIFI_IRAM_OPT=y','# CONFIG_ESP32_WIFI_IRAM_OPT is not set').replace('CONFIG_ESP32_WIFI_RX_IRAM_OPT=y','# CONFIG_ESP32_WIFI_RX_IRAM_OPT is not set').replace('CONFIG_BT_NIMBLE_MEM_ALLOC_MODE_INTERNAL=y','# CONFIG_BT_NIMBLE_MEM_ALLOC_MODE_INTERNAL is not set').replace('# CONFIG_BT_NIMBLE_MEM_ALLOC_MODE_EXTERNAL is not set','CONFIG_BT_NIMBLE_MEM_ALLOC_MODE_EXTERNAL=y').replace('CONFIG_NIMBLE_MEM_ALLOC_MODE_INTERNAL=y','# CONFIG_NIMBLE_MEM_ALLOC_MODE_INTERNAL is not set').replace('# CONFIG_NIMBLE_MEM_ALLOC_MODE_EXTERNAL is not set','CONFIG_NIMBLE_MEM_ALLOC_MODE_EXTERNAL=y'));run('configure',args,True);run('build',['cmake','--build',str(b),'-j6'],True)
 for name in ['backbone.bin','backbone.elf','sdkconfig','compile_commands.json','CMakeCache.txt','project_description.json']:shutil.copy2(b/name,snap/name)
 run('image',[sdk,'-m','esptool','--chip','esp32s3','image_info','--version','2',str(snap/'backbone.bin')]);assert '(invalid)' not in (r/'image.log').read_text()
 flags=lambda p:set(x for c in json.loads((p/'compile_commands.json').read_text()) for x in re.findall(r'-DSBB_[A-Z0-9_]+(?:=[^ ]+)?',c['command']))
 a,z=flags(ref),flags(snap);assert z-a=={'-DSBB_EXPERIMENT_FLOW_FRAMES_PSRAM=1','-DSBB_EXPERIMENT_RECORDER_NIBBLE_STORAGE=1','-DSBB_EXPERIMENT_DISCOVERY_TABLES_PSRAM=1','-DSBB_EXPERIMENT_REGISTRY_TABLES_PSRAM=1','-DSBB_EXPERIMENT_SAMPLER_FIFO_PSRAM=1','-DSBB_EXPERIMENT_COMPACT_BOOKKEEPING=1','-DSBB_EXPERIMENT_RECORDER_INDEX_STORAGE=1','-DSBB_DIAG_RADIO_START_REASON=1','-DSBB_EXPERIMENT_REGISTRY_BITMAP_PSRAM=1','-DSBB_EXPERIMENT_RECORDER_COMPACT_STORAGE=1','-DSBB_EXPERIMENT_DEADLINE_LEAD_32US=1','-DSBB_EXPERIMENT_RMT_CHANNEL_POOL=1','-DSBB_EXPERIMENT_POWER_BOUNDED_RETRY=1','-DSBB_EXPERIMENT_PULSE_IDLE_NOTIFY_WAIT=1'} and not a-z,(z-a,a-z);base_config=(w/'v1-pulse-idle-final-2026-12-22/sdk-board/sdkconfig').read_text().splitlines();new_config=(snap/'sdkconfig').read_text().splitlines()
 def cfg(lines):
  out={}
  for line in lines:
   if line.startswith('CONFIG_'):k,v=line.split('=',1);out[k]=v
   elif line.startswith('# CONFIG_') and line.endswith(' is not set'):out[line[2:-11]]='n'
  return out
 ca,cz=cfg(base_config),cfg(new_config);delta={k:[ca.get(k),cz.get(k)] for k in ca.keys()|cz.keys() if ca.get(k)!=cz.get(k)};d['sdkconfig_delta']=delta;expected={'CONFIG_SPIRAM_MALLOC_ALWAYSINTERNAL':['16384','0'],'CONFIG_ESP_WIFI_IRAM_OPT':['y','n'],'CONFIG_ESP_WIFI_RX_IRAM_OPT':['y','n'],'CONFIG_BT_NIMBLE_MEM_ALLOC_MODE_INTERNAL':['y','n'],'CONFIG_BT_NIMBLE_MEM_ALLOC_MODE_EXTERNAL':['n','y'],'CONFIG_NIMBLE_MEM_ALLOC_MODE_INTERNAL':['y','n'],'CONFIG_NIMBLE_MEM_ALLOC_MODE_EXTERNAL':['n','y']};assert all(delta.get(k)==v for k,v in expected.items()) and all(k in expected or k in ['CONFIG_ESP32_WIFI_IRAM_OPT','CONFIG_ESP32_WIFI_RX_IRAM_OPT'] for k in delta),delta
 sections=lambda p:{x.split()[0]:int(x.split()[1]) for x in subprocess.check_output([xt+'size','-A',str(p/'backbone.elf')],text=True).splitlines() if x.startswith('.') and len(x.split())==3};a,z=sections(ref),sections(snap);static=sum(z.get(k,0)-a.get(k,0) for k in ['.dram0.data','.dram0.bss','.noinit','.rtc.data','.rtc.bss']);iram=sum(v-a.get(k,0) for k,v in z.items() if k.startswith('.iram'));assert -71500<=static<=-67500 and iram<0,(static,iram)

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
 assert all((new-old)[n]==1 for n in wanted),(new-old,old-new);assert sum(x['bytes'] for x in zz if x['name'] in wanted)<=8192
 d['placement']={'completed':True,'exact_symbols':[x for x in zz if x['name'] in wanted],'new_iram_functions':dict(new-old),'extra_iram_bytes':iram,'total_r2_iram_bytes':sum(x['bytes'] for x in zz if x['name'] in wanted),'static_delta_bytes':static,'dram_alias_delta':z.get('.dram0.dummy',0)-a.get('.dram0.dummy',0)}
 shutil.copy2(b/'backbone.map',snap/'backbone.map')
 image=snap/'backbone.bin';assert image.stat().st_size<=1572864;d['image']={'bytes':image.stat().st_size,'sha256':hashlib.sha256(image.read_bytes()).hexdigest(),'flow_version':'1.0.0'};assert all(hashlib.sha256((f.parent/x).read_bytes()).hexdigest()==h for x,h in d['source_files'].items());d['completed']=True;save();(r/'rapid-preflash.json').write_text(json.dumps({'completed':True,'scope':d['scope'],'static_bytes':static,'iram_delta':iram,'placement':d['placement'],'elf_sha256':hashlib.sha256((snap/'backbone.elf').read_bytes()).hexdigest()},indent=2)+'\n');print(d['image'])
except BaseException as e:d['error']=repr(e);save();raise
