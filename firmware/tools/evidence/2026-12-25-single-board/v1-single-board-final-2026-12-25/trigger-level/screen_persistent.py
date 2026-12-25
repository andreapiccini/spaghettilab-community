import json as _guard_json
from pathlib import Path as _GuardPath
_guard_proof=_guard_json.loads((_GuardPath(__file__).resolve().parents[1]/'candidate-install-1/result.json').read_text())
assert _guard_proof['completed'] and _guard_proof['sdk_confirmation_observed'] and _guard_proof['image_sha256']=='d9668807d86ece34978334d7a367e1dc7e161f174beb5fa40b70496209b49e95'
import json,time,sys,struct,hashlib,traceback
from pathlib import Path
r=Path(__file__).resolve().parent;sys.path.insert(0,str(r.parent));from bench_common import *
c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists();v={'completed':False,'scope':'Digital level trigger and prehistory0/20/50/100percent on observed static input,150000samples/1MHz, both radiosREADY; not edge timing or arbitrary late trigger qualification','cases':[]};loaded=False
try:
 safe(c);v['boot_before']=int.from_bytes(c.read_setting(2),'little');v['archive_before']=archive(c);v['both_ready']=start_both(c,{});loaded=True;setup_capture(c);a=c.capture(4,False,1000000,1,pre_percent=0,timeout=12);words=list(struct.iter_unpack('<H',a['data']));assert all(x[0]==words[0][0] for x in words),'Fixture is not static';kind=3 if words[0][0]&4 else 4;v['observed_level']=bool(words[0][0]&4)
 for pre in (0,20,50,100):
  a=c.capture(4,False,1000000,150,trigger_kind=kind,trigger_row=2,pre_percent=pre,timeout=30);data=a.pop('data');assert a['samples']==150000 and len(data)==300000 and a['trigger_sample']==150000*pre//100;v['cases'].append(dict(pre_percent=pre,completed=True,capture={**a,'bytes':len(data),'sha256':hashlib.sha256(data).hexdigest()}));out.write_text(json.dumps(v,indent=2)+'\n')
 v['completed']=True
except BaseException as e:v['error']=repr(e);v['traceback']=traceback.format_exc();raise
finally:
 try:
  c.radio_control('stop');pump(c,.5)
  if loaded:clear_program(c)
  v['final_status']=safe(c);v['boot_after']=int.from_bytes(c.read_setting(2),'little');v['archive_after']=archive(c);assert v['boot_after']==v['boot_before'] and v['archive_after']==v['archive_before'];v['cleanup_completed']=True
 finally:out.write_text(json.dumps(v,indent=2)+'\n')
