import json,sys,subprocess,time
from pathlib import Path
r=Path(__file__).resolve().parent;sys.path.insert(0,str(r.parent));from bench_common import *
c=EXISTING_CLIENT;out=r/'controller-result.json';assert not out.exists();v={'completed':False,'scope':'Single controlled watchdog-cause reproduction with RTOS data watchpoint; no firmware edit or new allocation on MCU; preserve watchdog'};watcher=None
save=lambda:out.write_text(json.dumps(v,indent=2)+'\n')
try:
 safe(c);assert not c.radio_control('status')['enabled'];v['boot_before']=int.from_bytes(c.read_setting(2),'little');v['crash_before']=int.from_bytes(c.read_setting(3),'little');assert v['crash_before']<=1,'Only one bounded reproduction allowed, remain belowD17=3; do not clear counters';v['archive_before']=archive(c);v['both_ready']=start_both(c,v)
 with (r/'private-watch.log').open('w') as stream:
  watcher=subprocess.Popen(['/Users/andreapiccini/Documents/Codex/2026-12-12/new-chat/work/venv/bin/python',str(r/'watch.py')],stdout=stream,stderr=subprocess.STDOUT);limit=time.monotonic()+25
  while not (r/'armed.json').exists():
   assert watcher.poll() is None,'Watch observer did not arm; no BLE attempt';pump(c,.1);assert time.monotonic()<limit
 print('Watchpoint armed; BLE PIN<PIN comunicato privatamente> if requested',flush=True);time.sleep(4.2)
 with (r/'private-client.log').open('w') as stream:proc=subprocess.run(['/Users/andreapiccini/Documents/Codex/2026-12-12/new-chat/work/venv/bin/python',str(r/'client.py')],stdout=stream,stderr=subprocess.STDOUT,timeout=170)
 v['client_exit']=proc.returncode
 while watcher.poll() is None:
  try:c.hello();pump(c,1)
  except (RuntimeError,TimeoutError):time.sleep(.5)
 v['watcher_exit']=watcher.returncode;assert watcher.returncode==0;obs=json.loads((r/'watch-result.json').read_text());assert obs['cores_resumed'] and obs['watch_removed'];v['observation']=obs;v['completed']=True;save();print({'watchdog_cause_observation':obs.get('at_fault'),'captured':obs.get('captured',False)},flush=True)
except BaseException as e:v['error']=repr(e);save();raise
finally:
 try:
  if watcher is not None and watcher.poll() is None:
   # The watcher removes its watchpoint/resumes in finally; allow its bounded window.
   watcher.wait(timeout=115)
  for attempt in range(2):
   try:c.hello();v['status_after']=c.status();break
   except (RuntimeError,TimeoutError):
    if attempt:raise
    time.sleep(.5)
  v['boot_after']=int.from_bytes(c.read_setting(2),'little');v['crash_after']=int.from_bytes(c.read_setting(3),'little');v['archive_after']=archive(c);v['radio_after']=c.radio_control('status')
  if v['radio_after']['enabled']:c.radio_control('stop')
  v['final_status']=safe(c);v['cleanup_completed']=True
 except BaseException as e:v['cleanup_error']=repr(e);raise
 finally:save()
