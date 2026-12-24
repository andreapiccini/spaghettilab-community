import json,time,hashlib,struct,sys,traceback,math
from pathlib import Path
r=Path(__file__).resolve().parent
sys.path.insert(0,str(r.parent));from bench_common import *
c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists()
params=json.loads((r/'parameters.json').read_text());seconds=params['duration_s'];nets=params['selected']
v={'completed':False,'target_seconds':seconds,'scope':'Physical recorder continuity/ring/cursor/reuse on16numeric networks, nominal100Hz total; WiFi+BLE READY, USB controller, no electrical outputs or debugger in window','safety_events':[],'live_points':0,'max_memory_percent':0}
loaded=recording=False;old_notify=c.notify;subscriptions=[]
def save():
 p=out.with_suffix('.tmp');p.write_text(json.dumps(v,indent=2)+'\n');p.replace(out)
def observe(m):
 old_notify(m)
 if m.WhichOneof('body')=='values':
  for x in m.values.items:
   if x.network==nets[0]:
    point={'value':x.int_value,'time_us':int(x.time_us),'quality':x.quality}
    with (r/'live.jsonl').open('a') as f:f.write(json.dumps(point)+'\n')
    v['live_points']+=1
   if x.network==12 and x.WhichOneof('data')=='real_value':v['max_memory_percent']=max(v['max_memory_percent'],float(x.real_value))
 if m.WhichOneof('body')=='log' and len(m.log.records)%16==0:
  for row in struct.iter_unpack('<IHBBii',m.log.records):
   if row[1]==0xf008:v['safety_events'].append(list(row))
def download(cursor=0,name='trace'):
 t=time.monotonic();a=c.read_recorder(from_index=cursor,timeout=90);raw=a.pop('data')
 (r/(name+'.bin')).write_bytes(raw)
 v[name]={**a,'bytes':len(raw),'sha256':hashlib.sha256(raw).hexdigest(),'host_seconds':time.monotonic()-t}
 return a,raw
try:
 if seconds>=3600:
  pre=json.loads((r.parent/'recorder-short-armed/result.json').read_text());assert pre['completed'] and pre['cleanup_completed']
 safe(c);now=int(c.request('ping',expected='pong').time_us);remaining=((now//2**32+1)*2**32-now)/1000000;assert 30<remaining<900,('Boundary not within bounded autonomous window',remaining);seconds=math.ceil(remaining)+15;v['target_seconds']=seconds;v['wrap_target_us']=(now//2**32+1)*2**32;v['boot_before']=int.from_bytes(c.read_setting(2),'little');v['crash_before']=int.from_bytes(c.read_setting(3),'little');v['archive_before']=archive(c);v['both_ready']=start_both(c,{})
 c.notify=observe;v['package_sha256']=hashlib.sha256((r/'signals.sbp').read_bytes()).hexdigest();c.load(r/'signals.sbp');loaded=True;c.request('start',timeout=12)
 v['device_before_us']=int(c.request('ping',expected='pong').time_us);c.recorder(nets,duration_s=seconds);recording=True;start=time.monotonic();v['started_host_monotonic']=start
 for net,rate in [(nets[0],2),(12,1)]:c.request('subscribe',network=net,max_rate_hz=rate,threshold=float('nan'));subscriptions.append((net,rate))
 next_check=start;next_progress=start;save()
 while time.monotonic()-start<seconds+1:
  if (r.parent/'STOP_REQUESTED').exists():raise RuntimeError('Stopped by user; duration not qualified')
  pump(c,.5)
  if time.monotonic()>=next_check:
   v['last_status']=c.status();assert v['last_status']['running']==[0],v['last_status'];radio=c.radio_control('status');assert radio['wifi_state']==radio['ble_state']==2;assert not v['safety_events'];assert v['max_memory_percent']<=95
   v['elapsed']=time.monotonic()-start;save();next_check=time.monotonic()+5
  if time.monotonic()>=next_progress:print({'recorder_seconds':round(time.monotonic()-start,1),'live_points':v['live_points'],'max_memory':v['max_memory_percent']},flush=True);next_progress=time.monotonic()+60
 v['elapsed']=time.monotonic()-start;v['device_after_us']=int(c.request('ping',expected='pong').time_us)
 assert v['device_after_us']-v['device_before_us']>=seconds*1000000
 trace,raw=download();recording=False;rows=list(struct.iter_unpack('<IHHI',raw));assert len(rows)>=16 and len(rows)==trace['records']
 gaps=[];wraps=0
 for index,(stamp,net,reserved,value) in enumerate(rows):
  ordinal=trace['first_index']+index
  assert not reserved and value==ordinal and net==nets[ordinal%16],(index,ordinal,net,value)
  if index:
   gap=(stamp-rows[index-1][0])&0xffffffff;assert 0<gap<0x80000000;gaps.append(gap);wraps+=stamp<rows[index-1][0]
 if seconds>=3600:assert trace['records']==43690 and trace['first_index']>0 and rows[-1][3]>65535
 v['continuity']={'first_ordinal':trace['first_index'],'last_value':rows[-1][3],'retained':len(rows),'all_values_match_absolute_ordinals':True,'all16networks':trace['networks']==nets,'raw_timestamp_u32_wraps_retained':wraps,'device_u32_boundaries_crossed':v['device_after_us']//2**32-v['device_before_us']//2**32,'observed_gap_min_us':min(gaps),'observed_gap_max_us':max(gaps),'observed_gap_mean_us':sum(gaps)/len(gaps),'timing_requirement_qualified':False}
 assert trace['networks']==nets
 suffix,data=download(trace['first_index']+trace['records']-8,'suffix');assert suffix['records']==8 and data==raw[-96:]
 try:c.read_recorder(from_index=trace['first_index']+trace['records']+1,timeout=5)
 except RuntimeError as e:assert '0x0d02' in str(e);v['future_cursor_rejected']=str(e)
 else:raise AssertionError('Future cursor accepted')
 c.recorder([nets[-1]],duration_s=2);recording=True;pump(c,2.4);reuse,data=download(name='reuse');recording=False;assert reuse['first_index']==0 and reuse['records']>5 and reuse['networks']==[nets[-1]]
 ack=c.debug_control('pause',0);c.wait_stopped(0,after=ack.position,timeout=5,reason=2);snap=c.read_variables(0);assert not snap['error_code'] and snap['locals'][0]>rows[-1][3];v['final_program_counter']=snap['locals'][0]
 assert wraps>=1 and v['continuity']['device_u32_boundaries_crossed']>=1, 'No actual32bit timestamp boundary retained';v['timestamp_rollover_qualified']=True
 v['completed']=True;save();print({'recorder_pass':True,'seconds':v['elapsed'],'records':trace['records'],'first':trace['first_index']},flush=True)
except BaseException as e:v['error']=repr(e);v['traceback']=traceback.format_exc();save();raise
finally:
 try:
  if recording:c.recorder(start=False)
  for net,rate in subscriptions:c.request('subscribe',network=net,max_rate_hz=rate,threshold=float('nan'),unsubscribe=True)
  if loaded:clear_program(c)
  if 'boot_before' in v:
   c.radio_control('stop');pump(c,.5);c.notify=old_notify;v['final_status']=safe(c);v['boot_after']=int.from_bytes(c.read_setting(2),'little');v['crash_after']=int.from_bytes(c.read_setting(3),'little');v['archive_after']=archive(c);assert v['boot_after']==v['boot_before'] and v['crash_after']==v['crash_before'] and v['archive_after']==v['archive_before'];v['cleanup_completed']=True
 except BaseException as e:v['cleanup_error']=repr(e);raise
 finally:c.notify=old_notify;save()
