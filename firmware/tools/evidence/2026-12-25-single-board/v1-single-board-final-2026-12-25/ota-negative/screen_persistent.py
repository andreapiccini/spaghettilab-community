import json as _guard_json
from pathlib import Path as _GuardPath
_guard_proof=_guard_json.loads((_GuardPath(__file__).resolve().parents[1]/'candidate-install-1/result.json').read_text())
assert _guard_proof['completed'] and _guard_proof['sdk_confirmation_observed'] and _guard_proof['image_sha256']=='d9668807d86ece34978334d7a367e1dc7e161f174beb5fa40b70496209b49e95'
import json,sys,hashlib
from pathlib import Path
r=Path(__file__).resolve().parent;sys.path.insert(0,str(r.parent));from bench_common import *
c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists();v={'completed':False,'scope':'Physical negativeOTA: wrong hardware rejected before staging; malformed512Bimage rejected by ordinary image validation, no boot selection/reset; frame source isPSRAM','cases':[]}
def rejected(name,fn,code):
 try:fn()
 except RuntimeError as e:
  assert f'0x{code:04x}' in str(e),repr(e);v['cases'].append({'name':name,'error_code':hex(code),'passed':True})
 else:raise AssertionError(name+' accepted unexpectedly')
try:
 safe(c);assert not c.radio_control('status')['enabled'];v['boot_before']=int.from_bytes(c.read_setting(2),'little');v['archive_before']=archive(c);v['crash_before']=int.from_bytes(c.read_setting(3),'little')
 rejected('Hardware mismatch refused',lambda:c.firmware(r/'invalid-image.bin','not_backbone','1.0.0'),0x0e04)
 rejected('Malformed SDK image refused after complete transfer',lambda:c.firmware(r/'invalid-image.bin','backbone','1.0.0'),0x0e01)
 pump(c,2);v['status_after']=safe(c);v['boot_after']=int.from_bytes(c.read_setting(2),'little');v['archive_after']=archive(c);v['crash_after']=int.from_bytes(c.read_setting(3),'little');assert v['boot_after']==v['boot_before'] and v['archive_after']==v['archive_before'] and v['crash_after']<=v['crash_before'];v['completed']=True;print({'negative_OTA_pass':True,'cases':len(v['cases']),'no_reboot':True},flush=True)
except BaseException as e:v['error']=repr(e);raise
finally:out.write_text(json.dumps(v,indent=2)+'\n')
