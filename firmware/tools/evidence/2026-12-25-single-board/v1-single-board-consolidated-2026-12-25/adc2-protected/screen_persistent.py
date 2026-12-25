import json as _clean_json
from pathlib import Path as _CleanPath
_clean=_clean_json.loads((_CleanPath(__file__).resolve().parents[1]/'candidate-install-2/result.json').read_text());assert _clean['completed'] and _clean['sdk_confirmation_observed']
import json as _guard_json
from pathlib import Path as _GuardPath
_guard_proof=_guard_json.loads((_GuardPath(__file__).resolve().parents[1]/'candidate-install-1/result.json').read_text())
assert _guard_proof['completed'] and _guard_proof['sdk_confirmation_observed'] and _guard_proof['image_sha256']=='e76c50f72159f46d9405937fd9ae696d8acf37d4fb2f2594dd61d2d2b9f88501'
import json,sys,time,struct
from pathlib import Path
r=Path(__file__).resolve().parent;sys.path.insert(0,str(r.parent));from bench_common import *
c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists();v={'completed':False,'scope':'PhysicalADC2unit2channel6GPIO17/UP3,10oneshot requests withWiFiSTA andBLE enabled, ADC2DMA refusal; onlyUSBcontrol, no external voltage source'};loaded=False
try:
 safe(c);assert not c.radio_control('status')['enabled'];v['boot_before']=int.from_bytes(c.read_setting(2),'little');v['archive_before']=archive(c);v['both_ready']=start_both(c,v);loaded=True;c.load(r/'adc2.sbp');c.request('start',timeout=12);pump(c,.2);v['snapshot']=c.read_variables(0);snap=v['snapshot'];assert snap['state']==5 and not snap['error_code'],snap;assert snap['locals'][0]==0,snap;v['measurement_statuses']=snap['locals'][5:15];v['last_value_volts']=struct.unpack('<f',struct.pack('<I',snap['locals'][2]&0xffffffff))[0];v['rows_after_measurements']=c.read_rows();v['radio_after_measurements']=c.radio_control('status');assert v['radio_after_measurements']['wifi_state']==v['radio_after_measurements']['ble_state']==2;v['successes']=v['measurement_statuses'].count(0);v['radio_busy']=v['measurement_statuses'].count(0x0f02);v['row_not_ready']=v['measurement_statuses'].count(0x0401)
 try:
  result=c.capture(1<<10,True,10000,100,pre_percent=0,timeout=12);v['unexpected_capture']=True;raise AssertionError('ADC2DMA unexpectedly admitted')
 except RuntimeError as e:
  v['capture_error']=str(e);v['dma_refusal_verified']='0x0f0a' in str(e);assert v['dma_refusal_verified'] or '0x0401' in str(e),repr(e)
 v['observed_pass']=v['successes']+v['radio_busy']==10 and v['dma_refusal_verified'];v['completed']=True;print({'ADC2_statuses':v['measurement_statuses'],'DMA_refused':v['dma_refusal_verified'],'both_on':True},flush=True)
except BaseException as e:v['error']=repr(e);raise
finally:
 try:
  c.radio_control('stop')
  if loaded:c.request('stop',timeout=12);c.request('delete',confirm=True,timeout=12);pump(c,.5)
  v['rows_final']=c.read_rows();v['status_final']=c.status();v['boot_after']=int.from_bytes(c.read_setting(2),'little');v['archive_after']=archive(c);assert v['boot_after']==v['boot_before'] and v['archive_after']==v['archive_before'];assert all(x['mode']==0 and x['state']==0 and not x['last_error'] for x in v['rows_final']),v['rows_final'];v['cleanup_completed']=True
 except BaseException as e:v['cleanup_error']=repr(e);raise
 finally:out.write_text(json.dumps(v,indent=2)+'\n')
