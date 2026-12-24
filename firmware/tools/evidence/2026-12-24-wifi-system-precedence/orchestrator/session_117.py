import os
print({'owner_pid':os.getpid()},flush=True)
import sys,time,json,runpy,traceback,subprocess
from pathlib import Path
r=Path(__file__).resolve().parent;w=r.parent;sys.path[:0]=[str(w/'cpu-diagnostic-counters/firmware/tools'),str(w/'power-10hz-checks/sim-qualified/flow-python'),'/Users/andreapiccini/.espressif/python_env/idf5.5_py3.15_env/lib/python3.15/site-packages']
import glob
from serial.tools import list_ports
ports=[p.device for p in list_ports.comports() if p.vid==0x303a and p.pid==0x1001 and p.serial_number=='1C:29:04:C2:15:24']
assert len(ports)==1, 'Expected one native USB port, found '+str(ports)
BENCH_PORT=ports[0]
import serial,flow_pb2
from flow_cli import Client
from google.protobuf.json_format import MessageToDict
out=r/'session-117-state.json';assert not out.exists();d={'completed':False,'scope':'Exclusive live USB bench connection; no firmware action until an explicit reviewed command file; keepalive/drain between experiments, stop on any error','actions':[]};p=None;c=None

def save():
 q=out.with_suffix('.tmp');q.write_text(json.dumps(d,indent=2)+'\n');q.replace(out)
def collect(m):
 if m.WhichOneof('body')=='result' and not m.request_id:
  d.setdefault('unsolicited_results',[]).append({'at':time.monotonic(),'message':MessageToDict(m,preserving_proto_field_name=True)});save()
 if m.WhichOneof('body')=='log':
  with (r/'startup-logs.bin').open('ab') as stream:stream.write(m.log.records)
class TimedClient(Client):
 def send(self,body,*args,**kwargs):
  begin=time.monotonic();request=super().send(body,*args,**kwargs);end=time.monotonic()
  row={'body':body,'request_id':request,'start':begin,'end':end}
  if body=='ping':
   previous=getattr(self,'host_previous_ping',None)
   if previous is not None:row['gap_seconds']=begin-previous
   self.host_previous_ping=begin
  with (r/'host-timing.jsonl').open('a') as f:f.write(json.dumps(row)+'\n')
  return request
 def receive(self):
  begin=time.monotonic();message=super().receive();end=time.monotonic()
  row=None
  if message is not None:row={'receive_kind':message.WhichOneof('body'),'request_id':message.request_id,'at':end}
  if end-begin>.2:
   if row is None:row={}
   row['receive_call_seconds']=end-begin;row['at']=end
  if row is not None:
   with (r/'host-timing.jsonl').open('a') as f:f.write(json.dumps(row)+'\n')
  return message
def fresh():
 v=TimedClient(p,flow_pb2,notify=collect);assert str(v.hello().unique_id)=='30962499065124';return v
try:
 assert subprocess.run(['lsof','-t',BENCH_PORT],capture_output=True).returncode==1
 p=serial.Serial();p.port=BENCH_PORT;p.baudrate=115200;p.timeout=.02;p.write_timeout=3;p.dtr=True;p.rts=True;p.open()
 end=time.monotonic()+1
 while time.monotonic()<end:
  with (r/'startup-serial.bin').open('ab') as stream:stream.write(p.read(4096))
 c=fresh();d['first_boot_count']=int.from_bytes(c.read_setting(2),'little');save();print({'first_boot_count':d['first_boot_count']},flush=True);archive=c.black_box();raw=archive.pop('data');archive['data_sha256']=__import__('hashlib').sha256(raw).hexdigest();d['archive_after_recovery']=archive;save();d['startup_samples']=[];deadline=time.monotonic()+15;started=time.monotonic()
 while True:
  status=c.status();rows=c.read_rows();d['startup_samples'].append({'seconds':time.monotonic()-started,'status':status,'rows':rows});save()
  assert status['board_mode'] in (1,2,3,4,5)
  assert len(rows)==16 and all(x['mode']==0 and x['state'] in (0,3) and x['last_error'] in (0,0x0104) for x in rows)
  if all(x['state'] in (0,3) for x in rows):break
  assert time.monotonic()<deadline,'Startup isolation not completed within15s'
  until=time.monotonic()+.5
  while time.monotonic()<until:c.keepalive();c.receive()
 d['initial_status']=status;d['initial_rows']=rows;d['initial_boot_count']=int.from_bytes(c.read_setting(2),'little');assert d['initial_boot_count']>=325;d['connected']=True;save();print({'status':status,'all_modes_FREE_locked_rows_preserved':True,'boot':d['initial_boot_count']},flush=True)
 until=time.monotonic()+2
 while time.monotonic()<until:c.keepalive();c.receive()
 d['usb_stable_seconds']=2;save();print('USB stable2s after identity/output checks; read-only preflight completed; no upload queued',flush=True)
 n=1;last=0;drain_bytes=0;max_pending=0;periodic_check=time.monotonic()+15
 while True:
  command=r/('command-'+str(n)+'.json')
  if command.exists():
   cmd=json.loads(command.read_text());row={'command':n,'action':cmd['action'],'completed':False};d['actions'].append(row);save()
   if cmd['action']=='stop':row['completed']=True;d['completed']=True;break
   assert cmd['action']=='run';target=Path(cmd['script']).resolve();assert target.is_relative_to(w) and target.name in ('screen_persistent.py','screen_off_persistent.py');row['script']=str(target);save();print({'starting_command':n,'script':str(target)},flush=True)
   argv=sys.argv[:];sys.argv=[str(target)]+cmd.get('args',[])
   try:
    runpy.run_path(str(target),init_globals={'EXISTING_PORT':p,'EXISTING_CLIENT':c,'KEEP_PORT_OPEN':True,'PERSISTENT_BENCH':True,'SESSION_LOG_PATH':str(r/'startup-logs.bin')})
    assert p.is_open;c=fresh();row['status_after']=c.status();row['completed']=True;save();print({'command_completed':n},flush=True)
   except Exception as failure:
    row['error']=repr(failure);row['failed_before_readonly_recovery']=True;save()
    # One explicit read-only handshake: no replay, reset, deploy or VM Start.
    assert p.is_open;c=fresh();row['readonly_recovery_status']=c.status();row['readonly_recovery_rows']=c.read_rows();row['readonly_recovery_boot']=int.from_bytes(c.read_setting(2),'little');row['readonly_recovery_completed']=True;d['requires_attention']=True;save();print({'command_failed':n,'readonly_handshake_recovered':True,'status':row['readonly_recovery_status']},flush=True)
   finally:sys.argv=argv
   n+=1
  c.keepalive();queued=p.in_waiting;max_pending=max(max_pending,queued)
  for _ in range(max(1,min(4096,queued))):c.receive();drain_bytes+=1
  if time.monotonic()>=periodic_check:
   try:status=c.status()
   except (RuntimeError,TimeoutError) as err:
    if not isinstance(err,TimeoutError) and 'error 0x0b01' not in str(err):raise
    c=fresh();status=c.status();d.setdefault('idle_readonly_recoveries',[]).append({'at':time.monotonic(),'status':status,'reason':'Idle reply lost or logical session invalid; one Hello only, no command replay or reset'})
   assert status['board_mode'] in (1,2,3,4,5);d.setdefault('idle_replies',[]).append({'at':time.monotonic(),'status':status});periodic_check=time.monotonic()+15
  d['drained_bytes']=drain_bytes;d['max_host_pending']=max_pending
  if time.monotonic()-last>=2:d['last_pump_monotonic']=time.monotonic();save();last=time.monotonic()
  time.sleep(.005)
except BaseException as e:d['error']=repr(e);d['traceback']=traceback.format_exc();d['requires_attention']=True;save();raise
finally:
 if p is not None:p.close()
 d['port_closed']=True;save()
