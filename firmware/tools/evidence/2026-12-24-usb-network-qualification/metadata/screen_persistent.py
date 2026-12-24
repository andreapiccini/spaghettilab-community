"""Reuse already exercised read-only metadata probes, after all functional windows."""
import json,time,sys,subprocess,traceback,signal
from pathlib import Path
r=Path(__file__).resolve().parent;sys.path.insert(0,str(r.parent))
from bench_common import *
c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists()
v={'completed':False,'scope':'Bounded read-only exact-image Power and allocator metadata after Stop/Delete/radioOFF. Region minima sums are conservative over this boot; no largest block, stack or electrical timing qualification','probes':{}}
def save():out.write_text(json.dumps(v,indent=2)+'\n')
try:
 safe(c);assert not c.radio_control('status')['enabled']
 v['boot_before']=int.from_bytes(c.read_setting(2),'little');v['crash_before']=int.from_bytes(c.read_setting(3),'little');v['archive_before']=archive(c)
 for name in ['power','heap']:
  folder=r/name
  with (folder/'private-probe.log').open('w') as stream:
   child=subprocess.Popen([sys.executable,str(folder/'probe.py')],stdout=stream,stderr=subprocess.STDOUT)
   limit=time.monotonic()+35
   while child.poll() is None:
    if time.monotonic()>limit:
     child.send_signal(signal.SIGINT);child.wait(timeout=10);raise TimeoutError(name+' metadata probe')
    c.keepalive();c.receive()
  assert child.returncode==0,name+' metadata probe failed'
  result=json.loads((folder/'result.json').read_text())
  v['probes'][name]=result;save()
  assert result['completed'] and result['cores_resumed'],name
  if name=='power':
   assert result['retry_words'][:2]==[0,0] and not result['pending_failures'] and result['reading_status']==0, 'Power failure/retry observed; preserve counters and stop before any reset'
   assert not result['urgent_expiries'], 'Urgent lease expiry observed; preserve counters and stop before any reset'
  pump(c,.5)
 v['completed']=True
except BaseException as e:v['error']=repr(e);v['traceback']=traceback.format_exc();raise
finally:
 try:
  v['final_status']=safe(c);v['boot_after']=int.from_bytes(c.read_setting(2),'little');v['crash_after']=int.from_bytes(c.read_setting(3),'little');v['archive_after']=archive(c)
  assert v['boot_after']==v['boot_before'] and v['crash_after']==v['crash_before'] and v['archive_after']==v['archive_before']
  v['cleanup_completed']=True
 except BaseException as e:v['cleanup_error']=repr(e);raise
 finally:save()
