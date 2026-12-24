import json,sys,time
from pathlib import Path
r=Path(__file__).resolve().parent;sys.path.insert(0,str(r.parent));from bench_common import *
c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists();v={'completed':False,'scope':'Read-only cleanup verification after rejected malformed OTA; no reset or flash','observations':[]}
try:
 t=time.monotonic()
 while True:
  s=c.status();v['observations'].append({'seconds':time.monotonic()-t,'status':s});out.write_text(json.dumps(v,indent=2)+'\n')
  if s['board_mode']==1:break
  assert time.monotonic()-t<15,'Update release did not finish in15s';pump(c,.5)
 v['final_status']=safe(c);v['boot']=int.from_bytes(c.read_setting(2),'little');v['crash']=int.from_bytes(c.read_setting(3),'little');v['archive']=archive(c);v['radio']=c.radio_control('status');v['completed']=True
except BaseException as e:v['error']=repr(e);raise
finally:out.write_text(json.dumps(v,indent=2)+'\n')
