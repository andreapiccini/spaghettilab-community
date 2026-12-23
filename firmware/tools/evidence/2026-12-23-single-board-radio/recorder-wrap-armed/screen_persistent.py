import json,sys,time,struct,hashlib
from pathlib import Path
r=Path(__file__).resolve().parent;sys.path.insert(0,str(r.parent));from bench_common import *
c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists();v={'completed':False,'scope':'Physical recorder full43690-record ring wrap with16selected signals and alternating selection indices0/15, timestamp/value precision and cursor;50000publications, no physical outputs'};loaded=False;recording=False
save=lambda:out.write_text(json.dumps(v,indent=2)+'\n')
try:
 safe(c);assert not c.radio_control('status')['enabled'];v['boot_before']=int.from_bytes(c.read_setting(2),'little');v['archive_before']=archive(c);v['package_sha256']=hashlib.sha256((r/'pair.sbp').read_bytes()).hexdigest();c.load(r/'pair.sbp');loaded=True;selected=[0xfe00]+[0xfd00+i for i in range(1,15)]+[0xff0f];c.request('start',timeout=12);ack=c.debug_control('pause',0);c.wait_stopped(0,after=ack.position,timeout=5,reason=2);v['before_arm']=c.read_variables(0);assert v['before_arm']['locals'][0]==0,v['before_arm'];c.recorder(selected,duration_s=0);recording=True;c.debug_control('resume',0);started=time.monotonic();limit=started+60
 while True:
  pump(c,.5);status=c.status()
  if not status['running']:
   snap=c.read_variables(0);assert snap['state']==5 and not snap['error_code'];break
  assert time.monotonic()<limit
 assert snap['locals'][0]==25000 and not snap['error_code'],snap;v['generation_seconds']=time.monotonic()-started;v['snapshot']={k:x for k,x in snap.items() if k!='globals'};c.recorder(start=False);recording=False;trace=c.read_recorder(timeout=60);raw=trace.pop('data');(r/'records.bin').write_bytes(raw);v['trace']={**trace,'bytes':len(raw),'sha256':hashlib.sha256(raw).hexdigest()};assert trace['records']==43690 and trace['first_index']==6310,(trace,len(raw));assert trace['networks']==[0xfe00,0xff0f],trace
 decoded=list(struct.iter_unpack('<IHHI',raw));v['boundary_records']={'first':decoded[:4],'last':decoded[-4:]};assert len(decoded)==43690
 for pos,(stamp,net,reserved,value) in enumerate(decoded):
  absolute=6310+pos;assert net==(0xfe00 if absolute%2==0 else 0xff0f) and not reserved and value==absolute//2,(pos,net,value)
  if pos:assert ((stamp-decoded[pos-1][0])&0xffffffff)<0x80000000
 suffix=c.read_recorder(from_index=49983,timeout=12);data=suffix.pop('data');assert suffix['records']==17 and suffix['first_index']==49983 and data==raw[-17*12:];v['cursor_suffix']={**suffix,'sha256':hashlib.sha256(data).hexdigest()};v['functional_pass']=v['completed']=True;print({'recorder_ring_pass':True,'generated':50000,'retained':43690,'first':6310,'selected':16,'indices':[0,15]},flush=True)
except BaseException as e:v['error']=repr(e);raise
finally:
 try:
  if recording:c.recorder(start=False)
  if loaded:clear_program(c)
  v['boot_after']=int.from_bytes(c.read_setting(2),'little');v['archive_after']=archive(c);assert v['boot_after']==v['boot_before'] and v['archive_after']==v['archive_before'];v['cleanup_completed']=True
 except BaseException as e:v['cleanup_error']=repr(e);raise
 finally:save()
