import json,time,struct,hashlib,traceback
from pathlib import Path
r=Path(__file__).resolve().parent;c=EXISTING_CLIENT;v={'completed':False,'scope':'Diagnostic timer-only bytecode on restored ordinary25d53; no concurrent busy context; first time_now of each timed turn versus publication timestamp; extra topic/instructions, not original VM07 acceptance and not causal attribution among guards,maintenance,locks,IRQs','acceptance_claim':False};loaded=False;recording=False
u32=lambda x:x&0xffffffff
signed=lambda x:(x+0x80000000)%0x100000000-0x80000000
def save():(r/'result.json').write_text(json.dumps(v,indent=2)+'\n')
def wait(s):
 until=time.monotonic()+s
 while time.monotonic()<until:c.keepalive();c.receive()
def safe():
 s=c.status();rows=c.read_rows();assert s['program_state']==0 and s['board_mode']==1 and not s['running'];assert len(rows)==16 and all(x['mode']==0 and x['state']==0 and x['last_error']==0 for x in rows);return s
try:
 safe();v['boot_before']=int.from_bytes(c.read_setting(2),'little');p=r/'timed_entry.sbp';v['package_sha256']=hashlib.sha256(p.read_bytes()).hexdigest();c.load(p);loaded=True;c.request('start',timeout=12);v['running_status']=c.status();assert v['running_status']['running']==[0];wait(1)
 ack=c.debug_control('pause',0);c.wait_stopped(0,after=ack.position,timeout=5,reason=2);snap=c.read_variables(0);v['phase_snapshot']=snap
 lines=(r/'timed_entry.sbs').read_text().splitlines();jump_line=next(i+1 for i,x in enumerate(lines) if x.strip()=='JMP loop');wake_pc=next(int(x.split()[0]) for x in (r/'timed_entry.map').read_text().splitlines() if int(x.split()[1])==jump_line);assert snap['position']==wake_pc and snap['locals'][0]>0,snap
 phase=u32(snap['locals'][1]-snap['locals'][0]*100000);v['phase_us_mod32']=phase;c.debug_control('resume',0);wait(1)
 c.recorder([0x0100,0x0101],duration_s=12);recording=True;anchor=int(c.request('ping',expected='pong').time_us);wait(11);c.recorder(start=False);recording=False;trace=c.read_recorder(timeout=30);raw=trace.pop('data');(r/'records.bin').write_bytes(raw);v['trace']={**trace,'bytes':len(raw),'sha256':hashlib.sha256(raw).hexdigest()};pending=None;rows=[]
 for stamp,net,reserved,value in struct.iter_unpack('<IHHI',raw):
  assert reserved==0 and net in (0x100,0x101)
  if net==0x100:
   assert pending is None;pending=(stamp,value)
  elif pending is not None:
   published,counter=pending;pending=None;due=u32(phase+(counter-1)*100000);offset=signed(due-u32(anchor))
   if 0<=offset<10000000:
    entry=signed(value-due);work=signed(published-value);total=signed(published-due);assert entry+work==total and work>=0
    rows.append({'counter':counter,'due_us_mod32':due,'first_time_now_us_mod32':value,'publish_us_mod32':published,'before_first_time_now_us':entry,'first_time_now_to_publish_us':work,'total_lateness_us':total})
 assert len(rows)==100 and all(b['counter']==a['counter']+1 for a,b in zip(rows,rows[1:]));v['records']=rows;v['summary']={k:{'min':min(x[k] for x in rows),'max':max(x[k] for x in rows),'mean':sum(x[k] for x in rows)/len(rows)} for k in ('before_first_time_now_us','first_time_now_to_publish_us','total_lateness_us')};v['late_records']=[x for x in rows if x['total_lateness_us']>1000];v['completed']=True;save();print({'entry_diagnostic_completed':True,'late_records':len(v['late_records']),'summary':v['summary']},flush=True)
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
