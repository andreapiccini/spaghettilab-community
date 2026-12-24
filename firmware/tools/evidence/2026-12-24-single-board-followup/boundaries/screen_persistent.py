import json,sys,time,hashlib
from pathlib import Path
r=Path(__file__).resolve().parent;sys.path.insert(0,str(r.parent));from bench_common import *
c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists();v={'completed':False,'scope':'Physical USB exact capture capacities: PSRAM loan prefix boundary and next sample, full public maximum; invalid request recovery; radios OFF','captures':[]};loaded=False
try:
 v['boot']=int.from_bytes(c.read_setting(2),'little');v['crash_before']=int.from_bytes(c.read_setting(3),'little');v['archive_before']=archive(c);safe(c);assert not c.radio_control('status')['enabled'];loaded=True;setup_capture(c)
 for rate,duration in [(245984,1000),(245985,1000),(819200,320)]:
  t=time.monotonic();a=c.capture(4,False,rate,duration,pre_percent=0,timeout=40);raw=a.pop('data');assert a['samples']==rate*duration//1000 and len(raw)==2*a['samples']
  v['captures'].append({**a,'bytes':len(raw),'sha256':hashlib.sha256(raw).hexdigest(),'host_seconds':time.monotonic()-t});out.write_text(json.dumps(v,indent=2)+'\n')
 try:c.request('capture',rows=4,analog=False,rate_hz=1000000,duration_ms=263,trigger_kind=0,trigger_row=0,trigger_level=0,pre_percent=0)
 except RuntimeError as e:
  v['over_capacity_rejection']=str(e);assert 'error 0x0403' in str(e)
 else:raise AssertionError('Over-capacity capture accepted')
 v['adc_after_rejection']=capture(c);clear_program(c);loaded=False;v['final_status']=safe(c)
 v['boot_after']=int.from_bytes(c.read_setting(2),'little');v['crash_after']=int.from_bytes(c.read_setting(3),'little');v['archive_after']=archive(c)
 assert v['boot_after']==v['boot'] and v['crash_after']==v['crash_before'] and v['archive_after']==v['archive_before'];v['completed']=True;print({'capacity_boundaries':True,'samples':[x['samples'] for x in v['captures']]},flush=True)
except BaseException as e:v['error']=repr(e);raise
finally:
 if loaded:
  try:clear_program(c)
  except BaseException as e:v['cleanup_error']=repr(e)
 out.write_text(json.dumps(v,indent=2)+'\n')
