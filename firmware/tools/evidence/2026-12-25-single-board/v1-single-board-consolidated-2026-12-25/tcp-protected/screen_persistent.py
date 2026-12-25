import json as _clean_json
from pathlib import Path as _CleanPath
_clean=_clean_json.loads((_CleanPath(__file__).resolve().parents[1]/'candidate-install-2/result.json').read_text());assert _clean['completed'] and _clean['sdk_confirmation_observed']
import json as _guard_json
from pathlib import Path as _GuardPath
_guard_proof=_guard_json.loads((_GuardPath(__file__).resolve().parents[1]/'candidate-install-1/result.json').read_text())
assert _guard_proof['completed'] and _guard_proof['sdk_confirmation_observed'] and _guard_proof['image_sha256']=='e76c50f72159f46d9405937fd9ae696d8acf37d4fb2f2594dd61d2d2b9f88501'
import json,time,sys,hashlib,subprocess
from pathlib import Path
from flow_cli import Client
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

def capture_heavy(client):
 t=time.monotonic();a=client.capture(1<<2,True,10000,1500,pre_percent=0,timeout=12);raw=a.pop('data');assert a['samples']==15000 and len(raw)==30000
 return {**a,'bytes':len(raw),'sha256':hashlib.sha256(raw).hexdigest(),'host_seconds':time.monotonic()-t}
prior=json.loads((r.parent/'ip-retry/controller-result.json').read_text());assert prior['completed'] and prior['cleanup_completed']
c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists();v={'completed':False,'scope':'Physical homeLAN authenticated TCP with BOTH radios enabled;60s status/memory and3large ADC captures15000samples each, 15times baseline capture data; no artificial RAM fill, single Flow controller','samples':[],'captures':[]};radio=None;loaded=False
save=lambda:out.write_text(json.dumps(v,indent=2)+'\n')
def observe(m):
 if m.WhichOneof('body')=='values':
  for x in m.values.items:
   if x.network==12 and x.WhichOneof('data')=='real_value':v.setdefault('memory_percent',[]).append(float(x.real_value))
try:
 v['boot_before']=int.from_bytes(c.read_setting(2),'little');v['crash_before']=int.from_bytes(c.read_setting(3),'little');v['archive_before']=archive(c);v['ready_trace']={};start_both(c,v['ready_trace']);proof=json.loads((r.parent/'ip-retry/result.json').read_text());v['boot_before']=int.from_bytes(c.read_setting(2),'little');v['crash_before']=int.from_bytes(c.read_setting(3),'little');v['archive_before']=archive(c);v['radio_before']=c.radio_control('status');assert v['radio_before']['wifi_state']==v['radio_before']['ble_state']==2;cred=json.loads((W/'v1-radio-home-2026-12-23/private/pairing.json').read_text());ip=proof['ip_info']['ip']
 time.sleep(4.2);t=time.monotonic();radio=Client.connect_tcp(ip,3333,c.proto,cred['uid'],bytes.fromhex(cred['code']),timeout=15,notify=observe);del cred;v['authenticated']=True;v['connect_seconds']=time.monotonic()-t;assert radio.hello().unique_id==UID;v['boards']=radio.boards();radio.request('subscribe',network=12,max_rate_hz=1,threshold=float('nan'));loaded=True;v['program_status']=setup_capture(radio);start=time.monotonic();next_sample=start;capture_times=[5,25,45]
 while time.monotonic()-start<60:
  radio.keepalive();radio.receive();elapsed=time.monotonic()-start
  if capture_times and elapsed>=capture_times[0]:capture_times.pop(0);v['captures'].append(capture_heavy(radio));save()
  if time.monotonic()>=next_sample:
   t=time.monotonic();status=radio.status();v['samples'].append({'host_s':time.monotonic()-start,'roundtrip_s':time.monotonic()-t,'status':status});assert status['program_state']==v['program_status']['program_state'] and status['board_mode']==v['program_status']['board_mode'];next_sample=time.monotonic()+1;save()
  if v.get('memory_percent') and max(v['memory_percent'])>95:raise RuntimeError('Maximum heap occupancy exceeds95percent')
 v['data_seconds']=time.monotonic()-start;a=radio.capture(4,False,1000000,150,pre_percent=0,timeout=60);raw=a.pop('data');assert a['samples']==150000 and len(raw)==300000;v['digital_long']={**a,'bytes':len(raw),'sha256':hashlib.sha256(raw).hexdigest()};clear_program(radio);loaded=False
 # Physical ADC/data window is complete, rows isolated before diagnostic halt.
 v['rows_before_probe']=radio.read_rows();assert all(x['mode']==x['state']==0 and not x['last_error'] for x in v['rows_before_probe']);v['memory_probe_timing']='After60s data/ADC window, TCP remains authenticated, both radio drivers ready; source DMA stopped, region minima preserve earlier low-water marks'
 radio.request('subscribe',network=12,max_rate_hz=1,threshold=float('nan'),unsubscribe=True);v['functional_pass']=len(v['samples'])>=45 and len(v.get('memory_percent',[]))>=45 and len(v['captures'])==3;assert v['functional_pass'];v['completed']=True;print({'TCP_BOTH_ADC_pass':True,'seconds':v['data_seconds'],'status_replies':len(v['samples']),'captures':len(v['captures']),'max_heap':max(v['memory_percent'])},flush=True)
except BaseException as e:v['error']=repr(e);save();raise
finally:
 if radio is not None:radio.close()
 try:
  c.hello()
  if loaded:clear_program(c)
  v['boot_after']=int.from_bytes(c.read_setting(2),'little');v['crash_after']=int.from_bytes(c.read_setting(3),'little');v['archive_after']=archive(c);assert v['boot_after']==v['boot_before'] and v['crash_after']==v['crash_before'] and v['archive_after']==v['archive_before'];v['radio_after']=c.radio_control('status');v['stop_reply']=c.radio_control('stop');assert not v['stop_reply']['enabled'];v['final_status']=safe(c);v['cleanup_completed']=True
 except BaseException as e:v['cleanup_error']=repr(e);raise
 finally:save()
