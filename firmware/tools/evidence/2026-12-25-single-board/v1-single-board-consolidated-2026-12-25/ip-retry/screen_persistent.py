import json as _guard_json
from pathlib import Path as _GuardPath
_guard_proof=_guard_json.loads((_GuardPath(__file__).resolve().parents[1]/'candidate-install-1/result.json').read_text())
assert _guard_proof['completed'] and _guard_proof['sdk_confirmation_observed'] and _guard_proof['image_sha256']=='e76c50f72159f46d9405937fd9ae696d8acf37d4fb2f2594dd61d2d2b9f88501'
import json,sys,subprocess,time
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

c=EXISTING_CLIENT;out=r/'controller-result.json';assert not out.exists();v={'completed':False,'scope':'Refresh exact board netifIP after DHCP, metadata only, no scan or payload reads'}
try:
 assert json.loads((r.parent/'limits/result.json').read_text())['completed'];safe(c);v['ready']=start_both(c,{})
 with (r/'private-probe.log').open('w') as stream:
  child=subprocess.Popen([sys.executable,str(r/'probe.py')],stdout=stream,stderr=subprocess.STDOUT);limit=time.monotonic()+30
  while child.poll() is None:
   assert time.monotonic()<limit;c.keepalive();c.receive()
 assert child.returncode==0;v['probe']=json.loads((r/'result.json').read_text());assert v['probe']['completed'] and v['probe']['cores_resumed'];v['completed']=True
finally:
 c.radio_control('stop');pump(c,.5);v['final_status']=safe(c);v['cleanup_completed']=True;out.write_text(json.dumps(v,indent=2)+'\n')
