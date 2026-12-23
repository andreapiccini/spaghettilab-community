import json,time,hashlib
from pathlib import Path
r=Path(__file__).resolve().parent;w=r.parent.parent;c=EXISTING_CLIENT
out=r/'result.json';assert not out.exists()
v={'completed':False,'scope':'Physical analog DMA capture through ordinary Flow on USB-only board; count/protocol/reuse, no voltage accuracy or electrical rate qualification','captures':[]};loaded=False
p=w/'v1-runtime-r2-2026-12-21/off/test/programs/capture_fixture.sbp'
def save():out.write_text(json.dumps(v,indent=2)+'\n')
def wait(seconds):
 until=time.monotonic()+seconds
 while time.monotonic()<until:c.keepalive();c.receive()
def safe():
 s=c.status();rows=c.read_rows();assert s['program_state']==0 and s['board_mode']==1 and not s['running'],s
 assert len(rows)==16 and all(x['mode']==0 and x['state']==0 and not x['last_error'] for x in rows),rows
 return s
def archive():
 a=c.black_box();raw=a.pop('data');a['data_sha256']=hashlib.sha256(raw).hexdigest();return a
try:
 assert hashlib.sha256(p.read_bytes()).hexdigest()=='fa26452afbbaeac1bec0601dba000c62ef99eab5ac7b161713d1cbd462fce40e'
 assert str(c.hello().unique_id)=='30962499065124';v['initial_status']=safe()
 proof=json.loads((r.parent/'candidate-install-1/result.json').read_text());assert proof['completed'];v['image_sha256']=proof['image_sha256']
 v['boot_before']=int.from_bytes(c.read_setting(2),'little');assert v['boot_before']==proof['boot_count_before_upload']+1
 v['archive_before']=archive();v['crash_counter_before']=int.from_bytes(c.read_setting(3),'little');assert c.read_setting(0x30)==bytes([2]*32)
 v['package_sha256']='fa26452afbbaeac1bec0601dba000c62ef99eab5ac7b161713d1cbd462fce40e';c.load(p);loaded=True;c.request('start',timeout=12);wait(.5)
 snap=c.read_variables(0);v['setup']={k:x for k,x in snap.items() if k!='globals'};assert snap['state']==5 and snap['locals'][0]==0 and not snap['error_code'],snap
 v['rows_during']=c.read_rows();assert v['rows_during'][2]['mode']==3 and not v['rows_during'][2]['last_error'];save()
 for duration in [100,100,1000,100]:
  started=time.monotonic();result=c.capture(1<<2,True,10000,duration,pre_percent=0,timeout=12)
  raw=result.pop('data');assert result['samples']==duration*10 and len(raw)==duration*20
  v['captures'].append({**result,'bytes':len(raw),'data_sha256':hashlib.sha256(raw).hexdigest(),'host_elapsed_s':time.monotonic()-started});save();wait(.2)
 v['completed']=True;print({'analog_capture':'passed','captures':len(v['captures']),'samples':[x['samples'] for x in v['captures']]},flush=True)
except BaseException as e:v['error']=repr(e);save();raise
finally:
 try:
  if loaded:c.request('stop',timeout=12);c.request('delete',confirm=True,timeout=12)
  wait(.5);v['final_status']=safe();v['boot_after']=int.from_bytes(c.read_setting(2),'little');assert v['boot_after']==v['boot_before']
  v['archive_after']=archive();assert v['archive_after']==v['archive_before'];assert c.read_setting(0x30)==bytes([2]*32)
  v['crash_counter_after']=int.from_bytes(c.read_setting(3),'little');assert v['crash_counter_after']==v['crash_counter_before']==0
  v['cleanup_completed']=True
 except BaseException as e:v['cleanup_error']=repr(e);raise
 finally:save()
