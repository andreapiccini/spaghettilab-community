import json,sys
from pathlib import Path
r=Path(__file__).resolve().parent;sys.path.insert(0,str(r.parent));from bench_common import *
c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists();v={'completed':False}
try:
 a=json.loads((r.parent/'ble-data/controller-result.json').read_text());q=json.loads((r.parent/'after-ble/result.json').read_text());assert a['completed'] and a['cleanup_completed'] and q['completed'] and q['retry_words'][0]==0
 v['uid']=c.hello().unique_id;assert v['uid']==UID;v['status']=safe(c);v['rows']=c.read_rows();v['radio']=c.radio_control('status');assert not v['radio']['enabled'];v['boot']=int.from_bytes(c.read_setting(2),'little');v['crash_counter']=int.from_bytes(c.read_setting(3),'little');v['archive']=archive(c);assert v['boot']==a['boot_before'] and v['crash_counter']==a['crash_before'] and v['archive']==a['archive_before'];v['completed']=True
except BaseException as e:v['error']=repr(e);raise
finally:out.write_text(json.dumps(v,indent=2)+'\n')
