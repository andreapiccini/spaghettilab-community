import json,sys,time,hashlib
from pathlib import Path
r=Path(__file__).resolve().parent;sys.path.insert(0,str(r.parent));from bench_common import *
c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists();v={'completed':False,'scope':'Physical VM verifier control-flow128/512 branch joins and CALL/RET, Wi-Fi+BLE READY; reject conflicting global types while retaining committed artifact; no outputs or firmware edits','programs':[]};loaded=False
try:
 safe(c);v['boot']=int.from_bytes(c.read_setting(2),'little');v['crash_before']=int.from_bytes(c.read_setting(3),'little');v['archive_before']=archive(c);v['radios']=start_both(c,{})
 for count in (128,512):
  asset=r/f'graph-{count}.sbp';item={'joins':count,'bytes':asset.stat().st_size,'sha256':hashlib.sha256(asset.read_bytes()).hexdigest()};v['programs'].append(item);loaded=True;out.write_text(json.dumps(v,indent=2)+'\n')
  t=time.monotonic();c.load(asset);item['load_verify_seconds']=time.monotonic()-t;c.request('start',timeout=12);pump(c,1);snap=c.read_variables(0);item['snapshot']=snap;assert snap['state']==5 and not snap['error_code'] and snap['locals'][0]==count,snap
  active=c.read_setting(0x51)
  try:c.load(r/'invalid-global.sbp')
  except RuntimeError as e:item['invalid_global_rejected']=str(e);assert '0x0904' in str(e),repr(e)
  else:raise AssertionError('Conflicting global types accepted')
  assert c.read_setting(0x51)==active;assert c.read_variables(0)['locals'][0]==count;item['committed_artifact_preserved']=True
  clear_program(c);loaded=False;item['completed']=True;out.write_text(json.dumps(v,indent=2)+'\n')
 c.radio_control('stop');pump(c,.5);v['final_status']=safe(c);v['boot_after']=int.from_bytes(c.read_setting(2),'little');v['crash_after']=int.from_bytes(c.read_setting(3),'little');v['archive_after']=archive(c)
 assert v['boot_after']==v['boot'] and v['crash_after']==v['crash_before'] and v['archive_after']==v['archive_before'];v['completed']=True;print({'complex_graphs':True,'joins':[128,512]},flush=True)
except BaseException as e:v['error']=repr(e);raise
finally:
 if loaded:
  try:clear_program(c)
  except BaseException as e:v['cleanup_error']=repr(e)
 try:c.radio_control('stop');pump(c,.5)
 except BaseException as e:v['radio_cleanup_error']=repr(e)
 out.write_text(json.dumps(v,indent=2)+'\n')
