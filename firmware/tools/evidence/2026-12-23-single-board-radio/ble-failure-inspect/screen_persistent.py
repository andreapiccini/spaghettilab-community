import json,sys,struct,hashlib
from pathlib import Path
r=Path(__file__).resolve().parent;sys.path.insert(0,str(r.parent));from bench_common import *
c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists();v={'completed':False,'scope':'Read-only crash evidence after BLE setup, no retry/reset/flash'}
try:
 v['boot']=int.from_bytes(c.read_setting(2),'little');v['crash_counter']=int.from_bytes(c.read_setting(3),'little');v['status']=c.status();v['rows']=c.read_rows();v['radio']=c.radio_control('status');a=c.black_box();raw=a.pop('data');a['data_sha256']=hashlib.sha256(raw).hexdigest();v['archive']=a;(r/'blackbox-records.bin').write_bytes(raw);v['records']=[dict(time_ms=t,message=hex(msg),source=src,level_boot=lb,arg0=x,arg1=y) for t,msg,src,lb,x,y in struct.iter_unpack('<IHBBii',raw)];assert all(x['mode']==0 for x in v['rows']);v['completed']=True;print({'boot':v['boot'],'crash':v['crash_counter'],'archive':a,'radio':v['radio']},flush=True)
finally:out.write_text(json.dumps(v,indent=2)+'\n')
