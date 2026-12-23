import json,time,hashlib,struct,traceback
from pathlib import Path
r=Path(__file__).resolve().parent;c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists();loaded=False;recording=False;subscriptions=[];old_notify=c.notify
v={'completed':False,'scope':'Physical60s three numeric signals, automatic recorder stop, exact partial reread and buffer reuse; real protocol heartbeat timeout releases debug pause without USB power cycling; no one-hour combined stress claim','cases':[],'values':[]}
def save():out.write_text(json.dumps(v,indent=2)+'\n')
def wait(seconds):
 until=time.monotonic()+seconds
 while time.monotonic()<until:c.keepalive();c.receive()
def safe():
 s=c.status();rows=c.read_rows();assert s['program_state']==0 and s['board_mode']==1 and not s['running'];assert len(rows)==16 and all(x['mode']==0 and x['state']==0 and not x['last_error'] for x in rows);return s
def archive():
 a=c.black_box();raw=a.pop('data');a['data_sha256']=hashlib.sha256(raw).hexdigest();return a
def done(name,**data):v['cases'].append({'name':name,'passed':True,**data});save();print({'case_passed':name},flush=True)
def pause(pt):
 ack=c.debug_control('pause',pt);c.wait_stopped(pt,after=ack.position,timeout=5,reason=2);return c.read_variables(pt)
def notify(m):
 old_notify(m)
 if m.WhichOneof('body')=='values':
  for x in m.values.items:
   if x.network in [0x202,0x203,0x205]:v['values'].append({'network':x.network,'value':x.int_value,'time_us':x.time_us,'quality':x.quality})
 if m.WhichOneof('body')=='log':v['log_lost']=max(v.get('log_lost',0),m.log.lost)
try:
 assert str(c.hello().unique_id)=='30962499065124';v['initial_status']=safe();v['boot_before']=int.from_bytes(c.read_setting(2),'little');assert v['boot_before']==399;v['archive_before']=archive();assert c.read_setting(0x30)==bytes([2]*32);c.notify=notify
 p=r/'signals.sbp';v['package_sha256']=hashlib.sha256(p.read_bytes()).hexdigest();c.load(p);loaded=True;c.request('start',timeout=12);wait(2)
 before=pause(0);assert before['debug_flags']&1;v['heartbeat_timeout_begin']=time.monotonic();end=time.monotonic()+4.2
 while time.monotonic()<end:c.serial.read(4096)
 assert str(c.hello().unique_id)=='30962499065124';wait(.2);after=pause(0);assert after['locals'][0]>before['locals'][0],(before,after);c.debug_control('resume',0);done('Real heartbeat timeout releases debugger pause; Hello does not deploy/start',before=before['locals'][0],after=after['locals'][0],host_gap_s=time.monotonic()-v['heartbeat_timeout_begin'])
 for net in [0x202,0x203,0x205]:c.request('subscribe',network=net,max_rate_hz=20,threshold=float('nan'));subscriptions.append(net)
 v['mcu_before_recorder_us']=int(c.request('ping',expected='pong').time_us);c.recorder([0x202,0x203,0x205],duration_s=60);recording=True;v['recording_start_host']=time.monotonic();save();print('Three-signal recorder physical60s started',flush=True);wait(60.4);v['recording_end_host']=time.monotonic();v['mcu_after_recorder_us']=int(c.request('ping',expected='pong').time_us);assert v['mcu_after_recorder_us']-v['mcu_before_recorder_us']>=60000000
 trace=c.read_recorder(timeout=30);recording=False;raw=trace.pop('data');(r/'records.bin').write_bytes(raw);v['trace']={**trace,'bytes':len(raw),'sha256':hashlib.sha256(raw).hexdigest()};decoded=list(struct.iter_unpack('<IHHI',raw));counts={};points={(x[1],x[3]) for x in decoded}
 for net in [0x202,0x203,0x205]:
  rows=[x for x in decoded if x[1]==net];assert len(rows)>200,(net,len(rows));assert all(x[2]==0 for x in rows);assert all(b[3]>a[3] and 0<((b[0]-a[0])&0xffffffff)<0x80000000 for a,b in zip(rows,rows[1:]));counts[str(net)]=len(rows)
 matched={str(net):sum((x['network'],x['value']) in points for x in v['values'] if x['network']==net) for net in [0x202,0x203,0x205]};assert all(x>100 for x in matched.values());assert not v.get('log_lost',0);done('Automatic60s stop and three ordered signals agree with live USB',counts=counts,live_matches=matched,records=len(decoded))
 wait(.2);suffix=c.read_recorder(from_index=trace['first_index']+10,timeout=30);data=suffix.pop('data');assert data==raw[120:] and suffix['first_index']==trace['first_index']+10 and suffix['records']==trace['records']-10;done('Recorder cursor returns exact unchanged suffix',first=suffix['first_index'],records=suffix['records']);wait(.2)
 c.recorder([0x202],duration_s=1);recording=True;wait(1.3);again=c.read_recorder(timeout=12);recording=False;data=again.pop('data');assert again['records']>=5 and again['networks']==[0x202];done('Recorder storage reused for a new independent recording',records=again['records'],bytes=len(data))
 v['completed']=True;save()
except BaseException as e:v['error']=repr(e);v['traceback']=traceback.format_exc();save();raise
finally:
 try:
  if recording:c.recorder(start=False)
  for net in subscriptions:c.request('subscribe',network=net,max_rate_hz=20,threshold=float('nan'),unsubscribe=True)
  if loaded:
   if c.status()['running']:c.request('stop',timeout=12)
   c.request('delete',confirm=True,timeout=12)
  c.notify=old_notify;v['final_status']=safe();v['boot_after']=int.from_bytes(c.read_setting(2),'little');assert v['boot_after']==v['boot_before'];v['archive_after']=archive();assert v['archive_after']==v['archive_before'];assert int.from_bytes(c.read_setting(3),'little')==0;assert c.read_setting(0x30)==bytes([2]*32);v['cleanup_completed']=True;print({'recorder60_cases':len(v['cases']),'completed':v['completed'],'cleanup':True},flush=True)
 except BaseException as e:v['cleanup_error']=repr(e);raise
 finally:save()
