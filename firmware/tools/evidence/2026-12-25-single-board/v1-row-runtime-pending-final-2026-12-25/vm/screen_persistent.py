import json as _guard_json
from pathlib import Path as _GuardPath
_guard_proof=_guard_json.loads((_GuardPath(__file__).resolve().parents[1]/'candidate-install-1/result.json').read_text())
assert _guard_proof['completed'] and _guard_proof['sdk_confirmation_observed'] and _guard_proof['image_sha256']=='7f6c3526360a8091a3b03772542898085bdd12226ff38029f5eb4d5f5c799cca'
import json,time,hashlib,sys,zlib,traceback
from pathlib import Path
r=Path(__file__).resolve().parent;sys.path.insert(0,str(r.parent));from bench_common import *
c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists();assets=r/'assets';manifest=json.loads((assets/'manifest.json').read_text())
v={'completed':False,'scope':'Physical VM scalar/buffer/control instructions, isolated delayed traps, verifier negatives and128KiB boundary; no physical outputs or firmware changes','cases':[]};loaded=False
def save():out.write_text(json.dumps(v,indent=2)+'\n')
def done(name,**data):v['cases'].append({'name':name,'passed':True,**data});save();print({'case_passed':name},flush=True)
def expect(name,fn,code):
 try:fn()
 except RuntimeError as e:assert f'0x{code:04x}' in str(e),str(e);done(name,error=str(e))
 else:raise AssertionError(name+' accepted')
def load(name,start=True):
 global loaded
 p=assets/(name+'.sbp');assert hashlib.sha256(p.read_bytes()).hexdigest()==manifest[name]['sha256'];t=time.monotonic();c.load(p);loaded=True
 if start:c.request('start',timeout=15)
 return time.monotonic()-t
def clear():
 global loaded
 clear_program(c);loaded=False
def check_scalar():
 for ident,expected in manifest['scalar_buffers']['expected_locals'].items():
  snap=c.read_variables(int(ident));assert snap['state']==5 and not snap['error_code'];assert snap['locals'][:len(expected)]==expected,(ident,expected,snap)
  assert snap['globals'][0]==42
 return True
try:
 safe(c);v['both_ready']=start_both(c,{});v['boot_before']=int.from_bytes(c.read_setting(2),'little');v['crash_before']=int.from_bytes(c.read_setting(3),'little');v['archive_before']=archive(c)
 t=load('scalar_buffers');check_scalar();done('Scalar integer/float/bitwise/stack/branch/call/globals/buffer services',load_start_seconds=t,expected=manifest['scalar_buffers']['expected_locals']);clear()
 t=load('delayed_traps');pump(c,3.5)
 for ident,code in manifest['delayed_traps']['expected_errors'].items():
  snap=c.read_variables(int(ident));assert snap['error_code']==code,(ident,snap);done('Delayed trap isolated PT'+ident,error_code=code,position=snap['position'])
 assert c.status()['running']==[0];ack=c.debug_control('pause',0);c.wait_stopped(0,after=ack.position,timeout=5,reason=2);before=c.read_variables(0)['locals'][0];c.debug_control('resume',0);pump(c,.2);ack=c.debug_control('pause',0);c.wait_stopped(0,after=ack.position,timeout=5,reason=2);after=c.read_variables(0)['locals'][0];assert after>before;done('Healthy peer progresses after other PT faults',before=before,after=after);clear()
 load('scalar_buffers');check_scalar();active=c.read_setting(0x50);digest=c.read_setting(0x51)
 for name in ['operand_jump','underflow','type_mismatch','unknown_service','bad_buffer_ref','too_many_threads']:
  expect('Verifier refuses '+name,lambda name=name:c.load(assets/(name+'.sbp')),manifest[name]['expected_refusal']);assert c.read_setting(0x50)==active and c.read_setting(0x51)==digest;check_scalar()
 done('Rejected candidates preserve active program and completed VM snapshots')
 fields={'total_size':131073,'sha256':bytes(32),'isa_major':1,'isa_minor':0,'api_level':1,'name':'too_large'}
 expect('Above128KiB rejected before transfer',lambda:c.request('load_begin',**fields),0x0901)
 fields['total_size']=79;expect('Below package header minimum rejected',lambda:c.request('load_begin',**fields),0x0904)
 data=(assets/'scalar_buffers.sbp').read_bytes();fields.update(total_size=len(data),sha256=hashlib.sha256(data).digest());c.request('load_begin',**fields)
 expect('Second LoadBegin while receiving rejected',lambda:c.request('load_begin',**fields),0x0906)
 expect('Missing chunks rejected at LoadEnd',lambda:c.request('load_end',timeout=12),0x0903)
 assert c.read_setting(0x50)==active and c.read_setting(0x51)==digest;check_scalar();clear()
 t=load('max128k');snap=c.read_variables(0);assert snap['state']==5 and not snap['error_code'] and snap['locals'][0]==4660,snap;done('Exact131072byte package loads/verifies/executes',bytes=131072,load_start_seconds=t,marker=snap['locals'][0],limits='Does not resolve contradictory PRG-01/70KB requirement');clear()
 v['completed']=True
except BaseException as e:v['error']=repr(e);v['traceback']=traceback.format_exc();raise
finally:
 try:
  if loaded:clear()
  c.radio_control('stop');pump(c,.5);v['final_status']=safe(c);v['boot_after']=int.from_bytes(c.read_setting(2),'little');v['crash_after']=int.from_bytes(c.read_setting(3),'little');v['archive_after']=archive(c);assert v['boot_after']==v['boot_before'] and v['crash_after']==v['crash_before'] and v['archive_after']==v['archive_before'];v['cleanup_completed']=True
 except BaseException as e:v['cleanup_error']=repr(e);raise
 finally:save()
