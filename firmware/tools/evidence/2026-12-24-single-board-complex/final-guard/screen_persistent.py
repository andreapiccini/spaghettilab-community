import json,sys,time
from pathlib import Path
r=Path(__file__).resolve().parent;sys.path.insert(0,str(r.parent));from bench_common import *
c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists();v={'completed':False,'scope':'Read-only final guard after autonomous stability campaign, no reset/flash/provisioning'}
try:
 v['uid']=c.hello().unique_id;assert v['uid']==UID;v['status']=safe(c);v['rows']=c.read_rows();v['boot']=int.from_bytes(c.read_setting(2),'little');v['crash_counter']=int.from_bytes(c.read_setting(3),'little');v['archive']=archive(c);v['radio']=c.radio_control('status');assert not v['radio']['enabled']
 proof=json.loads((r.parent/'graph/result.json').read_text());assert v['boot']==proof['boot'] and v['crash_counter']==proof['crash_before'] and v['archive']==proof['archive_before'];pump(c,3);v['completed']=True
except BaseException as e:v['error']=repr(e);raise
finally:out.write_text(json.dumps(v,indent=2)+'\n')
