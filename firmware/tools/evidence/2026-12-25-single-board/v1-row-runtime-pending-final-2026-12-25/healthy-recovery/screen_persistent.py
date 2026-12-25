import json,sys,time,traceback
from pathlib import Path
r=Path(__file__).resolve().parent;sys.path.insert(0,str(r.parent));from bench_common import *
assert json.loads((r.parent/'warm-resets/result.json').read_text())['completed']
c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists();v={'completed':False,'scope':'Existing automatic crash-count recovery after65s actualNormal VM10/20ms, no manual counter clear or archive erase','observations':[]};loaded=False
try:
 safe(c);assert not c.radio_control('status')['enabled'];v['boot_before']=int.from_bytes(c.read_setting(2),'little');v['crash_before']=int.from_bytes(c.read_setting(3),'little');v['archive_before']=archive(c);loaded=True;c.load(r.parent/'hour-retry/combined.sbp');v['device_before_start_us']=int(c.request('ping',expected='pong').time_us);c.request('start',timeout=12);pump(c,.5);assert c.status()['board_mode']==2;start=time.monotonic()
 while time.monotonic()-start<65:
  pump(c,1);s=c.status();count=int.from_bytes(c.read_setting(3),'little');elapsed=time.monotonic()-start;assert s['board_mode']==2 and s['running']==[1,2];v['observations'].append({'seconds':elapsed,'crash_count':count})
  if count<v['crash_before']:assert int(c.request('ping',expected='pong').time_us)-v['device_before_start_us']>=60000000,'Counter cleared before healthy interval'
  out.write_text(json.dumps(v,indent=2)+'\n')
 v['elapsed']=time.monotonic()-start;v['crash_after']=int.from_bytes(c.read_setting(3),'little');assert v['crash_after']==0;v['completed']=True
except BaseException as e:v['error']=repr(e);v['traceback']=traceback.format_exc();raise
finally:
 try:
  if loaded:clear_program(c)
  v['final_status']=safe(c);v['boot_after']=int.from_bytes(c.read_setting(2),'little');v['archive_after']=archive(c);assert v['boot_after']==v['boot_before'] and v['archive_after']==v['archive_before'];v['cleanup_completed']=True
 finally:out.write_text(json.dumps(v,indent=2)+'\n')
