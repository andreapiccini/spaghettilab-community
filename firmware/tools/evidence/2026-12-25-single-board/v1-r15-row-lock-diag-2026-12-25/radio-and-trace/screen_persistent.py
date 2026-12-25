from pathlib import Path
import runpy,json,subprocess,sys,time,traceback
r=Path(__file__).resolve().parent.parent;c=EXISTING_CLIENT
proof=json.loads((r/'candidate-install-1/result.json').read_text());assert proof['completed'] and proof['sdk_confirmation_observed'] and proof['image_sha256']=='f381a1bdcfdbcccd78e2c384baa1cf6f2264be854a94691ff87b8d4aaa46a894'
out=r/'radio-and-trace/controller-result.json';assert not out.exists();v={'completed':False,'scope':'R16 existingradioSDK reason, six armed associations or firstfailure, no automatic retry aftererror; existingtimingtraces metadata retained separately'}
def save():out.write_text(json.dumps(v,indent=2)+'\n')
try:
 try:
  runpy.run_path(str(r/'radio-overlap/screen_persistent.py'),init_globals={key:globals()[key] for key in ['EXISTING_CLIENT','EXISTING_PORT','KEEP_PORT_OPEN','PERSISTENT_BENCH'] if key in globals()})
 except RuntimeError as error:
  v['association_error']=str(error)
  if str(error)!='wifi_state ERROR':raise
 v['radio_test']=json.loads((r/'radio-overlap/result.json').read_text());assert v['radio_test']['cleanup_completed'];s=c.status();rows=c.read_rows();assert s['program_state']==0 and not s['running'] and all(x['mode']==0 for x in rows) and not c.radio_control('status')['enabled']
 with (r/'radio-and-trace/private-probe.log').open('w') as stream:
  child=subprocess.Popen([sys.executable,str(r/'probe_trace.py'),str(r/'radio-and-trace')],stdout=stream,stderr=subprocess.STDOUT)
  while child.poll() is None:c.keepalive();c.receive()
 assert child.returncode==0;v['trace']=json.loads((r/'radio-and-trace/trace-result.json').read_text());assert v['trace']['completed'] and v['trace']['cores_resumed'];v['final_status']=c.status();v['completed']=True
except BaseException as e:v['error']=repr(e);v['traceback']=traceback.format_exc();raise
finally:save()
