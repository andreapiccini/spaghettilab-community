import json,time,struct,hashlib,statistics,math,traceback
from pathlib import Path
r=Path(__file__).resolve().parent;c=EXISTING_CLIENT;v={'completed':False,'scope':'Same image/boot relative absolute1ms deadline,30s gateOFF only, followed by30s multi-wait;1000samples each with compute. Includes actual after-read timestamp for correlation.','segments':[]};loaded=False;recording=False
signed=lambda x:(x+0x80000000)%0x100000000-0x80000000
original=None
def save():(r/'result.json').write_text(json.dumps(v,indent=2)+'\n')
def safe():
 s=c.status();rows=c.read_rows();assert s['program_state']==0 and s['board_mode']==1 and not s['running'];assert len(rows)==16 and all(x['mode']==0 and x['state']==0 and not x['last_error'] for x in rows);return s
def cleanup():
 global loaded,recording
 if recording:c.recorder(start=False);recording=False
 if loaded:
  if c.status()['program_state']==4:c.request('stop',timeout=12)
  c.request('delete',confirm=True,timeout=12);loaded=False
 safe()
def stats(a):
 a=sorted(a);return dict(min=a[0],median=statistics.median(a),p95=a[math.ceil(.95*len(a))-1],p99=a[math.ceil(.99*len(a))-1],max=a[-1])
try:
 assert str(c.hello().unique_id)=='30962499065124';safe();v['boot_before']=int.from_bytes(c.read_setting(2),'little');original=c.read_setting(0x30);assert original==bytes([2]*32)
 for mode in ('off',):
  levels=bytearray(original);levels[7]=1;c.set_log_levels(levels)
  if mode=='on':c.set_log_levels(original)
  warm=time.monotonic()+2
  while time.monotonic()<warm:c.keepalive();c.receive()
  p=r/'relative.sbp';c.load(p);loaded=True;c.request('start',timeout=12);c.recorder([0x320,0x321,0x322,0x323,0x202],duration_s=32);recording=True;start=time.monotonic();anchor=int(c.request('ping',expected='pong').time_us)
  print({'stage':'deadline_lock_trace','gate':mode,'seconds':30},flush=True)
  while time.monotonic()<start+30:c.keepalive();c.receive()
  c.recorder(start=False);recording=False;trace=c.read_recorder(timeout=30);raw=trace.pop('data');(r/(mode+'-records.bin')).write_bytes(raw);groups={0x320:[],0x321:[],0x322:[],0x323:[]};work=[]
  for stamp,net,reserved,value in struct.iter_unpack('<IHHI',raw):
   assert not reserved
   if net in groups:groups[net].append((stamp,value))
   else:assert net==0x202;work.append((stamp,value))
  assert all(len(a)==1000 for a in groups.values()),[(k,len(a)) for k,a in groups.items()];assert [a[1] for a in groups[0x322]]==list(range(1000,0,-1))
  pairs=[dict(index=i+1,before_us=signed(b[1]),after_us=signed(a[1]),after_time=t[1],deadline_us=(t[1]-signed(a[1]))&0xffffffff,publication_stamp=a[0]) for i,(b,a,t) in enumerate(zip(groups[0x320],groups[0x321],groups[0x323]))]
  assert len(work)>2 and all(b[1]>a[1] for a,b in zip(work,work[1:]));rate=(work[-1][1]-work[0][1])*1e6/((work[-1][0]-work[0][0])&0xffffffff)
  seg=dict(mode=mode,package_sha256=hashlib.sha256(p.read_bytes()).hexdigest(),anchor_us=anchor,samples=1000,before_stats_us=stats([x['before_us'] for x in pairs]),after_stats_us=stats([x['after_us'] for x in pairs]),already_late_before_call=sum(x['before_us']>=0 for x in pairs),early_after_call=sum(x['after_us']<0 for x in pairs),over1ms=[x for x in pairs if x['after_us']>1000],pairs=pairs,iterations_per_second=rate,work_records=len(work),trace={**trace,'bytes':len(raw),'sha256':hashlib.sha256(raw).hexdigest()});v['segments'].append(seg);save();print({k:seg[k] for k in ('mode','after_stats_us','iterations_per_second')},flush=True);cleanup()
 v['boot_after']=int.from_bytes(c.read_setting(2),'little');assert v['boot_before']==v['boot_after'];v['completed']=True;save()
except BaseException as e:v['error']=repr(e);v['traceback']=traceback.format_exc();save();raise
finally:
 cleanup();v['cleanup_completed']=True;c.set_log_levels(original);v['levels_restored']=True;save()
