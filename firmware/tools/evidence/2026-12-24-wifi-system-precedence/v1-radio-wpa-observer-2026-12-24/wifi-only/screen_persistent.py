import json,time,sys,struct,traceback
from pathlib import Path
r=Path(__file__).resolve().parent;sys.path.insert(0,str(r.parent));MODE='wifi'
from bench_common import *
proof=json.loads((r.parent/'candidate-install-1/result.json').read_text());assert proof.get('completed') and proof.get('sdk_confirmation_observed')
c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists()
old=c.notify;loaded=False;subs=[]
v={'completed':False,'scope':'Five physical '+MODE+'-only cycles with ADC on observer image; no crypto or scheduling change; value delivery gaps may coalesce','cycles':[],'faults':[],'markers':[]}
def save():out.write_text(json.dumps(v,indent=2)+'\n')
def marker(name):v['markers'].append({'name':name,'host_monotonic':time.monotonic()});save()
def observe(message):
 old(message);kind=message.WhichOneof('body');at=time.monotonic()
 if kind=='fault':
  v['faults'].append({'host_monotonic':at,'code':message.fault.code,'rows':message.fault.rows,'current_ma':message.fault.current_ma});save()
 if kind in ('values','event'):
  for item in (message.values.items if kind=='values' else [message.event]):
   if item.network not in [1,2,3,4,7,12]:continue
   field=item.WhichOneof('data');value=getattr(item,field);value=value.hex() if isinstance(value,bytes) else value
   with (r/'telemetry.jsonl').open('a') as f:f.write(json.dumps({'host_monotonic':at,'network':item.network,'time_us':int(item.time_us),'quality':item.quality,'kind':field,'value':value})+'\n')
def wait_ready(field):
 until=time.monotonic()+35
 while time.monotonic()<until:
  assert not v['faults'],'Safety fault observed; stop and preserve cause'
  s=c.radio_control('status')
  if s[field]==4:raise RuntimeError(field+' ERROR')
  if s[field]==2:return s
  pump(c,.25)
 raise TimeoutError(field+' READY')
try:
 safe(c);assert not c.radio_control('status')['enabled']
 v['boot_before']=int.from_bytes(c.read_setting(2),'little');v['crash_before']=int.from_bytes(c.read_setting(3),'little');v['archive_before']=archive(c);c.notify=observe
 for net in [1,2,3,4,7,12]:
  c.request('subscribe',network=net,max_rate_hz=0,threshold=float('nan'));subs.append(net)
 v['clock_reference']={'host_monotonic':time.monotonic(),'device_us':int(c.request('ping',expected='pong').time_us)}
 loaded=True;setup_capture(c);pump(c,1)
 for index in range(5):
  row={'cycle':index+1,'completed':False};v['cycles'].append(row)
  if MODE=='wifi':
   creds=json.loads((W/'v1-flow-reply-cache-psram-2026-12-23/private/wifi-current.json').read_text())
   marker(f'{index+1}:WiFi start request');c.radio_control('wifi',ssid=creds['ssid'],password=creds['password'],station=True);del creds
   row['ready']=wait_ready('wifi_state');assert row['ready']['ble_state']==0
  else:
   marker(f'{index+1}:BLE start request');c.radio_control('ble');row['ready']=wait_ready('ble_state');assert row['ready']['wifi_state']==0
  marker(f'{index+1}:{MODE} READY')
  row['captures']=[]
  for k in range(3):
   assert not v['faults'],'Safety fault observed before capture'
   marker(f'{index+1}:capture{k+1}');row['captures'].append(capture(c));save()
  marker(f'{index+1}:stop radios');c.radio_control('stop');pump(c,.5)
  row['stopped']=c.radio_control('status');assert not row['stopped']['enabled'];row['capture_after_stop']=capture(c)
  assert not v['faults'];row['completed']=True;save();print({'cycle_passed':index+1},flush=True)
 v['completed']=True
except BaseException as e:v['error']=repr(e);v['traceback']=traceback.format_exc();raise
finally:
 try:
  c.radio_control('stop');pump(c,.5)
  if loaded:c.request('stop',timeout=12);c.request('delete',confirm=True,timeout=12);pump(c,.7)
  for net in subs:c.request('subscribe',network=net,unsubscribe=True)
  v['final_status']=c.status();v['final_rows']=c.read_rows();v['final_radio']=c.radio_control('status')
  v['boot_after']=int.from_bytes(c.read_setting(2),'little');v['crash_after']=int.from_bytes(c.read_setting(3),'little')
  assert not v['final_radio']['enabled'] and v['final_status']['program_state']==0 and all(x['mode']==0 for x in v['final_rows'])
  v['outputs_isolated']=True;v['cleanup_completed']=all(x['state']==0 and not x['last_error'] for x in v['final_rows'])
  assert v['boot_after']==v['boot_before'] and v['crash_after']==v['crash_before']
 except BaseException as e:v['cleanup_error']=repr(e);raise
 finally:c.notify=old;save()
