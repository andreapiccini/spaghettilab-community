import sys,json,time,hashlib
from pathlib import Path
r=Path(__file__).resolve().parent;sys.path[:0]=[str(r.parent),str(r.parent.parent/'v1-radio-home-2026-12-23/host-deps'),str(r.parent.parent/'cpu-diagnostic-counters/firmware/tools'),str(r.parent.parent/'power-10hz-checks/sim-qualified/flow-python'),'/Users/andreapiccini/.espressif/python_env/idf5.5_py3.15_env/lib/python3.15/site-packages']
import flow_pb2
from flow_cli import Client
from bench_common import *
out=r/'client-result.json';assert not out.exists();v={'completed':False,'scope':'MacBLE encrypted/authenticated GATT, BOTH radios enabled,60s status/memory, no ADC/program, single Flow controller','samples':[],'captures':[]};radio=None;loaded=False
save=lambda:out.write_text(json.dumps(v,indent=2)+'\n')
def observe(m):
 if m.WhichOneof('body')=='values':
  for x in m.values.items:
   if x.network==12 and x.WhichOneof('data')=='real_value':v.setdefault('memory_percent',[]).append(float(x.real_value))
try:
 cred=json.loads((W/'v1-radio-home-2026-12-23/private/pairing.json').read_text());address=json.loads((r.parent/'ble-start/scan-result.json').read_text())['matches'][0]['address'];t=time.monotonic();save();radio=Client.connect_ble(address,flow_pb2,cred['uid'],bytes.fromhex(cred['code']),timeout=90,notify=observe);del cred;v['authenticated']=True;v['connect_seconds']=time.monotonic()-t;assert radio.hello().unique_id==UID;radio.request('subscribe',network=12,max_rate_hz=1,threshold=float('nan'));v['program_status']=radio.status();start=time.monotonic();next_sample=start;capture_times=[];save();print('BLE authenticated;60s data test',flush=True)
 while time.monotonic()-start<60:
  radio.keepalive();radio.receive();elapsed=time.monotonic()-start
  if capture_times and elapsed>=capture_times[0]:capture_times.pop(0);v['captures'].append(capture(radio));save()
  if time.monotonic()>=next_sample:
   t=time.monotonic();status=radio.status();v['samples'].append({'host_s':time.monotonic()-start,'roundtrip_s':time.monotonic()-t,'status':status});assert status['program_state']==v['program_status']['program_state'] and status['board_mode']==v['program_status']['board_mode'];next_sample=time.monotonic()+1;save()
  if v.get('memory_percent') and max(v['memory_percent'])>95:raise RuntimeError('Maximum heap occupancy exceeds95percent')
 v['data_seconds']=time.monotonic()-start;radio.request('subscribe',network=12,max_rate_hz=1,threshold=float('nan'),unsubscribe=True);v['functional_pass']=len(v['samples'])>=35 and len(v.get('memory_percent',[]))>=35;assert v['functional_pass'];v['completed']=True;print({'BLE_BOTH_ONLY_pass':True,'seconds':v['data_seconds'],'status_replies':len(v['samples']),'captures':len(v['captures']),'max_heap':max(v['memory_percent'])},flush=True)
except BaseException as e:v['error']=repr(e);save();raise
finally:
 if radio is not None:radio.close()
 save()
