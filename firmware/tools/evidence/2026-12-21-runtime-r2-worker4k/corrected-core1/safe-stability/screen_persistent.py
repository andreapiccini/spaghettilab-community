import json,time,hashlib
from pathlib import Path
r=Path(__file__).resolve().parent;c=EXISTING_CLIENT
v={'completed':False,'scope':'Corrected R2 worker4KiB after SDK confirmation:60s read-only Safe stability; keep Safe latched, no Start/ExitSafe/settings writes, not full functional requalification','samples':[]}
def save():(r/'result.json').write_text(json.dumps(v,indent=2)+'\n')
def archive():
 b=c.black_box();raw=b.pop('data');b['data_sha256']=hashlib.sha256(raw).hexdigest();return b
try:
 assert str(c.hello().unique_id)=='30962499065124'
 v['boot_before']=int.from_bytes(c.read_setting(2),'little');v['archive_before']=archive();v['initial_status']=c.status();mode=v['initial_status']['board_mode'];assert mode in (1,4)
 start=time.monotonic()
 for n in range(31):
  status=c.status();rows=c.read_rows();assert status['program_state']==0 and status['board_mode']==mode and not status['running'];assert len(rows)==16 and all(x['mode']==0 and x['state']==0 and not x['last_error'] for x in rows)
  assert int.from_bytes(c.read_setting(2),'little')==v['boot_before'];assert archive()==v['archive_before']
  v['samples'].append({'seconds':time.monotonic()-start,'status':status});save()
  if n<30:
   until=start+2*(n+1)
   while time.monotonic()<until:c.keepalive();c.receive()
 v['seconds']=time.monotonic()-start;assert v['seconds']>=60
 v['boot_after']=int.from_bytes(c.read_setting(2),'little');v['final_status']=c.status();v['levels_info']=c.read_setting(0x30)==bytes([2]*32);assert v['levels_info'];v['completed']=True;save();print({'completed':True,'boot':v['boot_after'],'mode':mode,'seconds':v['seconds']},flush=True)
except BaseException as e:v['error']=repr(e);save();raise
