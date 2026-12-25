"""Bounded normal setting writes, no GC injection, with native capture armed."""
from pathlib import Path
import sys,json,time,struct,hashlib,traceback
r=Path(__file__).resolve().parent;sys.path.insert(0,str(r.parent));from bench_common import *
assert json.loads((r.parent/'hour-retry/result.json').read_text())['completed']
assert json.loads((r.parent/'candidate-install-4/result.json').read_text())['image_sha256']=='e76c50f72159f46d9405937fd9ae696d8acf37d4fb2f2594dd61d2d2b9f88501'
c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists();old=c.notify;armed=0;cancelling=False;loaded=False;original=None
v={'completed':False,'scope':'SameR19, three normal nonsecret board-name writes while digital1MHz/150000sample50percentprehistory is continuously armed on absent static level, bothradiosREADY; no GC forcing, no physical signal or universal flash-stall guarantee','writes':[],'faults':[]}
def save():out.write_text(json.dumps(v,indent=2)+'\n')
def observe(m):
 old(m)
 if m.WhichOneof('body')=='fault':v['faults'].append({'code':m.fault.code,'rows':m.fault.rows})
 if armed and m.request_id==armed:
  kind=m.WhichOneof('body')
  if kind=='samples':raise RuntimeError('Static fixture changed; absent-trigger assumption not qualified')
  if kind in ('result','error'):
   error=m.result.error if kind=='result' else m.error.code
   if error:
    v.setdefault('terminals',[]).append({'error':error,'during_cancellation':cancelling})
    if not cancelling:raise RuntimeError('Armed native capture terminated: '+hex(error))
try:
 safe(c);assert not c.radio_control('status')['enabled'];v['boot_before']=int.from_bytes(c.read_setting(2),'little');v['crash_before']=int.from_bytes(c.read_setting(3),'little');v['archive_before']=archive(c);original=c.read_setting(1);(r/'private-original-name.bin').write_bytes(original);v['ready_trace']={};start_both(c,v['ready_trace']);c.notify=observe;loaded=True;setup_capture(c)
 probe=c.capture(4,False,1000000,1,pre_percent=0,timeout=12);words=list(struct.iter_unpack('<H',probe['data']));assert all(x[0]==words[0][0] for x in words),'Static fixture changed';absent=4 if words[0][0]&4 else 3
 c.request('capture',rows=4,analog=False,rate_hz=1000000,duration_ms=150,trigger_kind=absent,trigger_row=2,trigger_level=0,pre_percent=50);armed=c.last_reply_id;v['capture_request']=armed;started=time.monotonic()
 for i,target in enumerate([.5,2.,6.]):
  pump(c,max(0,target-(time.monotonic()-started)));payload=('SBB-flash-load-'+str(i+1)).encode();before=int(c.request('ping',expected='pong').time_us);t=time.monotonic();c.write_setting(1,payload);wall=time.monotonic()-t;after=int(c.request('ping',expected='pong').time_us);assert c.read_setting(1)==payload;v['writes'].append({'index':i+1,'host_elapsed_seconds':time.monotonic()-started,'host_request_seconds':wall,'mcu_before_us':before,'mcu_after_us':after,'roundtrip_upper_bound_only':True,'readback_match':True});save()
 pump(c,max(0,8-(time.monotonic()-started)));assert not v['faults'] and not v.get('terminals');v['armed_seconds']=time.monotonic()-started;v['radios_after']=c.radio_control('status');assert v['radios_after']['wifi_state']==v['radios_after']['ble_state']==2;v['completed']=True
except BaseException as e:v['error']=repr(e);v['traceback']=traceback.format_exc();raise
finally:
 try:
  cancelling=True
  if loaded:clear_program(c)
  armed=0
  if original is not None:c.write_setting(1,original);assert c.read_setting(1)==original;v['original_name_restored']=True
  c.radio_control('stop');pump(c,.5);v['final_status']=safe(c);v['boot_after']=int.from_bytes(c.read_setting(2),'little');v['crash_after']=int.from_bytes(c.read_setting(3),'little');v['archive_after']=archive(c);assert v['boot_after']==v['boot_before'] and v['crash_after']==v['crash_before'] and v['archive_after']==v['archive_before'];v['cleanup_completed']=True
 except BaseException as e:v['cleanup_error']=repr(e);raise
 finally:c.notify=old;save()
