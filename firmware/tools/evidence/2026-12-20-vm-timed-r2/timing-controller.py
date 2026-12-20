import json,time,struct,hashlib,traceback
from pathlib import Path
r=Path(__file__).resolve().parent;c=EXISTING_CLIENT;v={'completed':False,'scope':'VM07 actual MCU counter+busy program; independent phase from paused VM locals,100scheduled100ms publications in10s window,±1000us; does not use first observed publication to infer phase','criterion_passed':False};loaded=False;recording=False
u32=lambda x:x&0xffffffff
signed=lambda x:(x+0x80000000)%0x100000000-0x80000000
def save():(r/'result.json').write_text(json.dumps(v,indent=2)+'\n')
def wait(s):
 until=time.monotonic()+s
 while time.monotonic()<until:c.keepalive();c.receive()
def safe():
 s=c.status();rows=c.read_rows();assert s['program_state']==0 and s['board_mode']==1 and not s['running'];assert len(rows)==16 and all(x['mode']==0 and x['state']==0 and x['last_error']==0 for x in rows);return s
try:
 assert str(c.hello().unique_id)=='30962499065124';v['initial_status']=safe();v['boot_before']=int.from_bytes(c.read_setting(2),'little');p=r/'loop_and_counter.sbp';v['package_sha256']=hashlib.sha256(p.read_bytes()).hexdigest()
 c.load(p);loaded=True;c.request('start',timeout=12);s=c.status();assert s['program_state']==4 and s['running']==[0,1];wait(1)
 reply=c.debug_control('pause',0);v['pause_ack_fence']=reply.position;v['pause_stop']=c.wait_stopped(0,after=reply.position,timeout=5,reason=2);snap=c.read_variables(0);v['snapshot']=snap;assert snap['position']==36 and snap['locals'][0]>0,snap
 phase=u32(snap['locals'][1]-snap['locals'][0]*100000);v['independent_phase_us_mod32']=phase;c.debug_control('resume',0);wait(1)
 c.recorder([0x0100],duration_s=12);recording=True;anchor=int(c.request('ping',expected='pong').time_us);v['window_anchor_us']=anchor;save();wait(11)
 c.recorder(start=False);recording=False;trace=c.read_recorder(timeout=30);raw=trace.pop('data');(r/'counter-records.bin').write_bytes(raw);v['trace']={**trace,'bytes':len(raw),'sha256':hashlib.sha256(raw).hexdigest()};rows=[]
 for stamp,net,reserved,value in struct.iter_unpack('<IHHI',raw):
  assert net==0x100 and reserved==0
  due=u32(phase+(value-1)*100000);offset=signed(due-u32(anchor))
  if 0<=offset<10000000:rows.append({'value':value,'timestamp_us_mod32':stamp,'expected_us_mod32':due,'lateness_us':signed(stamp-due)})
 v['window_records']=rows;v['expected_count']=100;v['observed_count']=len(rows);v['ordered_values']=bool(rows) and all(b['value']==a['value']+1 for a,b in zip(rows,rows[1:]));v['outside_1000us']=[x for x in rows if abs(x['lateness_us'])>1000];v['maximum_absolute_error_us']=max([abs(x['lateness_us']) for x in rows] or [0]);v['criterion_passed']=len(rows)==100 and v['ordered_values'] and not v['outside_1000us'];v['short_criterion_passed']=v['criterion_passed'];v['short_completed']=True;save();print({'VM07_measurement_completed':True,'criterion_passed':v['criterion_passed'],'records':len(rows),'outside_1000us':len(v['outside_1000us']),'max_absolute_error_us':v['maximum_absolute_error_us']},flush=True)
 if v['short_criterion_passed']:
  # The program remains running; only the recorder starts a second window.
  print('Short timing screen passed; continuing same MCU program for60s',flush=True)
  c.recorder([0x0100],duration_s=62);recording=True;anchor=int(c.request('ping',expected='pong').time_us);wait(61)
  c.recorder(start=False);recording=False;trace=c.read_recorder(timeout=30);raw=trace.pop('data');(r/'counter-records-long.bin').write_bytes(raw);rows=[]
  for stamp,net,reserved,value in struct.iter_unpack('<IHHI',raw):
   assert net==0x100 and reserved==0
   due=u32(phase+(value-1)*100000);offset=signed(due-u32(anchor))
   if 0<=offset<60000000:rows.append({'value':value,'timestamp_us_mod32':stamp,'expected_us_mod32':due,'lateness_us':signed(stamp-due)})
  ordered=bool(rows) and all(b['value']==a['value']+1 for a,b in zip(rows,rows[1:]));outside=[x for x in rows if abs(x['lateness_us'])>1000]
  v['long_window']={'completed':True,'same_program_no_restart':True,'anchor_us':anchor,'expected_count':600,'observed_count':len(rows),'ordered_values':ordered,'outside_1000us':outside,'maximum_absolute_error_us':max([abs(x['lateness_us']) for x in rows] or [0]),'criterion_passed':len(rows)==600 and ordered and not outside,'records':rows,'trace':{**trace,'bytes':len(raw),'sha256':hashlib.sha256(raw).hexdigest()}}
  v['criterion_passed']=v['short_criterion_passed'] and v['long_window']['criterion_passed'];save();print({'VM07_long_completed':True,'criterion_passed':v['criterion_passed'],'outside_1000us':len(outside),'max_absolute_error_us':v['long_window']['maximum_absolute_error_us']},flush=True)
 v['completed']=True;save()

except BaseException as e:v['error']=repr(e);v['traceback']=traceback.format_exc();save();raise
finally:
 try:
  if recording:c.recorder(start=False)
  if loaded:
   if c.status()['running']:c.request('stop',timeout=12)
   c.request('delete',confirm=True,timeout=12)
  v['final_status']=safe();v['boot_after']=int.from_bytes(c.read_setting(2),'little');assert v['boot_after']==v['boot_before'];v['cleanup_completed']=True
 except BaseException as e:v['cleanup_error']=repr(e);raise
 finally:save()
