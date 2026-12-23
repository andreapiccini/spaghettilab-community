import json,time,hashlib
from pathlib import Path
r=Path(__file__).resolve().parent;c=EXISTING_CLIENT;out=r/'start-result.json';assert not out.exists();v={'completed':False,'scope':'PhysicalWiFiSTA and BLE concurrently enabled,60s ready/max(internal,PSRAM), singlecontroller preserved','samples':[]};old=c.notify;sub=False
save=lambda:out.write_text(json.dumps(v,indent=2)+'\n')
def archive():
 a=c.black_box();raw=a.pop('data');a['data_sha256']=hashlib.sha256(raw).hexdigest();return a
def observe(m):
 old(m)
 if m.WhichOneof('body')=='values':
  for x in m.values.items:
   if x.network==12 and x.WhichOneof('data')=='real_value':v.setdefault('memory_percent',[]).append(float(x.real_value))
def pump(seconds):
 end=time.monotonic()+seconds
 while time.monotonic()<end:c.keepalive();c.receive()
def ready(field):
 limit=time.monotonic()+35
 while True:
  status=c.radio_control('status');v['samples'].append({'phase':field,'status':status});save()
  if v.get('memory_percent') and max(v['memory_percent'])>95:raise RuntimeError('Heap occupancy exceeds95percent; consult pool-specific log')
  if status[field]==4:raise RuntimeError(field+' ERROR')
  if status[field]==2:return
  assert time.monotonic()<limit
  pump(.5)
try:
 assert json.loads((r.parent/'analog/result.json').read_text())['cleanup_completed'];v['boot_before']=int.from_bytes(c.read_setting(2),'little');v['crash_before']=int.from_bytes(c.read_setting(3),'little');v['archive_before']=archive();status=c.radio_control('status');assert status['paired'] and not status['enabled'];c.notify=observe;c.request('subscribe',network=12,max_rate_hz=1,threshold=float('nan'));sub=True;cred=json.loads((r.parent.parent/'v1-radio-home-2026-12-23/private/wifi.json').read_text());v['wifi_start']=c.radio_control('wifi',ssid=cred['ssid'],password=cred['password'],station=True);del cred;ready('wifi_state');v['ble_start']=c.radio_control('ble');ready('ble_state');start=time.monotonic()
 while time.monotonic()-start<60:
  status=c.radio_control('status');v['samples'].append({'phase':'both','host_s':time.monotonic()-start,'status':status});assert status['wifi_state']==2 and status['ble_state']==2
  if v.get('memory_percent') and max(v['memory_percent'])>95:raise RuntimeError('Heap occupancy exceeds95percent; consult pool-specific log')
  save();pump(1)
 v['both_ready_seconds']=time.monotonic()-start;v['functional_pass']=True;v['completed']=True;c.radio_control('stop');pump(1);print({'WiFi_BLE_together_pass':True,'seconds':v['both_ready_seconds'],'max_heap_occupancy_percent':max(v.get('memory_percent',[])or[0])},flush=True)
except BaseException as e:v['error']=repr(e);c.radio_control('stop');raise
finally:
 try:
  if sub:c.request('subscribe',network=12,max_rate_hz=1,threshold=float('nan'),unsubscribe=True)
  c.notify=old;v['boot_after']=int.from_bytes(c.read_setting(2),'little');v['crash_after']=int.from_bytes(c.read_setting(3),'little');v['archive_after']=archive();assert v['boot_after']==v['boot_before'] and v['crash_after']==v['crash_before'] and v['archive_after']==v['archive_before'];v['radio_after']=c.radio_control('status');v['checks_completed']=True
 except BaseException as e:v['cleanup_error']=repr(e);raise
 finally:save()
