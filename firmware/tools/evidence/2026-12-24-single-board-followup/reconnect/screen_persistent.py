import json,sys,time
from pathlib import Path
r=Path(__file__).resolve().parent;sys.path.insert(0,str(r.parent));from bench_common import *
c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists();v={'completed':False,'scope':'New ordinary USB Hello/session during active1500ms digital capture, same physical cable; not physical disconnect, no reset/deploy/VM Start caused by Hello','cycles':[]};loaded=False
try:
 safe(c);assert not c.radio_control('status')['enabled'];v['boot']=int.from_bytes(c.read_setting(2),'little');v['crash_before']=int.from_bytes(c.read_setting(3),'little');v['archive_before']=archive(c)
 for n in range(3):
  loaded=True;setup_capture(c);t=time.monotonic();c.request('capture',rows=4,analog=False,rate_hz=10000,duration_ms=1500,trigger_kind=0,trigger_row=0,trigger_level=0,pre_percent=0);old_capture_request=c.last_reply_id;pump(c,.05)
  assert time.monotonic()-t<1.5;uid=c.hello().unique_id;assert uid==UID;pump(c,.3)
  v['cycles'].append({'cycle':n,'old_capture_request':old_capture_request,'status_after_new_hello':c.status(),'boot_after_new_hello':int.from_bytes(c.read_setting(2),'little')});clear_program(c);loaded=False;out.write_text(json.dumps(v,indent=2)+'\n')
 loaded=True;setup_capture(c);a=c.capture(4,False,1000000,1,pre_percent=0,timeout=12);assert len(a['data'])==2000;v['new_capture_samples']=a['samples'];v['new_adc']=capture(c);clear_program(c);loaded=False
 v['final_status']=safe(c);v['boot_after']=int.from_bytes(c.read_setting(2),'little');v['crash_after']=int.from_bytes(c.read_setting(3),'little');v['archive_after']=archive(c)
 assert v['boot_after']==v['boot'] and v['crash_after']==v['crash_before'] and v['archive_after']==v['archive_before'];v['completed']=True;print({'logical_reconnect_cycles':3,'new_digital_and_adc':True},flush=True)
except BaseException as e:v['error']=repr(e);raise
finally:
 if loaded:
  try:clear_program(c)
  except BaseException as e:v['cleanup_error']=repr(e)
 out.write_text(json.dumps(v,indent=2)+'\n')
