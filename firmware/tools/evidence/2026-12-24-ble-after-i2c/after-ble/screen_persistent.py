import json,subprocess,time
from pathlib import Path
r=Path(__file__).resolve().parent;c=EXISTING_CLIENT;out=r/'controller-result.json';assert not out.exists();v={'completed':False}
try:
 v['status']=c.status();v['rows']=c.read_rows();v['radio']=c.radio_control('status');assert v['status']['program_state']==0 and not v['status']['running'] and not v['radio']['enabled'];assert all(x['mode']==0 for x in v['rows']);v['boot']=int.from_bytes(c.read_setting(2),'little');assert v['boot']>=448
 with (r/'private-probe.log').open('w') as stream:
  p=subprocess.Popen(['/Users/andreapiccini/Documents/Codex/2026-12-12/new-chat/work/venv/bin/python',str(r/'probe.py')],stdout=stream,stderr=subprocess.STDOUT);limit=time.monotonic()+30
  while p.poll() is None:
   assert time.monotonic()<limit;c.keepalive();c.receive()
 assert p.returncode==0;v['probe']=json.loads((r/'result.json').read_text());assert v['probe']['completed'] and v['probe']['cores_resumed'];v['completed']=True
except BaseException as e:v['error']=repr(e);raise
finally:
 try:c.radio_control('stop')
 except BaseException as e:v['radio_cleanup_error']=repr(e)
 out.write_text(json.dumps(v,indent=2)+'\n')
