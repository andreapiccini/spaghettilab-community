import json as _guard_json
from pathlib import Path as _GuardPath
_guard_proof=_guard_json.loads((_GuardPath(__file__).resolve().parents[1]/'candidate-install-1/result.json').read_text())
assert _guard_proof['completed'] and _guard_proof['sdk_confirmation_observed'] and _guard_proof['image_sha256']=='5078be519ea0ef27d58a687708870ba9f1170537bc2beab5bcfba42fc48cbfc3'
import json,time,sys,subprocess,traceback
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

c=EXISTING_CLIENT;out=r/'controller-result.json';assert not out.exists();v={'completed':False,'scope':'RAM allocator and task stack-fill metadata after functional cases; rowsFREE, both radioREADY, no active capture, no timing claims from debugger window'}
assert json.loads((r.parent/'radio-negative-retry/result.json').read_text())['completed']
try:
 safe(c);v['ready']=start_both(c,{});v['boot_before']=int.from_bytes(c.read_setting(2),'little');v['crash_before']=int.from_bytes(c.read_setting(3),'little');v['archive_before']=archive(c);pump(c,1)
 with (r/'private-probe.log').open('w') as stream:
  child=subprocess.Popen([sys.executable,str(r/'probe.py')],stdout=stream,stderr=subprocess.STDOUT);limit=time.monotonic()+45
  while child.poll() is None:
   if time.monotonic()>limit:child.terminate();child.wait(timeout=5);raise TimeoutError('metadata probe')
   c.keepalive();c.receive()
 assert child.returncode==0,'Metadata probe failed; no data window was interrupted';v['probe']=json.loads((r/'result.json').read_text());assert v['probe']['completed'] and v['probe']['cores_resumed'];v['completed']=True
except BaseException as e:v['error']=repr(e);v['traceback']=traceback.format_exc();raise
finally:
 try:
  c.radio_control('stop');pump(c,.5);v['final_status']=safe(c);v['boot_after']=int.from_bytes(c.read_setting(2),'little');v['crash_after']=int.from_bytes(c.read_setting(3),'little');v['archive_after']=archive(c)
  assert v['boot_after']==v['boot_before'] and v['crash_after']==v['crash_before'] and v['archive_after']==v['archive_before'];v['cleanup_completed']=True
 except BaseException as e:v['cleanup_error']=repr(e);raise
 finally:out.write_text(json.dumps(v,indent=2)+'\n')
