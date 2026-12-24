import json,time,sys,hashlib,traceback
from pathlib import Path
r=Path(__file__).resolve().parent;sys.path.insert(0,str(r.parent))
from bench_common import *
c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists()
proof=json.loads((r.parent/'both-ten/result.json').read_text());assert proof['completed'] and proof['cleanup_completed']
v={'completed':False,'scope':'Physical capture while WiFi initializes, BLE alreadyREADY; analog15000 then digital150000 at1MHz, different start offsets. API data integrity/overflow, not electrical accuracy. Host download timeout30s scales for300kB, no firmware deadline changes','cases':[],'faults':[]}
old=c.notify;loaded=False
def save():out.write_text(json.dumps(v,indent=2)+'\n')
def observe(m):
 old(m)
 if m.WhichOneof('body')=='fault':v['faults'].append({'code':m.fault.code,'rows':m.fault.rows,'current_ma':m.fault.current_ma,'host_monotonic':time.monotonic()});save()
try:
 safe(c);assert not c.radio_control('status')['enabled'];v['boot_before']=int.from_bytes(c.read_setting(2),'little');v['crash_before']=int.from_bytes(c.read_setting(3),'little');v['archive_before']=archive(c);c.notify=observe
 loaded=True;setup_capture(c)
 for name,analog,rate,duration,delay in [('analog-immediate',True,10000,1500,0),('digital-association',False,1000000,150,1.2),('digital-init',False,1000000,150,0)]:
  row={'name':name,'completed':False,'delay_s':delay};v['cases'].append(row);save()
  c.radio_control('ble');ready(c,'ble_state',{})
  creds=json.loads((W/'v1-flow-reply-cache-psram-2026-12-23/private/wifi-current.json').read_text())
  row['wifi_start_host']=time.monotonic();c.radio_control('wifi',ssid=creds['ssid'],password=creds['password'],station=True);del creds
  if delay:pump(c,delay)
  row['capture_start_host']=time.monotonic();a=c.capture(4,analog,rate,duration,pre_percent=0,timeout=30);data=a.pop('data');expected=rate*duration//1000
  assert a['samples']==expected and len(data)==expected*2,a
  row['capture']={**a,'bytes':len(data),'sha256':hashlib.sha256(data).hexdigest(),'host_seconds':time.monotonic()-row['capture_start_host']}
  row['ready']=ready(c,'wifi_state',{});assert row['ready']['ble_state']==2 and not v['faults']
  c.radio_control('stop');pump(c,.5);row['completed']=True;save();print({'overlap_passed':name},flush=True)
 clear_program(c);loaded=False;v['completed']=True
except BaseException as e:v['error']=repr(e);v['traceback']=traceback.format_exc();raise
finally:
 try:
  c.radio_control('stop');pump(c,.5)
  if loaded:clear_program(c)
  v['final_status']=safe(c);v['boot_after']=int.from_bytes(c.read_setting(2),'little');v['crash_after']=int.from_bytes(c.read_setting(3),'little');v['archive_after']=archive(c)
  assert v['boot_after']==v['boot_before'] and v['crash_after']==v['crash_before'] and v['archive_after']==v['archive_before']
  v['cleanup_completed']=True
 except BaseException as e:v['cleanup_error']=repr(e);raise
 finally:c.notify=old;save()
