import json,sys,time,hashlib
from pathlib import Path
r=Path(__file__).resolve().parent;sys.path.insert(0,str(r.parent));from bench_common import *
c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists();v={'completed':False,'scope':'Physical USB load/verify/start two VM chapters with Wi-Fi and BLE READY, 10/20ms counters for60s; not simultaneous TCP+GATT traffic or maximum package size','observations':[]};loaded=False
asset=W/'v1-single-board-completion-2026-12-23/functional-usb-fixed/assets/debug_pair.sbp'
try:
 safe(c);v['boot']=int.from_bytes(c.read_setting(2),'little');v['crash_before']=int.from_bytes(c.read_setting(3),'little');v['archive_before']=archive(c);v['radios']=start_both(c,{})
 v['asset_sha256']=hashlib.sha256(asset.read_bytes()).hexdigest();loaded=True;c.load(asset);c.request('start',timeout=12);pump(c,.2)
 start=time.monotonic();previous=None
 while time.monotonic()-start<60:
  status=c.status();assert status['program_state']==4 and sorted(status['running'])==[0,1],status
  radio=c.radio_control('status');assert radio['wifi_state']==2 and radio['ble_state']==2,radio
  v['observations'].append({'seconds':time.monotonic()-start,'status':status});out.write_text(json.dumps(v,indent=2)+'\n');pump(c,1)
 v['elapsed']=time.monotonic()-start;v['final_counters']=[]
 for i in (0,1):
  ack=c.debug_control('pause',i);c.wait_stopped(i,after=ack.position,timeout=5,reason=2);snap=c.read_variables(i);assert snap['locals'][0]>0;v['final_counters'].append(snap['locals'][0]);c.debug_control('resume',i)
 clear_program(c);loaded=False;c.radio_control('stop');pump(c,1);v['final_radio']=c.radio_control('status');assert not v['final_radio']['enabled']
 v['final_status']=safe(c);v['boot_after']=int.from_bytes(c.read_setting(2),'little');v['crash_after']=int.from_bytes(c.read_setting(3),'little');v['archive_after']=archive(c)
 assert v['boot_after']==v['boot'] and v['crash_after']==v['crash_before'] and v['archive_after']==v['archive_before'];v['completed']=True;print({'radio_vm_60s':True,'observations':len(v['observations'])},flush=True)
except BaseException as e:v['error']=repr(e);raise
finally:
 if loaded:
  try:clear_program(c)
  except BaseException as e:v['cleanup_error']=repr(e)
 try:c.radio_control('stop');pump(c,.5)
 except BaseException as e:v['radio_cleanup_error']=repr(e)
 out.write_text(json.dumps(v,indent=2)+'\n')
