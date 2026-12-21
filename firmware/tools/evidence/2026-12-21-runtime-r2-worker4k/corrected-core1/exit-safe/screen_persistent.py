import json,time,hashlib
from pathlib import Path
r=Path(__file__).resolve().parent;c=EXISTING_CLIENT
v={'completed':False,'authorization':'User21December2026: Autorizzo uscita Safe e ripresa dei test','scope':'Normal confirmed ExitSafeMode then confirmed Delete of bench package only; preserve archive; no Start'}
def save():(r/'result.json').write_text(json.dumps(v,indent=2)+'\n')
def archive():
 b=c.black_box();raw=b.pop('data');b['data_sha256']=hashlib.sha256(raw).hexdigest();return b
try:
 assert json.loads((r.parent/'safe-stability/result.json').read_text())['completed']
 assert str(c.hello().unique_id)=='30962499065124';v['boot_before']=int.from_bytes(c.read_setting(2),'little');v['archive_before']=archive();v['before']=c.status();assert v['before']['board_mode']==4 and not v['before']['running']
 c.request('exit_safe_mode',confirm=True,timeout=12);v['after_exit']=c.status();assert v['after_exit']['board_mode']==3 and not v['after_exit']['running'];save()
 c.request('delete',confirm=True,timeout=12)
 deadline=time.monotonic()+15
 while True:
  status=c.status();rows=c.read_rows();assert not status['running'];assert all(x['mode']==0 and x['last_error']==0 for x in rows)
  if status['program_state']==0 and status['board_mode']==1 and all(x['state']==0 for x in rows):break
  assert time.monotonic()<deadline,'Normal transition did not reach isolated Idle';c.keepalive();c.receive()
 v['after_delete']=status;v['boot_after']=int.from_bytes(c.read_setting(2),'little');assert v['boot_after']==v['boot_before'];v['archive_after']=archive();assert v['archive_after']==v['archive_before'];v['completed']=True;save();print({'completed':True,'boot':v['boot_after'],'mode':status['board_mode'],'archive_preserved':True},flush=True)
except BaseException as e:v['error']=repr(e);save();raise
