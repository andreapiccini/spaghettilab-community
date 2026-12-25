import sys,json,time,hashlib,subprocess
from pathlib import Path
r=Path(__file__).resolve().parent;sys.path[:0]=[str(r.parent),str(r.parent.parent/'v1-radio-home-2026-12-23/host-deps'),str(r.parent.parent/'cpu-diagnostic-counters/firmware/tools'),str(r.parent.parent/'power-10hz-checks/sim-qualified/flow-python'),'/opt/espressif/python_env/idf5.5_py3.15_env/lib/python3.15/site-packages']
import flow_pb2
from flow_cli import Client
from bench_common import *
out=r/'result.json';assert not out.exists();v={'completed':False,'scope':'MacBLE encrypted/authenticated GATT with WIFI enabled,60s status/memory and3ADC captures15000samples; no simultaneous TCP data, single Flow controller','samples':[],'captures':[]};radio=None;loaded=False
save=lambda:out.write_text(json.dumps(v,indent=2)+'\n')
def capture_heavy(client):
 t=time.monotonic();a=client.capture(1<<2,True,10000,1500,pre_percent=0,timeout=20);raw=a.pop('data');assert a['samples']==15000 and len(raw)==30000
 return {**a,'bytes':len(raw),'sha256':hashlib.sha256(raw).hexdigest(),'host_seconds':time.monotonic()-t}
def observe(m):
 if m.WhichOneof('body')=='values':
  for x in m.values.items:
   if x.network==12 and x.WhichOneof('data')=='real_value':v.setdefault('memory_percent',[]).append(float(x.real_value))
try:
 cred=json.loads((W/'v1-radio-home-2026-12-23/private/pairing.json').read_text());address=json.loads((W/'v1-single-board-completion-2026-12-23/ble-start/scan-result.json').read_text())['matches'][0]['address'];t=time.monotonic();save();radio=Client.connect_ble(address,flow_pb2,cred['uid'],bytes.fromhex(cred['code']),timeout=90,notify=observe);del cred;v['authenticated']=True;v['connect_seconds']=time.monotonic()-t;assert radio.hello().unique_id==UID;radio.request('subscribe',network=12,max_rate_hz=1,threshold=float('nan'));loaded=True;v['program_status']=setup_capture(radio);start=time.monotonic();next_sample=start;capture_times=[5,25,45];save();print('BLE authenticated;60s data test',flush=True)
 while time.monotonic()-start<60:
  radio.keepalive();radio.receive();elapsed=time.monotonic()-start
  if capture_times and elapsed>=capture_times[0]:capture_times.pop(0);v['captures'].append(capture_heavy(radio));save()
  if time.monotonic()>=next_sample:
   t=time.monotonic();status=radio.status();v['samples'].append({'host_s':time.monotonic()-start,'roundtrip_s':time.monotonic()-t,'status':status});assert status['program_state']==v['program_status']['program_state'] and status['board_mode']==v['program_status']['board_mode'];next_sample=time.monotonic()+1;save()
  if v.get('memory_percent') and max(v['memory_percent'])>95:raise RuntimeError('Maximum heap occupancy exceeds95percent')
 v['data_seconds']=time.monotonic()-start;a=radio.capture(4,False,1000000,150,pre_percent=0,timeout=90);raw=a.pop('data');assert a['samples']==150000 and len(raw)==300000;v['digital_long']={**a,'bytes':len(raw),'sha256':hashlib.sha256(raw).hexdigest()};clear_program(radio);loaded=False;v['rows_before_probe']=radio.read_rows();assert all(x['mode']==x['state']==0 and not x['last_error'] for x in v['rows_before_probe'])
 radio.request('subscribe',network=12,max_rate_hz=1,threshold=float('nan'),unsubscribe=True);v['functional_pass']=len(v['samples'])>=30 and len(v.get('memory_percent',[]))>=30 and len(v['captures'])==3;assert v['functional_pass'];v['completed']=True;print({'BLE_BOTH_ONLY_pass':True,'seconds':v['data_seconds'],'status_replies':len(v['samples']),'captures':len(v['captures']),'max_heap':max(v['memory_percent'])},flush=True)
except BaseException as e:v['error']=repr(e);save();raise
finally:
 if radio is not None:
  if loaded:
   try:clear_program(radio)
   except BaseException as e:v['cleanup_error']=repr(e)
  radio.close()
 save()
