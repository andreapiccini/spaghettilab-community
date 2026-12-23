import json,time,hashlib
from pathlib import Path
r=Path(__file__).resolve().parent;c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists();v={'completed':False,'scope':'10s final idle USB guard, no program deployment or reset'}
try:
 proof=json.loads((r.parent/'post-services-memory/result.json').read_text());assert proof['completed'];assert str(c.hello().unique_id)=='30962499065124';v['boot_before']=int.from_bytes(c.read_setting(2),'little');assert v['boot_before']==proof['boot_after'];v['samples']=[];until=time.monotonic()+10
 while time.monotonic()<until:
  c.keepalive();c.receive()
  if len(v['samples'])<1 or time.monotonic()-v['samples'][-1]['host_at']>2:
   status=c.status();rows=c.read_rows();assert status['program_state']==0 and status['board_mode']==1 and not status['running'];assert len(rows)==16 and all(x['mode']==0 and x['state']==0 and not x['last_error'] for x in rows);v['samples'].append({'host_at':time.monotonic(),'status':status})
 v['boot_after']=int.from_bytes(c.read_setting(2),'little');assert v['boot_after']==v['boot_before'];assert int.from_bytes(c.read_setting(3),'little')==0;assert c.read_setting(0x30)==bytes([2]*32);a=c.black_box();raw=a.pop('data');a['data_sha256']=hashlib.sha256(raw).hexdigest();assert a==proof['archive_after'];v['archive']=a;v['completed']=True;print({'final_guard':'PASS','boot':v['boot_after'],'VM':'Idle','rows':'16 isolated'},flush=True)
except BaseException as e:v['error']=repr(e);raise
finally:out.write_text(json.dumps(v,indent=2)+'\n')
