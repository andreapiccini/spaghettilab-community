import json as _clean_json
from pathlib import Path as _CleanPath
_clean=_clean_json.loads((_CleanPath(__file__).resolve().parents[1]/'candidate-install-2/result.json').read_text());assert _clean['completed'] and _clean['sdk_confirmation_observed']
import json as _guard_json
from pathlib import Path as _GuardPath
_guard_proof=_guard_json.loads((_GuardPath(__file__).resolve().parents[1]/'candidate-install-1/result.json').read_text())
assert _guard_proof['completed'] and _guard_proof['sdk_confirmation_observed'] and _guard_proof['image_sha256']=='5078be519ea0ef27d58a687708870ba9f1170537bc2beab5bcfba42fc48cbfc3'
import json,runpy,hashlib
from pathlib import Path
r=Path(__file__).resolve().parent;w=r.parent.parent;c=EXISTING_CLIENT
assert json.loads((r.parent/'tcp-protected/result.json').read_text())['completed'];proof=json.loads((r.parent/'candidate-install-1/result.json').read_text());assert proof['completed'] and proof['sdk_confirmation_observed'];assert str(c.hello().unique_id)=='1'
assets=w/'v1-r2-sustained-delay-2026-12-22';asset=json.loads((assets/'asset-manifest.json').read_text());assert asset['duration_us']==60000000
(r/'provenance.json').write_text(json.dumps({'image_sha256':proof['image_sha256'],'elf_sha256':json.loads((r.parent/'rapid-preflash.json').read_text())['elf_sha256'],'boot':int.from_bytes(c.read_setting(2),'little'),'selection':'mean lateness first; peaks reported separately, historical threshold result preserved','asset':asset},indent=2)+'\n')
import sys;sys.path.insert(0,str(r.parent));from bench_common import start_both,pump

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

start_both(c,{})
try:
 m=runpy.run_path(str(w/'cpu-diagnostic-counters/firmware/tools/vm_delay_sustained.py'));m['run'](c,assets/'sustained.sbp',r/'result.json',expected_uid='1',expected_package_sha256=asset['package_sha256'])
finally:
 c.radio_control('stop');pump(c,.5)
