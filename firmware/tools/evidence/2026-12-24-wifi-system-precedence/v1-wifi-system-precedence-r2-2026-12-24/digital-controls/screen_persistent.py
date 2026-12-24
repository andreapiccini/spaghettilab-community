import json,time,sys,hashlib,traceback
from pathlib import Path
r=Path(__file__).resolve().parent;sys.path.insert(0,str(r.parent));from bench_common import *
c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists();v={'completed':False,'scope':'Same-image physical digital controls, noRadio then WiFiREADY then bothREADY,15000 versus150000 samples1MHz; not an electrical accuracy test','cases':[],'faults':[]};loaded=False;old=c.notify
save=lambda:out.write_text(json.dumps(v,indent=2)+'\n')
def observe(m):
 old(m)
 if m.WhichOneof('body')=='fault':v['faults'].append({'code':m.fault.code,'rows':m.fault.rows});save()
try:
 assert json.loads((r.parent/'overlap/result.json').read_text())['cleanup_completed'];safe(c);v['boot_before']=int.from_bytes(c.read_setting(2),'little');v['crash_before']=int.from_bytes(c.read_setting(3),'little');v['archive_before']=archive(c);c.notify=observe;loaded=True;setup_capture(c)
 for mode in ['off','wifi','both']:
  if mode=='wifi':
   cred=json.loads((W/'v1-flow-reply-cache-psram-2026-12-23/private/wifi-current.json').read_text());c.radio_control('wifi',ssid=cred['ssid'],password=cred['password'],station=True);del cred;ready(c,'wifi_state',{})
  if mode=='both':c.radio_control('ble');ready(c,'ble_state',{})
  for duration in [15,150]:
   row={'mode':mode,'duration_ms':duration,'completed':False};v['cases'].append(row);save()
   try:
    a=c.capture(4,False,1000000,duration,pre_percent=0,timeout=30);data=a.pop('data');assert a['samples']==duration*1000 and len(data)==duration*2000;row.update(completed=True,capture={**a,'bytes':len(data),'sha256':hashlib.sha256(data).hexdigest()})
   except RuntimeError as e:
    if str(e)!='capture aborted: 0x0f08':raise
    row['error']=str(e)
   pump(c,.5);assert not v['faults'];rows=c.read_rows();assert rows[2]['mode']==3 and not rows[2]['last_error'];save();print({'digital_control':mode,'duration_ms':duration,'passed':row['completed']},flush=True)
 v['completed']=True
except BaseException as e:v['error']=repr(e);v['traceback']=traceback.format_exc();raise
finally:
 try:
  c.radio_control('stop');pump(c,.5)
  if loaded:clear_program(c)
  v['final_status']=safe(c);v['boot_after']=int.from_bytes(c.read_setting(2),'little');v['crash_after']=int.from_bytes(c.read_setting(3),'little');v['archive_after']=archive(c)
  assert v['boot_after']==v['boot_before'] and v['crash_after']==v['crash_before'] and v['archive_after']==v['archive_before'];v['cleanup_completed']=True
 except BaseException as e:v['cleanup_error']=repr(e);raise
 finally:c.notify=old;save()
