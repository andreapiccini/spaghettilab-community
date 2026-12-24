import json,sys,time,hashlib
from pathlib import Path
r=Path(__file__).resolve().parent;sys.path.insert(0,str(r.parent));from bench_common import *
c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists();v={'completed':False,'scope':'Physical verification/load/start of60000NOP+marker+HALT with Wi-Fi and BLE READY; linear code, not worst-case verifier control-flow or maximum128KiB package'};loaded=False
try:
 safe(c);assert not c.radio_control('status')['enabled'];v['boot']=int.from_bytes(c.read_setting(2),'little');v['crash_before']=int.from_bytes(c.read_setting(3),'little');v['archive_before']=archive(c);v['radios']=start_both(c,{})
 asset=r/'large.sbp';v['package_bytes']=asset.stat().st_size;v['sha256']=hashlib.sha256(asset.read_bytes()).hexdigest()
 loaded=True;t=time.monotonic();c.load(asset);v['load_verify_seconds']=time.monotonic()-t;c.request('start',timeout=12);pump(c,3);v['snapshot']=c.read_variables(0);assert v['snapshot']['state']==5 and not v['snapshot']['error_code'] and v['snapshot']['locals'][0]==4660,v['snapshot']
 v['radios_after']=c.radio_control('status');assert v['radios_after']['wifi_state']==v['radios_after']['ble_state']==2;clear_program(c);loaded=False;c.radio_control('stop');pump(c,.5);v['final_status']=safe(c)
 v['boot_after']=int.from_bytes(c.read_setting(2),'little');v['crash_after']=int.from_bytes(c.read_setting(3),'little');v['archive_after']=archive(c)
 assert v['boot_after']==v['boot'] and v['crash_after']==v['crash_before'] and v['archive_after']==v['archive_before'];v['completed']=True;print({'large_linear_program':True,'bytes':v['package_bytes'],'marker':4660},flush=True)
except BaseException as e:v['error']=repr(e);raise
finally:
 if loaded:
  try:clear_program(c)
  except BaseException as e:v['cleanup_error']=repr(e)
 try:c.radio_control('stop');pump(c,.5)
 except BaseException as e:v['radio_cleanup_error']=repr(e)
 out.write_text(json.dumps(v,indent=2)+'\n')
