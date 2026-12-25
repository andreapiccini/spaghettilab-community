import json,sys,time,subprocess,traceback
from pathlib import Path
r=Path(__file__).resolve().parent;sys.path.insert(0,str(r.parent));from bench_common import *
assert json.loads((r.parent.parent/'v1-bench-console-2026-12-25/trial-verified/result.json').read_text())['watchdog_and_rollback_pass']
c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists();v={'completed':False,'scope':'Ten normal nativeJTAG resets with exact image/guard checks and unchanged archive/crash counter; not cold power cycles','cycles':[]}
try:
 safe(c);assert not c.radio_control('status')['enabled'];v['boot_before']=int.from_bytes(c.read_setting(2),'little');v['crash_before']=int.from_bytes(c.read_setting(3),'little');v['archive_before']=archive(c)
 for i in range(10):
  p=r/('reset-'+str(i+1));p.mkdir(exist_ok=True)
  with (p/'private-log.txt').open('w') as stream:
   child=subprocess.Popen([sys.executable,str(r/'reset.py'),str(p)],stdout=stream,stderr=subprocess.STDOUT);limit=time.monotonic()+35
   while child.poll() is None:
    assert time.monotonic()<limit;c.keepalive();c.receive()
  assert child.returncode==0;proof=json.loads((p/'result.json').read_text());assert proof['completed'] and proof['cores_resumed'];c.hello();pump(c,1);s=safe(c);boot=int.from_bytes(c.read_setting(2),'little');crash=int.from_bytes(c.read_setting(3),'little');assert boot==v['boot_before']+i+1 and crash==v['crash_before'];a=archive(c);assert a==v['archive_before'];assert not c.radio_control('status')['enabled'];v['cycles'].append({'index':i+1,'boot':boot,'crash':crash,'completed':True});out.write_text(json.dumps(v,indent=2)+'\n');print({'warm_reset_pass':i+1},flush=True)
 v['completed']=True;v['cleanup_completed']=True;v['final_status']=safe(c)
except BaseException as e:v['error']=repr(e);v['traceback']=traceback.format_exc();raise
finally:out.write_text(json.dumps(v,indent=2)+'\n')
