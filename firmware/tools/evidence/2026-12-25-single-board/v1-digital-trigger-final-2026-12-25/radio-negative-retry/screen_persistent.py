import json as _guard_json
from pathlib import Path as _GuardPath
_guard_proof=_guard_json.loads((_GuardPath(__file__).resolve().parents[1]/'candidate-install-1/result.json').read_text())
assert _guard_proof['completed'] and _guard_proof['sdk_confirmation_observed'] and _guard_proof['image_sha256']=='512979e2d8981322b9dbbf767fd3b9d1d0317aa3ebca7cb0e1eb9115bd8023b9'
import json,time,sys,traceback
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

c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists()
proof=json.loads((r.parent/'timer-retry/result.json').read_text());assert proof['completed'] and proof['cleanup_completed']
v={'completed':False,'scope':'Absent testSSID association timeout and cancellation while ADC continues, duplicateStop, malformed config rejection, recovery to real network; no router/Mac changes, no pairing/revoke','cases':[],'faults':[]};loaded=False;old=c.notify
save=lambda:out.write_text(json.dumps(v,indent=2)+'\n')
def note(name,**kw):v['cases'].append(dict(name=name,passed=True,**kw));save();print({'radio_negative_pass':name},flush=True)
def observe(m):
 old(m)
 if m.WhichOneof('body')=='fault':v['faults'].append({'code':m.fault.code,'rows':m.fault.rows});save()
try:
 safe(c);assert not c.radio_control('status')['enabled'];v['boot_before']=int.from_bytes(c.read_setting(2),'little');v['crash_before']=int.from_bytes(c.read_setting(3),'little');v['archive_before']=archive(c);c.notify=observe;loaded=True;setup_capture(c)
 for i in range(2):assert not c.radio_control('stop')['enabled']
 note('stop-is-idempotent')
 # Exercise firmware parser directly; valid local USB ownership is retained.
 for fields in [dict(action=1,ssid='',password='test-only-password',station=True,port=3333),dict(action=1,ssid='SBB-ABSENT-BENCH-20261224',password='short',station=True,port=3333),dict(action=1,ssid='SBB-ABSENT-BENCH-20261224',password='test-only-password',station=True,port=0)]:
  response=c.request('radio_control',expected='radio_control',target_board=0,**fields)
  assert response.error and not response.enabled and not response.pairing_code and not response.password
 note('malformed-start-rejected',cases=3)
 c.radio_control('ble');ready(c,'ble_state',{})
 c.radio_control('wifi',ssid='SBB-ABSENT-BENCH-20261224',password='test-only-password',station=True);pump(c,.2);c.radio_control('stop');pump(c,.5);assert not c.radio_control('status')['enabled'];note('cancel-during-association',capture=capture(c))
 c.radio_control('ble');ready(c,'ble_state',{});c.radio_control('wifi',ssid='SBB-ABSENT-BENCH-20261224',password='test-only-password',station=True);start=time.monotonic();captures=[]
 while time.monotonic()-start<40:
  status=c.radio_control('status');assert status['ble_state']==2 and not v['faults']
  if status['wifi_state']==4:break
  captures.append(capture(c));pump(c,1)
 else:raise AssertionError('Expected native30s association timeout absent')
 note('association-timeout',seconds=time.monotonic()-start,captures=len(captures),status=status)
 c.radio_control('stop');pump(c,.5);start_both(c,{});note('valid-network-recovery',capture=capture(c));assert not v['faults'];v['completed']=True
except BaseException as e:v['error']=repr(e);v['traceback']=traceback.format_exc();raise
finally:
 try:
  c.radio_control('stop');pump(c,.5)
  if loaded:clear_program(c)
  v['final_status']=safe(c);v['boot_after']=int.from_bytes(c.read_setting(2),'little');v['crash_after']=int.from_bytes(c.read_setting(3),'little');v['archive_after']=archive(c)
  assert v['boot_after']==v['boot_before'] and v['crash_after']==v['crash_before'] and v['archive_after']==v['archive_before'];v['cleanup_completed']=True
 except BaseException as e:v['cleanup_error']=repr(e);raise
 finally:c.notify=old;save()
