import json,sys
from pathlib import Path
r=Path(__file__).resolve().parent;sys.path.insert(0,str(r.parent));from bench_common import *
c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists();v={'completed':False,'scope':'Read-only final guard after hour and conditional normal rollback'}
try:
 decision=json.loads((r.parent/'rollback-install/result.json').read_text());assert decision['completed'];v['selected_image']=decision['selected_image'];v['status']=safe(c);v['rows']=c.read_rows();v['uid']=c.hello().unique_id;assert v['uid']==UID;v['boot']=int.from_bytes(c.read_setting(2),'little');v['crash_counter']=int.from_bytes(c.read_setting(3),'little');assert v['crash_counter']==0;v['radio']=c.radio_control('status');assert not v['radio']['enabled'];v['archive']=archive(c);proof=json.loads((r.parent/'candidate-install-1/result.json').read_text());assert v['archive']==proof['archive_before'];v['completed']=True
except BaseException as e:v['error']=repr(e);raise
finally:out.write_text(json.dumps(v,indent=2)+'\n')
