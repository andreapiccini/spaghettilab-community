import json,sys,time
from pathlib import Path
r=Path(__file__).resolve().parent;sys.path.insert(0,str(r.parent));from bench_common import *
c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists();v={'completed':False,'scope':'Physical60s USB ADC input active, radiosOFF, same1000sample captures as failed TCP case; no RF or external load','samples':[],'captures':[]};loaded=False
save=lambda:out.write_text(json.dumps(v,indent=2)+'\n')
try:
 assert json.loads((r.parent/'recovery/result.json').read_text())['completed'];safe(c);assert not c.radio_control('status')['enabled'];v['boot_before']=int.from_bytes(c.read_setting(2),'little');v['archive_before']=archive(c);loaded=True;v['program_status']=setup_capture(c);start=time.monotonic();next_sample=start;capture_times=[5,25,45]
 while time.monotonic()-start<60:
  c.keepalive();c.receive();elapsed=time.monotonic()-start
  if capture_times and elapsed>=capture_times[0]:capture_times.pop(0);v['captures'].append(capture(c));save()
  if time.monotonic()>=next_sample:
   s=c.status();rows=c.read_rows();v['samples'].append({'host_s':time.monotonic()-start,'status':s,'adc_row':rows[2]});save();assert rows[2]['mode']==3 and rows[2]['state']==2 and not rows[2]['last_error'],rows[2];next_sample=time.monotonic()+1
 v['seconds']=time.monotonic()-start;v['functional_pass']=len(v['captures'])==3;assert v['functional_pass'];v['completed']=True;print({'USB_ADC_60s_pass':True,'captures':len(v['captures'])},flush=True)
except BaseException as e:v['error']=repr(e);raise
finally:
 try:
  if loaded:c.request('stop',timeout=12);c.request('delete',confirm=True,timeout=12);pump(c,.5)
  v['boot_after']=int.from_bytes(c.read_setting(2),'little');v['archive_after']=archive(c);v['rows_after']=c.read_rows();assert all(x['mode']==0 for x in v['rows_after']);v['cleanup_completed']=True
 except BaseException as e:v['cleanup_error']=repr(e);raise
 finally:save()
