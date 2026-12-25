import json as _guard_json
from pathlib import Path as _GuardPath
_guard_proof=_guard_json.loads((_GuardPath(__file__).resolve().parents[1]/'candidate-install-1/result.json').read_text())
assert _guard_proof['completed'] and _guard_proof['sdk_confirmation_observed'] and _guard_proof['image_sha256']=='7f6c3526360a8091a3b03772542898085bdd12226ff38029f5eb4d5f5c799cca'
"""Existing settings API only; restore original board name and preserve all other values."""
import json,sys,hashlib,traceback
from pathlib import Path
r=Path(__file__).resolve().parent
sys.path.insert(0,str(r.parent))
from bench_common import *
c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists()
v={'completed':False,'scope':'Physical nonsecret setting read/write/validation/permission checks; no reset, factory reset, calibration or power setting changes','cases':[]}
original=None
def save():out.write_text(json.dumps(v,indent=2)+'\n')
def done(name,**data):v['cases'].append({'name':name,'passed':True,**data});save();print({'case_passed':name},flush=True)
def expect(name,fn,code):
 try:fn()
 except RuntimeError as e:
  assert f'0x{code:04x}' in str(e),str(e)
  done(name,error=str(e))
 else:raise AssertionError(name+' accepted')
try:
 safe(c);assert not c.radio_control('status')['enabled']
 v['boot_before']=int.from_bytes(c.read_setting(2),'little');v['crash_before']=int.from_bytes(c.read_setting(3),'little');v['archive_before']=archive(c)
 original=c.read_setting(1)
 (r/'original-board-name.bin').write_bytes(original)
 protected={key:c.read_setting(key) for key in [2,3,4,0x10,0x11,0x20,0x21,0x22,0x30,0x40,0x41,0x50,0x51,0x52,0x60,0x61,0x62,0x63]}
 for name in [b'SBB-USB-qualification',b'123456789012345678901234',b'', 'Collaudo-\u00e8'.encode('utf-8')]:
  c.write_setting(1,name);assert c.read_setting(1)==name
 done('Board name roundtrips including24bytes,empty,UTF8')
 for name,payload in [('over24bytes',b'X'*25),('embedded NUL',b'a\x00b'),('invalid UTF8',b'\xff')]:
  before=c.read_setting(1)
  expect('Board name refuses '+name,lambda payload=payload:c.write_setting(1,payload),0x0d02)
  assert c.read_setting(1)==before
 for key in [2,3,4,0x50,0x51,0x52,0x60,0x61,0x62,0x63]:
  expect('Flow cannot write protected setting '+hex(key),lambda key=key:c.write_setting(key,protected[key]),0x0d01)
 expect('Unknown setting read refused',lambda:c.read_setting(0xffff),0x0d01)
 expect('Unknown setting write refused',lambda:c.write_setting(0xffff,b''),0x0d01)
 assert all(c.read_setting(key)==value for key,value in protected.items())
 done('Protected settings unchanged')
 v['completed']=True
except BaseException as e:v['error']=repr(e);v['traceback']=traceback.format_exc();raise
finally:
 try:
  if original is not None:
   c.write_setting(1,original);assert c.read_setting(1)==original;v['original_name_restored']=True
  v['final_status']=safe(c);v['boot_after']=int.from_bytes(c.read_setting(2),'little');v['crash_after']=int.from_bytes(c.read_setting(3),'little');v['archive_after']=archive(c)
  assert v['boot_after']==v['boot_before'] and v['crash_after']==v['crash_before'] and v['archive_after']==v['archive_before']
  v['cleanup_completed']=True
 except BaseException as e:v['cleanup_error']=repr(e);raise
 finally:save()
