import json,time,sys,traceback
from pathlib import Path
r=Path(__file__).resolve().parent;sys.path.insert(0,str(r.parent))
from bench_common import *
c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists()
v={'completed':False,'scope':'Existing SAF-04 recover syscall after saved fault metadata; no threshold, protection, firmware or diagnostic-history erasure. Only previous ADC input used; no energized outputs'}
def save():out.write_text(json.dumps(v,indent=2)+'\n')
try:
 proof=json.loads((r.parent/'fault-readonly/controller-result.json').read_text());assert proof['completed'] and proof['probe']['cores_resumed']
 assert all(x['mode']==0 for x in c.read_rows()) and not c.radio_control('status')['enabled']
 v['boot_before']=int.from_bytes(c.read_setting(2),'little');v['crash_before']=int.from_bytes(c.read_setting(3),'little')
 c.load(r/'recover.sbp');c.request('start',timeout=15);pump(c,.5)
 snap=c.read_variables(0);v['snapshot']=snap;assert snap['state']==5 and not snap['error_code'] and snap['locals'][0]==0
 c.request('stop',timeout=12);c.request('delete',confirm=True,timeout=12);pump(c,1)
 v['final_status']=safe(c);v['boot_after']=int.from_bytes(c.read_setting(2),'little');v['crash_after']=int.from_bytes(c.read_setting(3),'little')
 assert v['boot_after']==v['boot_before'] and v['crash_after']==v['crash_before']
 v['cleanup_completed']=True;v['completed']=True
except BaseException as e:v['error']=repr(e);v['traceback']=traceback.format_exc();raise
finally:save()
