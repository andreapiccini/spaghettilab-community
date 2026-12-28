"""Physical debug behavior through existing Flow commands, unchanged firmware."""
from pathlib import Path
import sys,json,time,hashlib,re,traceback
r=Path(__file__).resolve().parent;sys.path[:0]=[str(r.parent.parent/'timer-100us-manager-quiet-2026-12-25'),str(r.parent.parent/'cpu-diagnostic-counters/firmware/tools/asm')];from bench_common import *
from isa_table import INSTRUCTIONS
op=lambda name:INSTRUCTIONS[name][0]
proof=json.loads((r.parent/'candidate-install/result.json').read_text());assert proof['completed'] and proof['sdk_confirmation_observed'] and proof['image_sha256']==json.loads((r.parent/'candidate-build.json').read_text())['image']['sha256']
c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists();old=c.notify;loaded=False;points=set();handle=None;watch_data=bytearray();seen={};capture_id=None
v={'completed':False,'scope':'Physical conditional/count/step/log-only breakpoints, independent peer progress, invalid condition refusal and VM-generated float watchpoint-triggered digital capture; no external signal accuracy claim','cases':[],'stops':[],'faults':[],'capture_blocks':0,'fixture_hashes':{n:hashlib.sha256((r/n).read_bytes()).hexdigest() for n in ['conditional.sbp','watch-capture.sbp']}}
def save():out.write_text(json.dumps(v,indent=2)+'\n')
def done(name,**data):v['cases'].append(dict(name=name,passed=True,**data));save();print({'case_passed':name},flush=True)
def observe(m):
 global capture_id
 old(m);kind=m.WhichOneof('body')
 if kind=='stopped_at':v['stops'].append({'protothread':m.stopped_at.protothread,'position':m.stopped_at.position,'reason':m.stopped_at.reason,'sequence':m.stopped_at.sequence})
 if kind=='fault':v['faults'].append({'code':m.fault.code,'rows':m.fault.rows});raise RuntimeError('Unexpected physical fault')
 if kind=='samples' and handle is not None and m.samples.watchpoint==handle['watchpoint']:
  b=m.samples;assert b.watch_generation==handle['generation'];signature=b.SerializeToString(deterministic=True)
  if b.index in seen:assert seen[b.index]==signature;return
  assert b.index==len(seen) and b.capture_id and b.trigger_sample==0 and b.data and len(b.data)<=512 and len(b.data)%2==0
  if capture_id is None:capture_id=b.capture_id
  assert capture_id==b.capture_id
  if not b.last:assert len(b.data)==512
  seen[b.index]=signature;watch_data.extend(b.data);assert len(watch_data)<=20000;v['capture_blocks']=len(seen)
  if b.last:assert len(watch_data)==20000;v['watch_capture_completed']=True
c.notify=observe
def load(name):
 global loaded
 c.load(r/name);loaded=True;c.request('start',timeout=12)
def clear():
 global loaded,handle
 for ident in list(points):c.remove_breakpoint(ident);points.remove(ident)
 clear_program(c);loaded=False;handle=None
try:
 safe(c);assert not c.radio_control('status')['enabled'];v['boot_before']=int.from_bytes(c.read_setting(2),'little');v['crash_before']=int.from_bytes(c.read_setting(3),'little');v['archive_before']=archive(c)
 load('conditional.sbp')
 # Start acknowledges the successful five-second trial; wait10s in the fixture
 # so registration happens before any counted visit. Verify this precondition.
 ack=c.debug_control('pause',0);c.wait_stopped(0,after=ack.position,timeout=5,reason=2);initial=c.read_variables(0);v['before_registration']=initial;save();assert initial['locals'][0]==0 and initial['position']==8,'Fixture started counting before breakpoint registration'
 condition=bytes([op('PUSH_I8'),10,op('LOAD_L'),0,op('LT_I'),op('HALT')]);point=c.breakpoint(0,8,condition=condition,count=3);points.add(point);c.debug_control('resume',0)
 stop=c.wait_stopped(0,after=ack.position,timeout=8,reason=0);snap=c.read_variables(0);v['conditional_observation']={'stop':stop,'snapshot':snap};save();assert stop['position']==8 and snap['position']==8 and snap['locals'][0]==13 and not snap['error_code'];done('Breakpoint stops on third true visit, after eleven false visits',stop=stop,local0=snap['locals'][0])
 before=c.read_variables(0);again=c.read_variables(0);assert all(before[k]==again[k] for k in ['position','state','debug_flags','locals','stack','globals']);done('Paused snapshots do not change VM data')
 ack=c.debug_control('pause',1);c.wait_stopped(1,after=ack.position,timeout=5,reason=2);a=c.read_variables(1)['locals'][0];c.debug_control('resume',1);pump(c,.15);ack=c.debug_control('pause',1);c.wait_stopped(1,after=ack.position,timeout=5,reason=2);b=c.read_variables(1)['locals'][0];assert b>a and c.read_variables(0)['locals'][0]==13;c.debug_control('resume',1);done('Independent peer advances while the first PT is paused',before=a,after=b)
 ack=c.debug_control('step',0);step=c.wait_stopped(0,after=ack.position,timeout=5,reason=1);snap=c.read_variables(0);assert step['position']==10 and snap['position']==10 and snap['stack']==[13];done('Single step executes only LOAD_L and stops at next instruction',stop=step,stack=snap['stack'])
 c.remove_breakpoint(point);points.remove(point);c.debug_control('resume',0);mark=len(v['stops']);point=c.breakpoint(0,8,count=3,log_only=True);points.add(point);pump(c,.3);assert not any(x['protothread']==0 and x['reason']==0 for x in v['stops'][mark:]);ack=c.debug_control('pause',0);c.wait_stopped(0,after=ack.position,timeout=5,reason=2);snap=c.read_variables(0);assert snap['locals'][0]>13;done('Log-only breakpoint permits program progress',local0=snap['locals'][0]);c.remove_breakpoint(point);points.remove(point);c.debug_control('resume',0)
 codes={name:int(code,16) for code,name in re.findall(r'code:\s*(0x[0-9A-Fa-f]+),\s*name:\s*(\w+)',(W/'cpu-diagnostic-counters/firmware/definitions/errors.yaml').read_text())}
 bad=bytes([op('PUSH_I8'),1,op('STORE_L'),0,op('HALT')])
 for name,fn in [('Condition with side effect',lambda:c.breakpoint(0,8,condition=bad)),('Hit count above65535',lambda:c.request('breakpoint',protothread=0,position=8,count=65536))]:
  try:fn()
  except RuntimeError as error:assert f"0x{codes['DBG_INVALID_CONDITION']:04x}" in str(error),str(error);done(name+' refused',error=str(error))
  else:raise AssertionError(name+' accepted')
 clear();load('watch-capture.sbp');handle=c.watchpoint(0xFB12,compare=1,value=30,action=2,capture=dict(rows=4,analog=False,rate_hz=1000000,duration_ms=10,pre_percent=0));points.add(handle['watchpoint']);start=time.monotonic()
 while not v.get('watch_capture_completed') and time.monotonic()-start<15:c.keepalive();c.receive()
 assert v.get('watch_capture_completed') and len(watch_data)==20000 and not v['faults'];snap=c.read_variables(0);assert snap['state']==5 and snap['locals'][0]==0 and not snap['error_code'];done('Float threshold29to31 starts correlated10000sample1MHz capture',handle=handle,capture_id=capture_id,blocks=len(seen),bytes=len(watch_data),sha256=hashlib.sha256(watch_data).hexdigest(),signal_source='VM-generated float, static row2 input')
 clear();v['completed']=True
except BaseException as e:v['error']=repr(e);v['traceback']=traceback.format_exc();raise
finally:
 try:
  if loaded:clear()
  c.notify=old;v['final_status']=safe(c);v['boot_after']=int.from_bytes(c.read_setting(2),'little');v['crash_after']=int.from_bytes(c.read_setting(3),'little');v['archive_after']=archive(c);assert v['boot_after']==v['boot_before'] and v['crash_after']==v['crash_before'] and v['archive_after']==v['archive_before'];v['cleanup_completed']=True
 except BaseException as e:v['cleanup_error']=repr(e);raise
 finally:c.notify=old;save()
