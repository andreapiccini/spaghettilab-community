import json,time,sys,struct,hashlib,traceback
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

assert json.loads((r.parent/'candidate-install-1/result.json').read_text())['sdk_confirmation_observed']
proof=json.loads((r.parent/'candidate-install-1/result.json').read_text());assert proof['completed'] and proof['sdk_confirmation_observed'] and proof['image_sha256']=='512979e2d8981322b9dbbf767fd3b9d1d0317aa3ebca7cb0e1eb9115bd8023b9'
c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists();v={'completed':False,'scope':'Three WiFi associations with BLEready and digital1MHz engine already armed150000sample50percentprehistory on absent static level; continuous DMA until explicitStop, then complete150000sample capture to verify reuse. No artificial trigger or external timing claim','cycles':[],'faults':[]};loaded=False;armed=0;cancelling=False;old=c.notify
save=lambda:out.write_text(json.dumps(v,indent=2)+'\n')
def observe(m):
 old(m)
 if m.WhichOneof('body')=='fault':v['faults'].append({'code':m.fault.code,'rows':m.fault.rows})
 if armed and m.request_id==armed:
  kind=m.WhichOneof('body')
  if kind=='samples':
   v['cycles'][-1]['unexpected_trigger']=True
   if not cancelling:raise RuntimeError('Observed static fixture changed; absent-trigger assumption not qualified')
  if kind in ('result','error'):
   error=m.result.error if kind=='result' else m.error.code
   if error:
    v['cycles'][-1].setdefault('terminal',[]).append({'error':error,'during_cancellation':cancelling})
    if not cancelling:raise RuntimeError('Armed native capture terminated: '+hex(error))
try:
 safe(c);v['boot_before']=int.from_bytes(c.read_setting(2),'little');v['crash_before']=int.from_bytes(c.read_setting(3),'little');v['archive_before']=archive(c);c.notify=observe
 for i in range(3):
  row={'index':i+1};v['cycles'].append(row);c.radio_control('stop');pump(c,1);c.radio_control('ble');ready(c,'ble_state',{});loaded=True;setup_capture(c)
  probe=c.capture(4,False,1000000,1,pre_percent=0,timeout=12);words=list(struct.iter_unpack('<H',probe['data']));assert all(x[0]==words[0][0] for x in words),'Static fixture changed';absent=4 if words[0][0]&4 else 3
  c.request('capture',rows=4,analog=False,rate_hz=1000000,duration_ms=150,trigger_kind=absent,trigger_row=2,trigger_level=0,pre_percent=50);armed=c.last_reply_id;row['capture_request']=armed;started=int(c.request('ping',expected='pong').time_us)
  cred=json.loads((W/'v1-flow-reply-cache-psram-2026-12-23/private/wifi-current.json').read_text());row['start_reply']=c.radio_control('wifi',ssid=cred['ssid'],password=cred['password'],station=True);del cred;row['ready']=ready(c,'wifi_state',row);pump(c,1);row['armed_seconds']=(int(c.request('ping',expected='pong').time_us)-started)/1e6
  assert not row.get('unexpected_trigger') and not row.get('terminal') and not v['faults'],row;cancelling=True;clear_program(c);loaded=False;armed=0;cancelling=False
  loaded=True;setup_capture(c);a=c.capture(4,False,1000000,150,pre_percent=0,timeout=30);raw=a.pop('data');assert a['samples']==150000 and len(raw)==300000;row['complete_after_cancel']={**a,'bytes':len(raw),'sha256':hashlib.sha256(raw).hexdigest()};clear_program(c);loaded=False;row['completed']=True;save();print({'WiFi_during_armed_native_capture_pass':i+1,'seconds':row['armed_seconds']},flush=True)
 v['completed']=True
except BaseException as e:v['error']=repr(e);v['traceback']=traceback.format_exc();raise
finally:
 try:
  cancelling=True
  if loaded:clear_program(c)
  c.radio_control('stop');pump(c,.5);v['final_status']=safe(c);v['boot_after']=int.from_bytes(c.read_setting(2),'little');v['crash_after']=int.from_bytes(c.read_setting(3),'little');v['archive_after']=archive(c);assert v['boot_after']==v['boot_before'] and v['crash_after']==v['crash_before'] and v['archive_after']==v['archive_before'];v['cleanup_completed']=True
 finally:c.notify=old;save()
