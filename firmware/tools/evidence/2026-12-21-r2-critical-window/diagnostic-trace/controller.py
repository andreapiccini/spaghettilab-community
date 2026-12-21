import json,time,struct,hashlib,statistics,math,traceback
from pathlib import Path
r=Path(__file__).resolve().parent;c=EXISTING_CLIENT;v={'completed':False,'scope':'Physical fourPT workload:1/10/100ms waits and compute;18s diagnostic captureON,1000/200/50samples with added after-read publications; not same package as original multiOFF. Call span includes timestamp/setup; lifecycle outside window. No GPIO timing claim.','groups':[]};loaded=False;recording=False;original=None
signed=lambda x:(x+0x80000000)%0x100000000-0x80000000
def save():(r/'result.json').write_text(json.dumps(v,indent=2)+'\n')
def wait(t):
 until=time.monotonic()+t
 while time.monotonic()<until:c.keepalive();c.receive()
def safe():
 s=c.status();rows=c.read_rows();assert s['program_state']==0 and s['board_mode']==1 and not s['running'];assert len(rows)==16 and all(x['mode']==0 and x['state']==0 and not x['last_error'] for x in rows);return s
def stats(a):
 a=sorted(a);return dict(min=a[0],median=statistics.median(a),p95=a[math.ceil(.95*len(a))-1],p99=a[math.ceil(.99*len(a))-1],max=a[-1])
try:
 assert str(c.hello().unique_id)=='30962499065124';safe();original=c.read_setting(0x30);levels=bytearray(original);levels[7]=1;c.set_log_levels(levels);c.set_log_levels(original);wait(2);v['boot_before']=int.from_bytes(c.read_setting(2),'little')
 p=r/'multi.sbp';v['package_sha256']=hashlib.sha256(p.read_bytes()).hexdigest();c.load(p);loaded=True;c.request('start',timeout=12);v['initial_running_status']=c.status();assert v['initial_running_status']['program_state']==4
 topics=[0x410,0x411,0x412,0x420,0x421,0x422,0x430,0x431,0x432,0x202];c.recorder(topics,duration_s=20);recording=True;v['anchor_us']=int(c.request('ping',expected='pong').time_us);print('Physical multi-wait diagnostic capture18s started',flush=True);wait(18);c.recorder(start=False);recording=False;trace=c.read_recorder(timeout=30);raw=trace.pop('data');(r/'records.bin').write_bytes(raw);g={x:[] for x in topics}
 for stamp,net,reserved,value in struct.iter_unpack('<IHHI',raw):assert not reserved and net in g;g[net].append((stamp,value))
 for name,base,ms,count in [('fast',0x410,1,1000),('medium',0x420,10,200),('slow',0x430,100,50)]:
  a=[signed(x[1]) for x in g[base]];assert len(a)==count and [x[1] for x in g[base+1]]==list(range(count,0,-1));v['groups'].append(dict(name=name,requested_ms=ms,samples=count,extra_us=stats(a),early=sum(x<0 for x in a),over1ms=sum(x>1000 for x in a),pairs=[dict(index=i+1,extra_us=x,after_us=g[base+2][i][1],before_us=(g[base+2][i][1]-ms*1000-x)&0xffffffff) for i,x in enumerate(a)]))
 v['trace']={**trace,'bytes':len(raw),'sha256':hashlib.sha256(raw).hexdigest()};v['timing_passed']=all(not x['early'] and not x['over1ms'] for x in v['groups']);save();print({'multi_wait_groups':[{k:x[k] for k in ('name','requested_ms','samples','extra_us','early','over1ms')} for x in v['groups']],'timing_passed':v['timing_passed']},flush=True)
 v['completed']=True;save()
except BaseException as e:v['error']=repr(e);v['traceback']=traceback.format_exc();save();raise
finally:
 try:
  if recording:c.recorder(start=False)
  if loaded:
   if c.status()['program_state']==4:c.request('stop',timeout=12)
   c.request('delete',confirm=True,timeout=12)
  v['final_status']=safe();v['boot_after']=int.from_bytes(c.read_setting(2),'little');assert v['boot_after']==v['boot_before'];v['cleanup_completed']=True
  if original is not None:c.set_log_levels(original);v['levels_restored']=True
 finally:save()
