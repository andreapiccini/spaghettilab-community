import json,sys,time,hashlib
from pathlib import Path
r=Path(__file__).resolve().parent;sys.path.insert(0,str(r));from bench_common import *
c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists()
v={'completed':False,'scope':'Physical USB repeated alternating digital/ADC, 60s minimum, radios OFF; no external waveform accuracy claim','captures':[]};loaded=False
try:
 v['boot']=int.from_bytes(c.read_setting(2),'little');v['archive_before']=archive(c);v['radio']=c.radio_control('status');assert not v['radio']['enabled'];safe(c)
 loaded=True;setup_capture(c);start=time.monotonic();n=0
 while time.monotonic()-start<60:
  analog=bool(n%2);rate=10000 if analog else 1000000;duration=10 if analog else 1
  a=c.capture(4,analog,rate,duration,pre_percent=0,timeout=12);raw=a.pop('data')
  assert a['samples']==rate*duration//1000 and len(raw)==2*a['samples']
  v['captures'].append({**a,'bytes':len(raw),'sha256':hashlib.sha256(raw).hexdigest()});n+=1
  pump(c,.15);out.write_text(json.dumps(v,indent=2)+'\n')
 v['elapsed']=time.monotonic()-start;clear_program(c);loaded=False
 v['final_status']=safe(c);v['boot_after']=int.from_bytes(c.read_setting(2),'little');v['archive_after']=archive(c)
 assert v['boot_after']==v['boot'] and v['archive_after']==v['archive_before']
 v['completed']=True;print({'captures':n,'elapsed':v['elapsed'],'completed':True},flush=True)
except BaseException as e:v['error']=repr(e);raise
finally:
 if loaded:
  try:clear_program(c)
  except BaseException as e:v['cleanup_error']=repr(e)
 out.write_text(json.dumps(v,indent=2)+'\n')
