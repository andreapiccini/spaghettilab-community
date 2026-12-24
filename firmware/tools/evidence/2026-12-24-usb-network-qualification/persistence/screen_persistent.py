import json,time,sys,subprocess,hashlib,traceback
from pathlib import Path
from serial.tools import list_ports
r=Path(__file__).resolve().parent;sys.path.insert(0,str(r.parent))
from bench_common import *
from flow_cli import Client
c=EXISTING_CLIENT;p=EXISTING_PORT;out=r/'result.json';assert not out.exists()
v={'completed':False,'scope':'Two controlled normal resets on isolated rows: saved scalar program and board name survive; deletion survives; no firmware deployment or power-loss claim','cases':[]}
loaded=False;original=None
def save():out.write_text(json.dumps(v,indent=2)+'\n')
def done(name,**data):v['cases'].append({'name':name,'passed':True,**data});save();print({'case_passed':name},flush=True)
def reset(label):
 global c
 assert all(x['mode']==0 and x['state']==0 and not x['last_error'] for x in c.read_rows())
 assert not c.radio_control('status')['enabled']
 before=int.from_bytes(c.read_setting(2),'little');folder=r/label;folder.mkdir()
 with (folder/'private-probe.log').open('w') as stream:
  result=subprocess.run([sys.executable,str(r/'reset.py'),str(folder)],stdout=stream,stderr=subprocess.STDOUT,timeout=45)
 assert result.returncode==0,'Controlled reset helper failed; inspect local probe evidence'
 proof=json.loads((folder/'result.json').read_text());assert proof['completed'] and proof['cores_resumed'] and proof.get('normal_reset_performed')
 p.close();deadline=time.monotonic()+45
 last_error=None
 while time.monotonic()<deadline:
  ports=[x.device for x in list_ports.comports() if x.vid==0x303a and x.pid==0x1001 and x.serial_number=='1C:29:04:C2:15:24']
  if len(ports)==1:
   try:
    p.port=ports[0];p.open();c=Client(p,EXISTING_CLIENT.proto,notify=EXISTING_CLIENT.notify)
    assert str(c.hello().unique_id)==str(UID)
    break
   except (OSError,RuntimeError,TimeoutError) as e:
    last_error=repr(e)
    if p.is_open:p.close()
  time.sleep(.5)
 else:raise RuntimeError('Native USB did not recover after controlled reset: '+str(last_error))
 pump(c,1)
 after=int.from_bytes(c.read_setting(2),'little');assert after==before+1,(before,after)
 assert int.from_bytes(c.read_setting(3),'little')==v['crash_before']
 return before,after
try:
 safe(c);assert not c.radio_control('status')['enabled']
 v['boot_before']=int.from_bytes(c.read_setting(2),'little');v['crash_before']=int.from_bytes(c.read_setting(3),'little');v['archive_before']=archive(c)
 original=c.read_setting(1);(r/'original-board-name.bin').write_bytes(original)
 name=b'SBB-persistence-test';c.write_setting(1,name)
 package=r.parent/'vm/assets/scalar_buffers.sbp';digest=hashlib.sha256(package.read_bytes()).digest()
 c.load(package);loaded=True;c.request('start',timeout=15)
 slot=c.read_setting(0x50);assert c.read_setting(0x51)==digest
 before,after=reset('saved-program')
 assert c.read_setting(1)==name and c.read_setting(0x50)==slot and c.read_setting(0x51)==digest
 for ident in range(4):
  snap=c.read_variables(ident);assert snap['state']==5 and not snap['error_code'],snap
  assert snap['globals'][0]==42
 done('Committed program and nonsecret setting survive reset without new Start',boot_before=before,boot_after=after,sha256=digest.hex())
 clear_program(c);loaded=False;assert c.read_setting(0x50)==bytes([255])
 c.write_setting(1,original)
 before,after=reset('after-delete')
 safe(c);assert c.read_setting(1)==original and c.read_setting(0x50)==bytes([255])
 done('Deleted program remains absent and original name persists after second reset',boot_before=before,boot_after=after)
 v['completed']=True
except BaseException as e:v['error']=repr(e);v['traceback']=traceback.format_exc();raise
finally:
 try:
  if loaded:clear_program(c)
  if original is not None:c.write_setting(1,original);assert c.read_setting(1)==original;v['original_name_restored']=True
  v['final_status']=safe(c);v['boot_after']=int.from_bytes(c.read_setting(2),'little');v['crash_after']=int.from_bytes(c.read_setting(3),'little');v['archive_after']=archive(c)
  assert v['crash_after']==v['crash_before']
  v['cleanup_completed']=True
 except BaseException as e:v['cleanup_error']=repr(e);raise
 finally:save()
