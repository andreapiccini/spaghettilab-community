import json,sys
from pathlib import Path
r=Path(__file__).resolve().parent;sys.path.insert(0,str(r.parent));from bench_common import *
c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists();v={'completed':False,'scope':'Stop radios after row safety fault; preserve diagnostics and locked state, no reset or forced unlock'}
try:
 v['status_before']=c.status();v['rows_before']=c.read_rows();v['archive']=archive(c);v['boot']=int.from_bytes(c.read_setting(2),'little');v['stop_reply']=c.radio_control('stop');pump(c,1);v['rows_after']=c.read_rows();v['status_after']=c.status();assert all(x['mode']==0 for x in v['rows_after']);assert not c.radio_control('status')['enabled'];v['completed']=True;print({'radio_stopped':True,'rows_isolated':True,'locked':[x['row'] for x in v['rows_after'] if x['state']==3]},flush=True)
finally:out.write_text(json.dumps(v,indent=2)+'\n')
