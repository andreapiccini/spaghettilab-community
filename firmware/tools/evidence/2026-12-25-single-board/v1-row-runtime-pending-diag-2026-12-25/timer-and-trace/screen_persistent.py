from pathlib import Path
import runpy,json,subprocess,sys,time,traceback
r=Path(__file__).resolve().parent.parent;c=EXISTING_CLIENT
proof=json.loads((r/'candidate-install-1/result.json').read_text());assert proof['completed'] and proof['sdk_confirmation_observed'] and proof['image_sha256']=='69f13ed841d25aef9d18c50fb6344f8a327bb8355bed4e259aabec302de626d3'
out=r/'timer-and-trace/controller-result.json';assert not out.exists();v={'completed':False,'scope':'R16 existing observers, same sustained1ms bytecode and two radiosREADY; diagnostic attribution not final performance qualification'}
def save():out.write_text(json.dumps(v,indent=2)+'\n')
try:
 runpy.run_path(str(r/'timer/screen_persistent.py'),init_globals={key:globals()[key] for key in ['EXISTING_CLIENT','EXISTING_PORT','KEEP_PORT_OPEN','PERSISTENT_BENCH'] if key in globals()});v['timer']=json.loads((r/'timer/result.json').read_text());assert v['timer']['completed'];s=c.status();rows=c.read_rows();assert s['program_state']==0 and not s['running'] and all(x['mode']==0 for x in rows) and not c.radio_control('status')['enabled']
 with (r/'timer-and-trace/private-probe.log').open('w') as stream:
  child=subprocess.Popen([sys.executable,str(r/'probe_trace.py'),str(r/'timer-and-trace')],stdout=stream,stderr=subprocess.STDOUT)
  while child.poll() is None:c.keepalive();c.receive()
 assert child.returncode==0;v['trace']=json.loads((r/'timer-and-trace/trace-result.json').read_text());assert v['trace']['completed'] and v['trace']['cores_resumed'];v['final_status']=c.status();v['completed']=True
except BaseException as e:v['error']=repr(e);v['traceback']=traceback.format_exc();raise
finally:save()
