import json,time,hashlib
from pathlib import Path
r=Path(__file__).resolve().parent;c=EXISTING_CLIENT
v={'completed':False,'scope':'Physical32autostart VM contexts,1ms waits and local increments for10s; pause/read all32 confirms execution beyond truncated16Status; no timing accuracy claim','snapshots':[]};loaded=False
original=None
def save():(r/'result.json').write_text(json.dumps(v,indent=2)+'\n')
def wait(seconds):
 until=time.monotonic()+seconds
 while time.monotonic()<until:c.keepalive();c.receive()
try:
 assert json.loads((r.parent/'sustained/result.json').read_text())['completed']
 assert str(c.hello().unique_id)=='30962499065124';s=c.status();assert s['program_state']==0 and s['board_mode']==1 and not s['running'];v['boot_before']=int.from_bytes(c.read_setting(2),'little')
 original=c.read_setting(0x30);levels=bytearray(original);levels[7]=1;c.set_log_levels(levels)
 p=r/'capacity32.sbp';v['package_sha256']=hashlib.sha256(p.read_bytes()).hexdigest();c.load(p);loaded=True;c.request('start',timeout=12);wait(10)
 v['running_status']=c.status();assert v['running_status']['program_state']==4 and len(v['running_status']['running'])==16
 for pt in range(32):
  reply=c.debug_control('pause',pt);c.wait_stopped(pt,after=reply.position,timeout=5,reason=2)
 for pt in range(32):
  snap=c.read_variables(pt);assert snap['locals'][0]>0;v['snapshots'].append({'protothread':pt,'position':snap['position'],'increments':snap['locals'][0]});save()
 assert len(v['snapshots'])==32;v['completed']=True;save();print({'completed':True,'contexts_verified':32,'minimum_increments':min(x['increments'] for x in v['snapshots'])},flush=True)
except BaseException as e:v['error']=repr(e);save();raise
finally:
 if loaded:
  c.request('stop',timeout=12);c.request('delete',confirm=True,timeout=12)
 if original is not None:c.set_log_levels(original)
 s=c.status();rows=c.read_rows();assert s['program_state']==0 and s['board_mode']==1 and not s['running'];assert all(x['mode']==0 and x['state']==0 and not x['last_error'] for x in rows)
 v['boot_after']=int.from_bytes(c.read_setting(2),'little');assert v['boot_after']==v['boot_before'];v['cleanup_completed']=True;save()
