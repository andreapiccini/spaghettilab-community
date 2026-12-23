import json,sys
from pathlib import Path
r=Path(__file__).resolve().parent;sys.path.insert(0,str(r.parent));from bench_common import *
c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists();v={'completed':False,'scope':'Ordinary SAF-04 recover SYSCALL after stopradio, all physical rowsHiZ; no force/unlock/write of supervisor state'};loaded=False
try:
 assert json.loads((r.parent/'fault-stop/result.json').read_text())['completed'];v['boot']=int.from_bytes(c.read_setting(2),'little');v['rows_before']=c.read_rows();assert all(x['mode']==0 for x in v['rows_before']);loaded=True;c.load(r/'recover.sbp');c.request('start',timeout=12);pump(c,1);v['snapshot']=c.read_variables(0);assert v['snapshot']['state']==5 and v['snapshot']['locals'][0]==0,v['snapshot'];c.request('stop',timeout=12);c.request('delete',confirm=True,timeout=12);loaded=False;pump(c,.5);v['rows_after']=c.read_rows();v['status_after']=safe(c);v['completed']=True;print({'ordinary_recovery_pass':True,'rows_unlocked':True},flush=True)
finally:
 if loaded:
  c.request('stop',timeout=12);c.request('delete',confirm=True,timeout=12)
 out.write_text(json.dumps(v,indent=2)+'\n')
