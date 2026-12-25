import json,time,sys,struct,traceback
from pathlib import Path
r=Path(__file__).resolve().parent;sys.path.insert(0,str(r.parent));from bench_common import *
proof=json.loads((r.parent/'candidate-install-1/result.json').read_text());assert proof['completed'] and proof['sdk_confirmation_observed'] and proof['image_sha256']=='3b5aefebb147ecbf5540c0afb0512383aab5c24a0d77ad381702b3ced36ce7d1'
c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists();v={'completed':False,'scope':'Same static absent level, digital1MHz150000windowpre50 held3s; control with radioOFF and bothREADY, explicitcancel and reuse, no external waveform','cases':[],'faults':[]};loaded=False;armed=0;cancelling=False;old=c.notify
save=lambda:out.write_text(json.dumps(v,indent=2)+'\n')
def observe(m):
 old(m)
 if m.WhichOneof('body')=='fault':v['faults'].append({'code':m.fault.code,'rows':m.fault.rows})
 if armed and m.request_id==armed and not cancelling:
  if m.WhichOneof('body')=='samples':raise RuntimeError('Static fixture unexpectedly triggered')
  if m.WhichOneof('body')=='result' and m.result.error:
   v['cases'][-1]['capture_error']=m.result.error;raise RuntimeError('Armed capture aborted: '+hex(m.result.error))
try:
 safe(c);v['boot_before']=int.from_bytes(c.read_setting(2),'little');v['archive_before']=archive(c);c.notify=observe
 for both in [False,True]:
  row={'both_ready':both,'completed':False};v['cases'].append(row);c.radio_control('stop');pump(c,1)
  if both:row['radio']=start_both(c,{})
  loaded=True;setup_capture(c);a=c.capture(4,False,1000000,1,pre_percent=0,timeout=12);words=list(struct.iter_unpack('<H',a['data']));assert all(x[0]==words[0][0] for x in words);kind=4 if words[0][0]&4 else 3
  c.request('capture',rows=4,analog=False,rate_hz=1000000,duration_ms=150,trigger_kind=kind,trigger_row=2,trigger_level=0,pre_percent=50);armed=c.last_reply_id;start=time.monotonic();pump(c,3);row['armed_seconds']=time.monotonic()-start;assert not v['faults'];cancelling=True;clear_program(c);loaded=False;armed=0;cancelling=False;loaded=True;setup_capture(c);a=c.capture(4,False,1000000,15,pre_percent=0,timeout=12);assert a['samples']==15000 and len(a['data'])==30000;clear_program(c);loaded=False;row['completed']=True;save();print({'armed3s_pass':True,'both':both},flush=True)
 v['completed']=True
except BaseException as e:v['error']=repr(e);v['traceback']=traceback.format_exc();raise
finally:
 try:
  cancelling=True
  if loaded:clear_program(c)
  c.radio_control('stop');pump(c,.5);v['final_status']=safe(c);v['boot_after']=int.from_bytes(c.read_setting(2),'little');v['archive_after']=archive(c);assert v['boot_after']==v['boot_before'] and v['archive_after']==v['archive_before'];v['cleanup_completed']=True
 finally:c.notify=old;save()
