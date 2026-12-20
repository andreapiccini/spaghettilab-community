import json,time,struct,hashlib,traceback,sys,statistics
from pathlib import Path
r=Path(__file__).resolve().parent;w=r.parents[1];sys.path.insert(0,str(w/'cpu-diagnostic-counters/firmware/tools'))
from vm_wake_decode import decode
c=EXISTING_CLIENT;previous=c.notify;raw_logs=bytearray();last_loss=0;loaded=False;recording=False;levels=None
v={'completed':False,'scope':'Same-image/boot R2+VM_TIMING diagnostic:60s gateOFF then60s gateON with same continued timed+integer work bytecode; elapsed stages/worst-per-second, not original VM07 acceptance or exclusive CPU','segments':[]}
u32=lambda x:x&0xffffffff
signed=lambda x:(x+0x80000000)%0x100000000-0x80000000
def save():(r/'result.json').write_text(json.dumps(v,indent=2)+'\n')
def notify(m):
 global last_loss
 if m.WhichOneof('body')=='log':
  assert m.log.lost>=last_loss,'Log lost counter decreased';last_loss=m.log.lost;raw_logs.extend(m.log.records)
 if previous:previous(m)
def wait(s):
 end=time.monotonic()+s
 while time.monotonic()<end:c.keepalive();c.receive()
def safe():
 s=c.status();rows=c.read_rows();assert s['program_state']==0 and s['board_mode']==1 and not s['running'];assert len(rows)==16 and all(x['mode']==0 and x['state']==0 and x['last_error']==0 for x in rows);return s
try:
 assert str(c.hello().unique_id)=='30962499065124';safe();v['boot_before']=int.from_bytes(c.read_setting(2),'little');levels=bytes(c.read_setting(0x0030));assert levels==bytes([2]*32);v['original_levels']=list(levels);c.notify=notify
 off=bytearray(levels);off[20]=1;c.set_log_levels(off);wait(2)
 package=r/'wake_and_work.sbp';v['package_sha256']=hashlib.sha256(package.read_bytes()).hexdigest();c.load(package);loaded=True;c.request('start',timeout=12);wait(1);ack=c.debug_control('pause',0);c.wait_stopped(0,after=ack.position,timeout=5,reason=2);snap=c.read_variables(0);v['phase_snapshot']=snap
 lines=(r/'wake_and_work.sbs').read_text().splitlines();jump_line=next(i+1 for i,x in enumerate(lines) if x.strip()=='JMP loop');pc=next(int(x.split()[0]) for x in (r/'wake_and_work.map').read_text().splitlines() if int(x.split()[1])==jump_line);assert snap['position']==pc and snap['locals'][0]>0,snap
 phase=u32(snap['locals'][1]-snap['locals'][0]*100000);v['phase_us_mod32']=phase;c.debug_control('resume',0);wait(2)
 for enabled in (False,True):
  changed=bytearray(levels);changed[20]=2 if enabled else 1;c.set_log_levels(changed);wait(2)
  c.recorder([0x0100,0x0202],duration_s=62);recording=True;anchor=int(c.request('ping',expected='pong').time_us);log_start=len(raw_logs);loss_start=last_loss;start=time.monotonic();samples=[]
  print({'stage':'observe_ON' if enabled else 'observe_OFF','seconds':60},flush=True)
  for n in range(31):
   status=c.status();assert status['running']==[0,1] and status['program_state']==4 and status['board_mode']==2;samples.append(status)
   if n<30:
    until=start+(n+1)*2
    while time.monotonic()<until:c.keepalive();c.receive()
  end_us=int(c.request('ping',expected='pong').time_us);wait(1);c.recorder(start=False);recording=False;trace=c.read_recorder(timeout=30);raw=trace.pop('data');label='on' if enabled else 'off';(r/(label+'-recorder.bin')).write_bytes(raw);logs=bytes(raw_logs[log_start:]);(r/(label+'-logs.bin')).write_bytes(logs)
  # Select scheduled counter events by phase, not first observed timestamp.
  counters=[];work=[]
  for stamp,net,reserved,value in struct.iter_unpack('<IHHI',raw):
   assert reserved==0 and net in (0x100,0x202)
   if net==0x100:
    due=u32(phase+(value-1)*100000);offset=signed(due-u32(anchor))
    if 0<=offset<60000000:counters.append({'value':value,'stamp':stamp,'due':due,'lateness_us':signed(stamp-due)})
   elif 0<=signed(stamp-u32(anchor))<60000000:work.append((stamp,value))
  assert len(counters)==600 and all(b['value']==a['value']+1 for a,b in zip(counters,counters[1:]));assert len(work)>=590
  elapsed=u32(work[-1][0]-work[0][0]);iterations=u32(work[-1][1]-work[0][1]);decoded=decode(logs,anchor,end_us,v['boot_before'],enabled,last_loss-loss_start);assert not decoded['issues'],decoded['issues']
  active=[]
  for x in decoded['windows']:
   if x['valid'] and 0<=signed(x['times_us_mod32'][4]-u32(anchor))<=signed(u32(end_us)-u32(anchor)):active.append(x)
  if enabled:assert len(active)>=50,('insufficient complete observed intervals',len(active))
  segment={'enabled':enabled,'anchor_us':anchor,'end_us':end_us,'active_seconds':(end_us-anchor)/1e6,'cpu_aggregate_mean':statistics.mean(x['cpu_load'] for x in samples),'samples':samples,'counter_events':counters,'timing_late_count':sum(abs(x['lateness_us'])>1000 for x in counters),'timing_max_us':max(abs(x['lateness_us']) for x in counters),'work_records':len(work),'iterations_per_second':iterations*1e6/elapsed,'work_elapsed_us':elapsed,'decoded':decoded,'active_observations':active,'lost':last_loss-loss_start,'recorder':{**trace,'bytes':len(raw),'sha256':hashlib.sha256(raw).hexdigest()}};v['segments'].append(segment);save();print({k:segment[k] for k in ['enabled','cpu_aggregate_mean','timing_late_count','timing_max_us','iterations_per_second']},flush=True)
 a,b=v['segments'];v['observer_throughput_change_percent']=(b['iterations_per_second']/a['iterations_per_second']-1)*100;v['observer_cpu_aggregate_delta_points']=b['cpu_aggregate_mean']-a['cpu_aggregate_mean'];v['completed']=True;save();print({'diagnostic_completed':True,'throughput_change_percent':v['observer_throughput_change_percent'],'aggregate_cpu_delta':v['observer_cpu_aggregate_delta_points']},flush=True)
except BaseException as e:v['error']=repr(e);v['traceback']=traceback.format_exc();save();raise
finally:
 try:
  if recording:c.recorder(start=False)
  if loaded:
   if c.status()['running']:c.request('stop',timeout=12)
   c.request('delete',confirm=True,timeout=12)
  if levels is not None:c.set_log_levels(levels);assert c.read_setting(0x0030)==levels
  v['final_status']=safe();v['boot_after']=int.from_bytes(c.read_setting(2),'little');assert v['boot_after']==v['boot_before'];v['cleanup_completed']=True
 except BaseException as e:v['cleanup_error']=repr(e);raise
 finally:
  c.notify=previous;(r/'all-logs.bin').write_bytes(raw_logs);save()
