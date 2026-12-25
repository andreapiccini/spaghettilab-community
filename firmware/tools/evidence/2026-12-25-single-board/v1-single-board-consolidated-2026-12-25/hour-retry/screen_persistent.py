import json as _guard_json
from pathlib import Path as _GuardPath
_guard_proof=_guard_json.loads((_GuardPath(__file__).resolve().parents[1]/'candidate-install-1/result.json').read_text())
assert _guard_proof['completed'] and _guard_proof['sdk_confirmation_observed'] and _guard_proof['image_sha256']=='e76c50f72159f46d9405937fd9ae696d8acf37d4fb2f2594dd61d2d2b9f88501'
import json,sys,time,hashlib,struct,subprocess
from pathlib import Path
r=Path(__file__).resolve().parent;sys.path.insert(0,str(r.parent));from bench_common import *

import time
_start_both_once=start_both
def start_both(c,trace):
 # Separate ordinary connection attempts, not an extended firmware timeout.
 attempts=[];trace['setup_attempts']=attempts
 for attempt in range(3):
  row={'attempt':attempt+1,'completed':False};attempts.append(row);started=time.monotonic()
  try:
   reply=_start_both_once(c,row);row['completed']=True;row['seconds']=time.monotonic()-started
   with (r/'radio-setup-attempts.jsonl').open('a') as f:f.write(json.dumps(row)+'\n')
   return reply
  except RuntimeError as error:
   row['error']=str(error);row['seconds']=time.monotonic()-started;row['state']=c.radio_control('status')
   with (r/'radio-setup-attempts.jsonl').open('a') as f:f.write(json.dumps(row)+'\n')
   c.radio_control('stop');pump(c,1)
   if 'wifi_state ERROR' not in str(error) or attempt==2:raise

assert json.loads((r.parent/'consolidation/result.json').read_text())['completed']
assert json.loads((r.parent/'memory-stack-retry/controller-result.json').read_text())['completed']
assert json.loads((r.parent/'timer-protected/result.json').read_text())['completed'] # strict peak criterion reported separately
assert json.loads((r.parent/'tcp-protected/result.json').read_text())['functional_pass']
assert json.loads((r.parent/'radio-negative-retry/result.json').read_text())['completed']
assert json.loads((r.parent/'adc2-protected/result.json').read_text())['observed_pass']

association_case=json.loads((r.parent/'overlap/result.json').read_text());assert association_case['cleanup_completed'] and not association_case['faults'] # WiFiERROR availability case remains independently failed, not reclassified as PASS
c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists();old_notify=c.notify
v={'no_JTAG_after_confirmed_clean_boot':True,'clean_boot_proof':'candidate-install-2/result.json','completed':False,'target_seconds':3600,'open_limits':['Fresh GATT pairing blocked by locked Mac; timer strict peak criterion reported separately; no external waveform'],'scope':'Physical1hour USB combined VM10/20ms, Wi-Fi+BLE READY, repeated alternating ADC15k/digital150k captures; no debugger, no external waveform, no simultaneous TCP/GATT traffic','captures':0,'analog_captures':0,'digital_captures':0,'sample_bytes':0,'memory_percent_max':0,'safety_events':[]};loaded=False
def save():
 p=out.with_suffix('.tmp');p.write_text(json.dumps(v,indent=2)+'\n');p.replace(out)
def observe(m):
 old_notify(m)
 if m.WhichOneof('body')=='values':
  for x in m.values.items:
   if x.network==1:
    v.setdefault('power_publish_first_us',int(x.time_us));v['power_publish_last_us']=int(x.time_us)
   if x.network==12 and x.WhichOneof('data')=='real_value':v['memory_percent_max']=max(v['memory_percent_max'],float(x.real_value));v['memory_observations']=v.get('memory_observations',0)+1
 if m.WhichOneof('body')=='log' and len(m.log.records)%16==0:
  for row in struct.iter_unpack('<IHBBii',m.log.records):
   if row[1]==0xf008:v['safety_events'].append(list(row))
try:
 c.notify=observe;safe(c);v['boot']=int.from_bytes(c.read_setting(2),'little');v['crash_before']=int.from_bytes(c.read_setting(3),'little');v['archive_before']=archive(c);v['radios']=start_both(c,{})
 asset=r/'combined.sbp';v['package_sha256']=hashlib.sha256(asset.read_bytes()).hexdigest();loaded=True;c.load(asset);c.request('start',timeout=12);pump(c,.5);snap=c.read_variables(0);assert snap['state']==5 and snap['locals'][0]==0 and not snap['error_code'];assert c.read_rows()[2]['mode']==3
 c.request('subscribe',network=1,max_rate_hz=1,threshold=float('nan'));c.request('subscribe',network=12,max_rate_hz=1,threshold=float('nan'));start=time.monotonic();last_progress=-60
 while time.monotonic()-start<v['target_seconds']:
  if (r.parent/'STOP_REQUESTED').exists():v['interrupted_by_user']=True;break
  cycle=time.monotonic();analog=bool(v['captures']%2);rate=10000 if analog else 1000000;duration=1500 if analog else 150;expected=15000 if analog else 150000
  a=c.capture(4,analog,rate,duration,pre_percent=0,timeout=12);raw=a.pop('data');assert a['samples']==expected and len(raw)==expected*2
  record={**a,'bytes':len(raw),'sha256':hashlib.sha256(raw).hexdigest(),'elapsed':time.monotonic()-start}
  with (r/'captures.jsonl').open('a') as f:f.write(json.dumps(record)+'\n')
  v['captures']+=1;v['analog_captures' if analog else 'digital_captures']+=1;v['sample_bytes']+=len(raw)
  status=c.status();assert status['program_state']==4 and sorted(status['running'])==[1,2],status
  radio=c.radio_control('status');assert radio['wifi_state']==radio['ble_state']==2;assert not v['safety_events'];assert v['memory_percent_max']<=95
  v['elapsed']=time.monotonic()-start;v['last_status']=status;save()
  if v['elapsed']-last_progress>=60:print({'stability_seconds':round(v['elapsed'],1),'captures':v['captures'],'max_heap':v['memory_percent_max']},flush=True);last_progress=v['elapsed']
  pump(c,max(0,5-(time.monotonic()-cycle)))
 v['elapsed']=time.monotonic()-start;v['counter_snapshots']=[]
 for i in (1,2):
  ack=c.debug_control('pause',i);c.wait_stopped(i,after=ack.position,timeout=5,reason=2);snap=c.read_variables(i);v['counter_snapshots'].append({'protothread':i,'counter':snap['locals'][0]});assert snap['locals'][0]>0;c.debug_control('resume',i)
 c.request('subscribe',network=1,max_rate_hz=1,threshold=float('nan'),unsubscribe=True);c.request('subscribe',network=12,max_rate_hz=1,threshold=float('nan'),unsubscribe=True);clear_program(c);loaded=False;v['functional_window_completed']=True;v['post_window_metadata_scope']='After3600s and Stop/Delete, rowsFREE, SAME radio workers stillREADY, no active capture; debugger effects excluded from functional window';save()
 with (r.parent/'after-hour/private-probe.log').open('w') as stream:
  child=subprocess.Popen([sys.executable,str(r.parent/'after-hour/probe.py')],stdout=stream,stderr=subprocess.STDOUT);limit=time.monotonic()+45
  while child.poll() is None:
   assert time.monotonic()<limit;c.keepalive();c.receive()
 assert child.returncode==0;v['after_hour_metadata']=json.loads((r.parent/'after-hour/result.json').read_text());assert v['after_hour_metadata']['completed'] and v['after_hour_metadata']['cores_resumed'];c.radio_control('stop');pump(c,.5)
 v['final_status']=safe(c);v['boot_after']=int.from_bytes(c.read_setting(2),'little');v['crash_after']=int.from_bytes(c.read_setting(3),'little');v['archive_after']=archive(c);assert v['boot_after']==v['boot'] and v['crash_after']==v['crash_before'] and v['archive_after']==v['archive_before'];v['cleanup_completed']=True
 assert v.get('memory_observations',0)>0;v['completed']=v['elapsed']>=v['target_seconds'] and not v.get('interrupted_by_user');save()
except BaseException as e:v['error']=repr(e);raise
finally:
 if loaded:
  try:clear_program(c)
  except BaseException as e:v['cleanup_error']=repr(e)
 try:c.radio_control('stop');pump(c,.5)
 except BaseException as e:v['radio_cleanup_error']=repr(e)
 c.notify=old_notify;save()
