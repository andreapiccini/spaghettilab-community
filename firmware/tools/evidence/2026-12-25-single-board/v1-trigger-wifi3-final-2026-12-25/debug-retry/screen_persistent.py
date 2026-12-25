import json as _guard_json
from pathlib import Path as _GuardPath
_guard_proof=_guard_json.loads((_GuardPath(__file__).resolve().parents[1]/'candidate-install-1/result.json').read_text())
assert _guard_proof['completed'] and _guard_proof['sdk_confirmation_observed'] and _guard_proof['image_sha256']=='3b5aefebb147ecbf5540c0afb0512383aab5c24a0d77ad381702b3ced36ce7d1'
import json,time,sys,traceback
from pathlib import Path
r=Path(__file__).resolve().parent
sys.path.insert(0,str(r.parent))
from bench_common import *
c=EXISTING_CLIENT
out=r/'result.json'
assert not out.exists()
v={'completed':False,'scope':'Physical debug pool capacity, slot reuse, watch generations and invalid requests; no electrical outputs','cases':[]}
loaded=False
points=set()
def save():out.write_text(json.dumps(v,indent=2)+'\n')
def done(name,**data):
 v['cases'].append({'name':name,'passed':True,**data});save();print({'case_passed':name},flush=True)
def expect(name,fn,code):
 try:fn()
 except RuntimeError as e:
  assert f'0x{code:04x}' in str(e),str(e)
  done(name,error=str(e))
 else:raise AssertionError(name+' accepted')
try:
 safe(c)
 assert not c.radio_control('status')['enabled']
 v['boot_before']=int.from_bytes(c.read_setting(2),'little')
 v['crash_before']=int.from_bytes(c.read_setting(3),'little')
 v['archive_before']=archive(c)
 c.load(r.parent/'events-retry/events.sbp');loaded=True
 c.request('start',timeout=15)
 ids=[]
 for _ in range(16):
  ident=c.breakpoint(0,0,condition=bytes([0x01,0,0x56]));points.add(ident);ids.append(ident)
 assert sorted(ids)==list(range(16)),ids
 expect('Seventeenth breakpoint refused',lambda:c.breakpoint(0,0,condition=bytes([0x01,0,0x56])),0x0a02)
 c.remove_breakpoint(7);points.remove(7)
 ident=c.breakpoint(0,0,condition=bytes([0x01,0,0x56]));points.add(ident)
 assert ident==7
 done('Sixteen breakpoint slots and reuse',ids=ids,reused=ident)
 for ident in list(points):c.remove_breakpoint(ident);points.remove(ident)
 handles=[]
 for _ in range(8):
  handle=c.watchpoint(64272,compare=3,value=-1,action=1);points.add(handle['watchpoint']);handles.append(handle)
 assert sorted(h['watchpoint'] for h in handles)==list(range(16,24)),handles
 expect('Ninth watchpoint refused',lambda:c.watchpoint(64272,compare=3,value=-1,action=1),0x0a02)
 first=handles[0];c.remove_breakpoint(first['watchpoint']);points.remove(first['watchpoint'])
 reused=c.watchpoint(64272,compare=3,value=-1,action=1);points.add(reused['watchpoint'])
 assert reused['watchpoint']==first['watchpoint'] and reused['generation']!=first['generation']
 done('Eight watchpoint slots and generation changes on reuse',handles=handles,reused=reused)
 for ident in list(points):c.remove_breakpoint(ident);points.remove(ident)
 expect('Invalid protothread refused',lambda:c.request('breakpoint',protothread=32,position=0),0x0a01)
 expect('Invalid instruction position refused',lambda:c.breakpoint(0,0xffffffff),0x0a01)
 expect('Invalid point id refused',lambda:c.request('remove_breakpoint',id=24),0x0a01)
 expect('Watch compare out of range refused',lambda:c.request('watchpoint',network=64272,compare=4,action=1),0x0d02)
 expect('Watch action out of range refused',lambda:c.request('watchpoint',network=64272,compare=3,value=-1,action=3),0x0d02)
 expect('Watch NaN comparison refused',lambda:c.request('watchpoint',network=64272,compare=3,value=float('nan'),action=1),0x0706)
 pump(c,.3)
 assert 0 in c.status()['running']
 done('Program remains running with no debug stop requested')
 clear_program(c);loaded=False
 v['completed']=True
except BaseException as e:
 v['error']=repr(e);v['traceback']=traceback.format_exc();raise
finally:
 try:
  for ident in list(points):c.remove_breakpoint(ident);points.remove(ident)
  if loaded:clear_program(c)
  v['final_status']=safe(c)
  v['boot_after']=int.from_bytes(c.read_setting(2),'little')
  v['crash_after']=int.from_bytes(c.read_setting(3),'little')
  v['archive_after']=archive(c)
  assert v['boot_after']==v['boot_before'] and v['crash_after']==v['crash_before'] and v['archive_after']==v['archive_before']
  v['cleanup_completed']=True
 except BaseException as e:v['cleanup_error']=repr(e);raise
 finally:save()
