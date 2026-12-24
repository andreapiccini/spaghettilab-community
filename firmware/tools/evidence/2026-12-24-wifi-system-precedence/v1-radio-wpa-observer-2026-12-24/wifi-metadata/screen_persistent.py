import json,time,sys,subprocess,traceback
from pathlib import Path
r=Path(__file__).resolve().parent;sys.path.insert(0,str(r.parent))
from bench_common import *
c=EXISTING_CLIENT;out=r/'controller-result.json';assert not out.exists()
v={'completed':False,'scope':'Preserve latched fault and inspect exact-image Power/Safety metadata; no recovery, reset, deploy or energized output'}
def save():out.write_text(json.dumps(v,indent=2)+'\n')
try:
 v['status']=c.status();v['rows']=c.read_rows();v['radio']=c.radio_control('status')
 assert v['status']['program_state']==0 and not v['status']['running'] and not v['radio']['enabled']
 assert all(x['mode']==0 for x in v['rows'])
 v['boot']=int.from_bytes(c.read_setting(2),'little');v['crash']=int.from_bytes(c.read_setting(3),'little');v['archive']=archive(c);save()
 with (r/'private-probe.log').open('w') as stream:
  child=subprocess.Popen([sys.executable,str(r/'probe.py')],stdout=stream,stderr=subprocess.STDOUT)
  while child.poll() is None:c.keepalive();c.receive()
 assert child.returncode==0,'Read-only fault probe failed'
 v['probe']=json.loads((r/'result.json').read_text());assert v['probe']['completed'] and v['probe']['cores_resumed']
 v['final_status']=c.status();v['final_rows']=c.read_rows();v['completed']=True
except BaseException as e:v['error']=repr(e);v['traceback']=traceback.format_exc();raise
finally:save()
