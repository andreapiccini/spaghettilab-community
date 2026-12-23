import json,time,hashlib,subprocess,traceback
from pathlib import Path
r=Path(__file__).resolve().parent;c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists();loaded=False
v={'completed':False,'scope':'Physical normal resets on known7adc and FREE rows; saved program resumes without new Start, deleted program absent after next reset; no flash, factory reset, key/eFuse or partition corruption','cases':[]}
def save():out.write_text(json.dumps(v,indent=2)+'\n')
def wait(seconds):
 until=time.monotonic()+seconds
 while time.monotonic()<until:c.keepalive();c.receive()
def archive():
 a=c.black_box();raw=a.pop('data');a['data_sha256']=hashlib.sha256(raw).hexdigest();return a
def safe():
 s=c.status();rows=c.read_rows();assert s['program_state']==0 and s['board_mode']==1 and not s['running'];assert len(rows)==16 and all(x['mode']==0 and x['state']==0 and not x['last_error'] for x in rows);return s
def done(name,**data):v['cases'].append({'name':name,'passed':True,**data});save();print({'case_passed':name},flush=True)
def reset(attempt):
 path=r/attempt;rows=c.read_rows();assert all(x['mode']==0 and x['state']==0 and not x['last_error'] for x in rows);before=int.from_bytes(c.read_setting(2),'little')
 with (path/'private-probe.log').open('w') as stream:status=subprocess.run(['/Users/andreapiccini/Documents/Codex/2026-12-12/new-chat/work/venv/bin/python',str(path/'reset.py')],stdout=stream,stderr=subprocess.STDOUT,timeout=30)
 assert status.returncode==0;proof=json.loads((path/'result.json').read_text());assert proof['completed'] and proof['cores_resumed'] and proof['normal_reset_performed'] and proof['image']=='v1-pulse-idle-final-2026-12-22'
 until=time.monotonic()+3
 while time.monotonic()<until:EXISTING_PORT.read(4096)
 assert str(c.hello().unique_id)=='30962499065124';after=int.from_bytes(c.read_setting(2),'little');assert after==before+1;return before,after
try:
 assert str(c.hello().unique_id)=='30962499065124';v['initial_status']=safe();v['boot_before']=int.from_bytes(c.read_setting(2),'little');assert v['boot_before']==399;v['archive_before']=archive();assert c.read_setting(0x30)==bytes([2]*32)
 p=r.parent/'assets/debug_pair.sbp';c.load(p);loaded=True;c.request('start',timeout=12);digest=hashlib.sha256(p.read_bytes()).digest();slot=c.read_setting(0x50);assert c.read_setting(0x51)==digest;v['saved_program']={'slot':slot.hex(),'sha256':digest.hex()}
 before,after=reset('with-program');wait(1);s=c.status();assert s['program_state']==4 and s['running']==[0,1] and s['board_mode']==2,s;assert c.read_setting(0x50)==slot and c.read_setting(0x51)==digest
 ack=c.debug_control('pause',0);c.wait_stopped(0,after=ack.position,timeout=5,reason=2);snap=c.read_variables(0);assert snap['locals'][0]>0;c.debug_control('resume',0);done('Committed program survives physical reset and executes without Start',boot_before=before,boot_after=after,counter=snap['locals'][0])
 c.request('stop',timeout=12);c.request('delete',confirm=True,timeout=12);loaded=False;safe();assert c.read_setting(0x50)==bytes([255]);before,after=reset('after-delete');wait(.5);safe();assert c.read_setting(0x50)==bytes([255]);done('Deleted program remains absent after physical reset',boot_before=before,boot_after=after)
 v['completed']=True;save()
except BaseException as e:v['error']=repr(e);v['traceback']=traceback.format_exc();save();raise
finally:
 try:
  if loaded:
   if c.status()['running']:c.request('stop',timeout=12)
   c.request('delete',confirm=True,timeout=12)
  v['final_status']=safe();v['boot_after']=int.from_bytes(c.read_setting(2),'little');v['archive_after']=archive();assert v['archive_after']==v['archive_before'];assert int.from_bytes(c.read_setting(3),'little')==0;assert c.read_setting(0x30)==bytes([2]*32);v['cleanup_completed']=True;print({'persistence_cases':len(v['cases']),'completed':v['completed'],'boot':v['boot_after'],'cleanup':True},flush=True)
 except BaseException as e:v['cleanup_error']=repr(e);raise
 finally:save()
