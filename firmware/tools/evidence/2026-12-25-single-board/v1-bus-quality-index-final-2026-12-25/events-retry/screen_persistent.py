import json as _guard_json
from pathlib import Path as _GuardPath
_guard_proof=_guard_json.loads((_GuardPath(__file__).resolve().parents[1]/'candidate-install-1/result.json').read_text())
assert _guard_proof['completed'] and _guard_proof['sdk_confirmation_observed'] and _guard_proof['image_sha256']=='5078be519ea0ef27d58a687708870ba9f1170537bc2beab5bcfba42fc48cbfc3'
import json,time,sys,hashlib,traceback
from pathlib import Path
r=Path(__file__).resolve().parent;sys.path.insert(0,str(r.parent));from bench_common import *
c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists();old=c.notify;loaded=False;subs=set();nets=list(range(64272,64277));points={n:[] for n in nets};v={'completed':False,'scope':'Physical VM-generated integer/event/bytes topics, rate/deadband/threshold, GOOD/STALE recovery, refusal and unsubscribe; no external signals','cases':[]}
def save():out.write_text(json.dumps(v,indent=2)+'\n')
def done(name,**data):v['cases'].append({'name':name,'passed':True,**data});save();print({'case_passed':name},flush=True)
def observe(m):
 old(m)
 kind=m.WhichOneof('body')
 if kind in ('values','event'):
  for x in (m.values.items if kind=='values' else [m.event]):
   if x.network in points:
    kind=x.WhichOneof('data');data=getattr(x,kind);data=data.hex() if isinstance(data,bytes) else data;points[x.network].append({'time_us':int(x.time_us),'quality':x.quality,'kind':kind,'value':data})
def subscribe(net,rate=0,deadband=0,threshold=float('nan')):
 c.request('subscribe',network=net,max_rate_hz=rate,deadband=deadband,threshold=threshold);subs.add(net)
def expect(name,fn,code):
 try:fn()
 except RuntimeError as e:assert f'0x{code:04x}' in str(e),str(e);done(name,error=str(e))
 else:raise AssertionError(name+' accepted')
def write_vm_topic():
 # Write is defined on the wire but absent from this CLI's send-name table.
 # Use the same exclusive client/parser/session and a fresh request id.
 c.request_id=c.request_id%0xffffffff+1;ident=c.request_id
 message=c.proto.Frame(request_id=ident,target_board=c.board)
 message.write.CopyFrom(c.proto.Write(network=nets[0],int_value=12345))
 c._write_message(message);c._last_request=message
 until=time.monotonic()+6
 while time.monotonic()<until:
  c.keepalive();reply=c.receive()
  if reply is None or reply.request_id!=ident:continue
  kind=reply.WhichOneof('body')
  if kind=='error':raise RuntimeError(f'write: error 0x{reply.error.code:04x}')
  assert kind=='result',kind
  if not reply.result.ok or reply.result.error:raise RuntimeError(f'write: error 0x{reply.result.error:04x}')
  return reply.result
 raise TimeoutError('Write: no reply; no automatic replay')
try:
 safe(c);assert not c.radio_control('status')['enabled'];v['boot_before']=int.from_bytes(c.read_setting(2),'little');v['crash_before']=int.from_bytes(c.read_setting(3),'little');v['archive_before']=archive(c);c.notify=observe
 c.load(r/'events.sbp');loaded=True;c.request('start',timeout=15)
 subscribe(nets[0],5);subscribe(nets[1],threshold=4.5)
 for net in nets[2:]:subscribe(net)
 pump(c,9)
 a=points[nets[0]];assert len(a)>=8;d=[b['time_us']-a['time_us'] for a,b in zip(a,a[1:])];assert min(d)>=200000;done('5Hz rate limit at20Hz nominal publisher',samples=len(a),minimum_interval_us=min(d))
 a=points[nets[1]];assert len(a)>=4;assert all((x['value']<4.5)!=(y['value']<4.5) for x,y in zip(a,a[1:]));done('Threshold crossings in both directions',values=[x['value'] for x in a])
 a=points[nets[2]];assert len(a)>=20 and all(y['value']==x['value']+1 for x,y in zip(a,a[1:]));done('Event delivery preserves order without duplicates in this load',samples=len(a),first=a[0]['value'],last=a[-1]['value'])
 a=points[nets[3]];assert len(a)>=20 and all(x['kind']=='bytes_value' and x['value']=='123456' for x in a);done('Three-byte values preserved',samples=len(a),hex_payload='123456')
 snap=c.read_variables(1);assert snap['state']==5 and not snap['error_code'];assert snap['locals'][:4]==[1,123,0,123],snap;qualities=[x['quality'] for x in points[nets[4]]];assert 0 in qualities and 1 in qualities;done('Stale value retained then GOOD on republish',reader_locals=snap['locals'][:4],observed_qualities=qualities)
 subscribe(nets[0],deadband=5);pump(c,.3);mark=len(points[nets[0]]);pump(c,3);a=points[nets[0]][mark:];assert len(a)>=3 and all(y['value']-x['value']>=5 for x,y in zip(a,a[1:]));done('Deadband suppresses smaller integer changes',values=[x['value'] for x in a])
 expect('Negative deadband refused',lambda:c.request('subscribe',network=nets[0],deadband=-1,threshold=float('nan')),0x0706)
 expect('Infinite threshold refused',lambda:c.request('subscribe',network=nets[0],threshold=float('inf')),0x0706)
 expect('Unknown topic refused',lambda:c.request('subscribe',network=65535,threshold=float('nan')),0x0702)
 expect('Flow cannot write VM-owned topic',write_vm_topic,0x0705)
 expect('Recorder rejects event selection',lambda:c.request('recorder',start=True,networks=[nets[2]],duration_s=1),0x0d02)
 expect('Recorder rejects bytes selection',lambda:c.request('recorder',start=True,networks=[nets[3]],duration_s=1),0x0d02)
 expect('Recorder rejects duplicate selection',lambda:c.request('recorder',start=True,networks=[nets[0],nets[0]],duration_s=1),0x0d02)
 expect('Recorder rejects empty selection',lambda:c.request('recorder',start=True,networks=[],duration_s=1),0x0d02)
 c.request('subscribe',network=nets[0],unsubscribe=True);subs.remove(nets[0]);pump(c,.3);mark=len(points[nets[0]]);pump(c,1);assert len(points[nets[0]])==mark;done('Unsubscribe drains queued topic values and stops further delivery')
 v['completed']=True
except BaseException as e:v['error']=repr(e);v['traceback']=traceback.format_exc();raise
finally:
 try:
  for net in subs:c.request('subscribe',network=net,unsubscribe=True)
  if loaded:clear_program(c)
  c.notify=old;v['final_status']=safe(c);v['boot_after']=int.from_bytes(c.read_setting(2),'little');v['crash_after']=int.from_bytes(c.read_setting(3),'little');v['archive_after']=archive(c);assert v['boot_after']==v['boot_before'] and v['crash_after']==v['crash_before'] and v['archive_after']==v['archive_before'];v['cleanup_completed']=True
 except BaseException as e:v['cleanup_error']=repr(e);raise
 finally:c.notify=old;(r/'values.json').write_text(json.dumps(points,indent=2)+'\n');save()
