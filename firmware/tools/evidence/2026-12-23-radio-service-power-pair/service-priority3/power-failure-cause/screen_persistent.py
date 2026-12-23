import json,sys,time,subprocess
from pathlib import Path
r=Path(__file__).resolve().parent;sys.path.insert(0,str(r.parent));from bench_common import *
c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists();v={'completed':False,'scope':'Power failure diagnostic with both radios enabled, no VM or row active; one bounded read-only hardware breakpoint, no firmware/protection changes'};proc=None
try:
 safe(c);v['boot_before']=int.from_bytes(c.read_setting(2),'little');v['archive_before']=archive(c);v['both_ready']=start_both(c,v)
 with (r/'private-watch.log').open('w') as stream:
  proc=subprocess.Popen(['/Users/andreapiccini/Documents/Codex/2026-12-12/new-chat/work/venv/bin/python',str(r/'watch.py')],stdout=stream,stderr=subprocess.STDOUT)
  until=time.monotonic()+85
  while proc.poll() is None:
   assert time.monotonic()<until,'Diagnostic process exceeded bounded window';pump(c,.2)
 v['watch_exit']=proc.returncode;assert proc.returncode==0,(r/'private-watch.log').read_text()[-1200:];v['capture']=json.loads((r/'watch-result.json').read_text());v['completed']=True
finally:
 if proc is not None and proc.poll() is None:proc.terminate();proc.wait(timeout=10)
 c.hello();v['stop_radio']=c.radio_control('stop');pump(c,.5);v['status_final']=safe(c);v['boot_after']=int.from_bytes(c.read_setting(2),'little');v['archive_after']=archive(c);assert v['boot_before']==v['boot_after'] and v['archive_before']==v['archive_after'];v['cleanup_completed']=True;out.write_text(json.dumps(v,indent=2)+'\n')
