import json as _guard_json
from pathlib import Path as _GuardPath
_guard_proof=_guard_json.loads((_GuardPath(__file__).resolve().parents[1]/'candidate-install-1/result.json').read_text())
assert _guard_proof['completed'] and _guard_proof['sdk_confirmation_observed'] and _guard_proof['image_sha256']=='e76c50f72159f46d9405937fd9ae696d8acf37d4fb2f2594dd61d2d2b9f88501'
import json,time,sys,hashlib,traceback
from pathlib import Path
r=Path(__file__).resolve().parent;sys.path.insert(0,str(r.parent));from bench_common import *
c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists();proof=json.loads((r.parent/'candidate-install-1/result.json').read_text());assert proof['completed'] and proof['sdk_confirmation_observed']
v={'completed':False,'scope':'Digital block candidate, BOTH radiosREADY, twenty consecutive150000sample1MHz captures; negative outcomes preserved, no frequency/capacity changes','image_sha256':proof['image_sha256'],'cases':[],'faults':[]};loaded=False;old=c.notify
save=lambda:out.write_text(json.dumps(v,indent=2)+'\n')
def observe(m):
 old(m)
 if m.WhichOneof('body')=='fault':v['faults'].append({'code':m.fault.code,'rows':m.fault.rows});save()
prior=json.loads((r.parent/'short/result.json').read_text());assert prior['completed'] and prior['cleanup_completed'] and len(prior['cases'])==3 and all(x['completed'] for x in prior['cases'])
try:
 safe(c);v['boot_before']=int.from_bytes(c.read_setting(2),'little');v['crash_before']=int.from_bytes(c.read_setting(3),'little');v['archive_before']=archive(c);c.notify=observe;v['both_ready']=start_both(c,{});loaded=True;setup_capture(c);v['clock_reference']={'host_monotonic':time.monotonic(),'device_us':int(c.request('ping',expected='pong').time_us)}
 for i in range(20):
  row={'index':i+1,'completed':False};v['cases'].append(row);save()
  try:
   t=time.monotonic();a=c.capture(4,False,1000000,150,pre_percent=0,timeout=30);data=a.pop('data');assert a['samples']==150000 and len(data)==300000;row.update(completed=True,capture={**a,'bytes':len(data),'sha256':hashlib.sha256(data).hexdigest()},seconds=time.monotonic()-t)
  except RuntimeError as e:
   if str(e)!='capture aborted: 0x0f08':raise
   row['error']=str(e);break
  pump(c,.5);assert not v['faults'];rows=c.read_rows();assert rows[2]['mode']==3 and not rows[2]['last_error'];save();print({'candidate_long_digital':i+1,'passed':row['completed']},flush=True)
 v['functional_pass']=len(v['cases'])==20 and all(x['completed'] for x in v['cases']);assert v['functional_pass'],'Long digital sequence incomplete or failed';v['completed']=True
except BaseException as e:v['error']=repr(e);v['traceback']=traceback.format_exc();raise
finally:
 try:
  c.radio_control('stop');pump(c,.5)
  if loaded:clear_program(c)
  v['final_status']=safe(c);v['boot_after']=int.from_bytes(c.read_setting(2),'little');v['crash_after']=int.from_bytes(c.read_setting(3),'little');v['archive_after']=archive(c);assert v['boot_after']==v['boot_before'] and v['crash_after']==v['crash_before'] and v['archive_after']==v['archive_before'];v['cleanup_completed']=True
 except BaseException as e:v['cleanup_error']=repr(e);raise
 finally:c.notify=old;save()
