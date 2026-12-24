import json,time,subprocess,sys
from pathlib import Path
r=Path(__file__).resolve().parent;sys.path.insert(0,str(r.parent));from bench_common import *
prior=json.loads((r.parent.parent/'v1-i2c-pair-urgent-lean-2026-12-24/final-guard/result.json').read_text());assert prior['completed']
c=EXISTING_CLIENT;out=r/'controller-result.json';assert not out.exists();v={'completed':False,'scope':'Radio-only ExclusiveUSBowner pauses for nativeMacBLE test and recovers/cleans after it'}
try:
 safe(c);assert int.from_bytes(c.read_setting(3),'little')==0;v['both_ready']=start_both(c,v);print('Fairness candidate BOTH ready; native Mac BLE pairing uses the previously supplied code',flush=True);v['boot_before']=int.from_bytes(c.read_setting(2),'little');v['crash_before']=int.from_bytes(c.read_setting(3),'little');v['archive_before']=archive(c);v['radio_before']=c.radio_control('status');assert v['radio_before']['wifi_state']==v['radio_before']['ble_state']==2;time.sleep(4.2)
 with (r/'private-client.log').open('w') as stream:proc=subprocess.run(['/Users/andreapiccini/Documents/Codex/2026-12-12/new-chat/work/venv/bin/python',str(r/'client.py')],stdout=stream,stderr=subprocess.STDOUT,timeout=210)
 v['client_exit']=proc.returncode;assert proc.returncode==0,'NativeBLE client failed, inspect bounded result';assert json.loads((r/'result.json').read_text())['functional_pass'];v['completed']=True;print('BLEbothADC complete',flush=True)
except BaseException as e:v['error']=repr(e);raise
finally:
 try:
  c.hello();s=c.status()
  if s['program_state']!=0:clear_program(c)
  v['boot_after']=int.from_bytes(c.read_setting(2),'little');v['crash_after']=int.from_bytes(c.read_setting(3),'little');v['archive_after']=archive(c);assert v['boot_after']==v['boot_before'] and v['crash_after']==v['crash_before'] and v['archive_after']==v['archive_before'];v['radio_after']=c.radio_control('status');assert v['radio_after']['wifi_state']==v['radio_after']['ble_state']==2;v['stop_reply']=c.radio_control('stop');assert not v['stop_reply']['enabled'];v['final_status']=safe(c);v['cleanup_completed']=True
 except BaseException as e:v['cleanup_error']=repr(e);raise
 finally:out.write_text(json.dumps(v,indent=2)+'\n')
