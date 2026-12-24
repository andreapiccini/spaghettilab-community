"""Repeated existing radio lifecycle with physical ADC transfers; one USB controller."""
import json,time,sys,traceback
from pathlib import Path
r=Path(__file__).resolve().parent
sys.path.insert(0,str(r.parent))
from bench_common import *
c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists()
v={'completed':False,'scope':'Three WiFi+BLE startup/stop cycles with ADC transfers via USB; no RF payload or RF link-loss qualification inferred','cycles':[]}
loaded=False
def save():out.write_text(json.dumps(v,indent=2)+'\n')
try:
 safe(c);assert not c.radio_control('status')['enabled']
 v['boot_before']=int.from_bytes(c.read_setting(2),'little');v['crash_before']=int.from_bytes(c.read_setting(3),'little');v['archive_before']=archive(c)
 setup_capture(c);loaded=True
 for index in range(3):
  row={'cycle':index+1,'completed':False};v['cycles'].append(row);save()
  t=time.monotonic();row['ready']=start_both(c,{});row['startup_host_seconds']=time.monotonic()-t
  row['captures']=[capture(c) for _ in range(3)]
  row['status_active']=c.status()
  assert row['status_active']['board_mode']!=5
  c.radio_control('stop');pump(c,.5)
  row['stopped']=c.radio_control('status');assert not row['stopped']['enabled'] and row['stopped']['wifi_state']==row['stopped']['ble_state']==0
  row['capture_after_stop']=capture(c)
  assert int.from_bytes(c.read_setting(2),'little')==v['boot_before'] and int.from_bytes(c.read_setting(3),'little')==v['crash_before']
  row['completed']=True;save();print({'radio_cycle_passed':index+1},flush=True)
 clear_program(c);loaded=False;v['completed']=True
except BaseException as e:v['error']=repr(e);v['traceback']=traceback.format_exc();raise
finally:
 try:
  c.radio_control('stop');pump(c,.5)
  if loaded:clear_program(c)
  v['final_status']=safe(c);v['boot_after']=int.from_bytes(c.read_setting(2),'little');v['crash_after']=int.from_bytes(c.read_setting(3),'little');v['archive_after']=archive(c)
  assert v['boot_after']==v['boot_before'] and v['crash_after']==v['crash_before'] and v['archive_after']==v['archive_before']
  v['cleanup_completed']=True
 except BaseException as e:v['cleanup_error']=repr(e);raise
 finally:save()
