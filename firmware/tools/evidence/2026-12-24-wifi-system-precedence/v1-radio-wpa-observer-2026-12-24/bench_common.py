import json,time,hashlib
from pathlib import Path
W=Path(__file__).resolve().parent.parent
UID=30962499065124
CAPTURE=W/'v1-runtime-r2-2026-12-21/off/test/programs/capture_fixture.sbp'
def pump(c,seconds):
 until=time.monotonic()+seconds
 while time.monotonic()<until:c.keepalive();c.receive()
def archive(c):
 a=c.black_box();raw=a.pop('data');a['data_sha256']=hashlib.sha256(raw).hexdigest();return a
def safe(c):
 s=c.status();rows=c.read_rows();assert s['program_state']==0 and s['board_mode']==1 and not s['running'],s
 assert len(rows)==16 and all(x['mode']==0 and x['state']==0 and not x['last_error'] for x in rows),rows
 return s
def setup_capture(c):
 assert hashlib.sha256(CAPTURE.read_bytes()).hexdigest()=='fa26452afbbaeac1bec0601dba000c62ef99eab5ac7b161713d1cbd462fce40e'
 c.load(CAPTURE);c.request('start',timeout=12);pump(c,.5);s=c.read_variables(0);assert s['state']==5 and s['locals'][0]==0 and not s['error_code'],s
 rows=c.read_rows();assert rows[2]['mode']==3 and not rows[2]['last_error'];return c.status()
def capture(c):
 t=time.monotonic();a=c.capture(1<<2,True,10000,100,pre_percent=0,timeout=12);raw=a.pop('data');assert a['samples']==1000 and len(raw)==2000
 return {**a,'bytes':len(raw),'sha256':hashlib.sha256(raw).hexdigest(),'host_seconds':time.monotonic()-t}
def clear_program(c):
 c.request('stop',timeout=12);c.request('delete',confirm=True,timeout=12);pump(c,.5);safe(c)
def ready(c,field,v):
 until=time.monotonic()+35
 while True:
  status=c.radio_control('status');v.setdefault('states',[]).append(status)
  if status[field]==4:raise RuntimeError(field+' ERROR')
  if status[field]==2:return status
  assert time.monotonic()<until; pump(c,.5)
def start_both(c,v):
 assert c.radio_control('status')['paired'];cred=json.loads((W/'v1-flow-reply-cache-psram-2026-12-23/private/wifi-current.json').read_text());v['wifi_start']=c.radio_control('wifi',ssid=cred['ssid'],password=cred['password'],station=True);del cred
 ready(c,'wifi_state',v);v['ble_start']=c.radio_control('ble');return ready(c,'ble_state',v)
