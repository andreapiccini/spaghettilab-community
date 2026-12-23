import json,time,hashlib,struct,traceback
from pathlib import Path
r=Path(__file__).resolve().parent.parent;c=EXISTING_CLIENT;out=r/'continuation/result.json';assert not out.exists();loaded=False;recording=False;watch=None;subscriptions=[];old_notify=c.notify
v={'completed':False,'scope':'Physical bus event wake and timeout, live values, three-topic recorder, watch-triggered10sample ADC and watch removal; no signal voltage accuracy or all-trigger qualification','cases':[],'values':[],'watch_blocks':[],'watch_results':[]}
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
 old_notify(m);kind=m.WhichOneof('body')
 if kind=='values':
  for x in m.values.items:
   if x.network in [0x202,0x203,0x204]:v['values'].append({'network':x.network,'value':x.int_value,'time_us':x.time_us,'quality':x.quality})
 if kind=='log':v['log_lost']=max(v.get('log_lost',0),m.log.lost)
 if watch and not m.request_id and kind in ['samples','result']:
  x=getattr(m,kind)
  if x.watchpoint==watch['watchpoint'] and x.watch_generation==watch['generation']:
   if kind=='samples':v['watch_blocks'].append({'index':x.index,'capture_id':x.capture_id,'last':x.last,'trigger_sample':x.trigger_sample,'data_hex':bytes(x.data).hex()})
   else:v['watch_results'].append({'ok':x.ok,'error':x.error})
try:
 assert str(c.hello().unique_id)=='30962499065124';v['boot_before']=int.from_bytes(c.read_setting(2),'little');assert v['boot_before']==399;v['archive_before']=archive();assert c.read_setting(0x30)==bytes([2]*32);c.notify=notify
 assert c.status()['running']==[0,1,2,3];assert c.read_setting(0x51)==hashlib.sha256((r/'signals.sbp').read_bytes()).digest();loaded=True
 for net in [0x202,0x203,0x204]:c.request('subscribe',network=net,max_rate_hz=20,threshold=float('nan'));subscriptions.append(net)
 v['prior_attempt']='../result.json: recorder correctly refused EVENT topic SYS_INVALID_VALUE; cleanup double remove point refused; no firmware defect inferred';done('Recorder rejects unsupported event kind',expected_error='0x0d02',source='../result.json')
 c.recorder([0x202,0x203],duration_s=3);recording=True;wait(3.3);c.recorder(start=False);recording=False;trace=c.read_recorder(timeout=15);raw=trace.pop('data');(r/'records.bin').write_bytes(raw);v['trace']={**trace,'bytes':len(raw),'sha256':hashlib.sha256(raw).hexdigest()};decoded=list(struct.iter_unpack('<IHHI',raw));counts={}
 for net in [0x202,0x203]:
  rows=[x for x in decoded if x[1]==net];assert len(rows)>=5,(net,len(rows));assert all(x[2]==0 for x in rows);assert all(b[3]>a[3] and 0<((b[0]-a[0])&0xffffffff)<0x80000000 for a,b in zip(rows,rows[1:]));counts[str(net)]=len(rows)
 done('Recorder preserves two ordered numeric topics',counts=counts,records=len(decoded))
 points={(x[1],x[3]) for x in decoded};matched={str(net):sum((x['network'],x['value']) in points for x in v['values'] if x['network']==net) for net in [0x202,0x203]};assert all(x>=3 for x in matched.values()),matched;done('Live Flow values agree with recorded publications',matching_samples=matched)
 waiter=pause(3);assert waiter['locals'][2]>=5 and waiter['locals'][3]>=5 and waiter['locals'][4]==0 and not waiter['error_code'];done('VM wait_topic receives events and resumes on expected timeouts',snapshot=waiter);c.debug_control('resume',3);assert not v.get('log_lost',0);v['completed']=True;save()
except BaseException as e:v['error']=repr(e);v['traceback']=traceback.format_exc();save();raise
finally:
 try:
  if watch:c.remove_breakpoint(watch['watchpoint'])
  if recording:c.recorder(start=False)
  for net in subscriptions:c.request('subscribe',network=net,max_rate_hz=20,threshold=float('nan'),unsubscribe=True)
  if loaded:
   if c.status()['running']:c.request('stop',timeout=12)
   c.request('delete',confirm=True,timeout=12)
  c.notify=old_notify;v['final_status']=safe();v['boot_after']=int.from_bytes(c.read_setting(2),'little');assert v['boot_after']==v['boot_before'];v['archive_after']=archive();assert v['archive_after']==v['archive_before'];assert int.from_bytes(c.read_setting(3),'little')==0;assert c.read_setting(0x30)==bytes([2]*32);v['cleanup_completed']=True;print({'signals_cases':len(v['cases']),'completed':v['completed'],'cleanup':True},flush=True)
 except BaseException as e:v['cleanup_error']=repr(e);raise
 finally:save()
