import json,sys,time
from pathlib import Path
r=Path(__file__).resolve().parent;sys.path.insert(0,str(r.parent));from bench_common import *
c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists();v={'completed':False,'scope':'Three active digital captures cancelled through ordinary Stop/Delete, followed by new acquisition; no simulated failures','cycles':[]};loaded=False
try:
 v['boot']=int.from_bytes(c.read_setting(2),'little');v['archive_before']=archive(c);safe(c);assert not c.radio_control('status')['enabled']
 for n in range(3):
  loaded=True;setup_capture(c)
  t=time.monotonic();c.request('capture',rows=4,analog=False,rate_hz=10000,duration_ms=1500,trigger_kind=0,trigger_row=0,trigger_level=0,pre_percent=0)
  ack=time.monotonic();pump(c,.05);stop=time.monotonic();assert stop-t<1.5,'Host too slow to establish active cancellation'
  clear_program(c);loaded=False;v['cycles'].append({'cycle':n,'ack_seconds':ack-t,'stop_requested_seconds':stop-t,'clean_seconds':time.monotonic()-stop,'status':safe(c)});out.write_text(json.dumps(v,indent=2)+'\n')
 loaded=True;setup_capture(c);v['adc_after_cancel']=capture(c)
 a=c.capture(4,False,1000000,1,pre_percent=0,timeout=12);v['digital_after_cancel']={k:x for k,x in a.items() if k!='data'};assert len(a['data'])==2000
 clear_program(c);loaded=False;v['final_status']=safe(c);v['boot_after']=int.from_bytes(c.read_setting(2),'little');v['archive_after']=archive(c)
 assert v['boot_after']==v['boot'] and v['archive_after']==v['archive_before'];v['completed']=True;print({'active_cancel_cycles':3,'adc_and_digital_reuse':True},flush=True)
except BaseException as e:v['error']=repr(e);raise
finally:
 if loaded:
  try:clear_program(c)
  except BaseException as e:v['cleanup_error']=repr(e)
 out.write_text(json.dumps(v,indent=2)+'\n')
