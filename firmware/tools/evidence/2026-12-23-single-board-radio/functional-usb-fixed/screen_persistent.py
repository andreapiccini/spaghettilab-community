import json,time,hashlib,struct,zlib,traceback
from pathlib import Path
r=Path(__file__).resolve().parent;c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists();loaded=False;old_notify=c.notify
v={'completed':False,'scope':'Physical USB functional block on0cbf, no firmware edits/flash or energized outputs; partial T02/T05/T06/T18','cases':[],'safety_trips':[]}
def save():out.write_text(json.dumps(v,indent=2)+'\n')
def wait(seconds):
 until=time.monotonic()+seconds
 while time.monotonic()<until:c.keepalive();c.receive()
def safe():
 s=c.status();rows=c.read_rows();assert s['program_state']==0 and s['board_mode']==1 and not s['running'],s;assert len(rows)==16 and all(x['mode']==0 and x['state']==0 and not x['last_error'] for x in rows),rows;return s
def archive():
 a=c.black_box();raw=a.pop('data');a['data_sha256']=hashlib.sha256(raw).hexdigest();return a
def done(name,**data):v['cases'].append({'name':name,'passed':True,**data});save();print({'case_passed':name},flush=True)
def expect(name,fn,code):
 try:fn()
 except RuntimeError as e:
  assert f'0x{code:04x}' in str(e),str(e);done(name,error=str(e))
 else:raise AssertionError(name+' unexpectedly accepted')
def pause(pt):
 ack=c.debug_control('pause',pt);c.wait_stopped(pt,after=ack.position,timeout=5,reason=2);return c.read_variables(pt)
def remove_program():
 global loaded
 s=c.status()
 if s['running']:c.request('stop',timeout=12)
 c.request('delete',confirm=True,timeout=12);loaded=False;safe()
def begin(data,digest=None):
 c.request('load_begin',total_size=len(data),sha256=hashlib.sha256(data).digest() if digest is None else digest,isa_major=1,isa_minor=0,api_level=1,name='physical_negative')
def chunks(data):
 for index,offset in enumerate(range(0,len(data),512)):
  b=bytes(data[offset:offset+512]);ack=c.request('load_chunk',expected='ack',index=index,data=b,crc32=zlib.crc32(b));assert ack.next_index==index+1
try:
 assert str(c.hello().unique_id)=='30962499065124';v['initial_status']=safe();v['boot_before']=int.from_bytes(c.read_setting(2),'little');assert v['boot_before']==json.loads((r.parent/'post-ble-identity/controller-result.json').read_text())['boot'];v['archive_before']=archive();v['log_levels_before']=list(c.read_setting(0x30));assert v['log_levels_before']==[2]*32;v['observed_crash_counter']=int.from_bytes(c.read_setting(3),'little');assert v['observed_crash_counter']<=json.loads((r.parent/'post-ble-identity/controller-result.json').read_text())['crash_counter']
 p=r/'assets/arithmetic.sbp';c.load(p);loaded=True;c.request('start',timeout=12);wait(.2);snap=c.read_variables(0);assert snap['state']==5 and not snap['error_code'];assert snap['locals'][:4]==[55,0,110,42],snap;assert snap['locals'][4]==struct.unpack('<i',struct.pack('<f',5.75))[0] and snap['locals'][5]==5 and snap['globals'][0]==42;done('VM arithmetic loop jump call return globals float conversion',snapshot=snap);remove_program()
 p=r/'assets/debug_pair.sbp';c.load(p);loaded=True;c.request('start',timeout=12);wait(.1);before=pause(0);base=before['locals'][0];assert base>0
 expect('Breakpoint operand address refused',lambda:c.breakpoint(0,1),0x0a01)
 expect('Breakpoint condition write refused',lambda:c.breakpoint(0,0,condition=bytes([1,1,17,0,86])),0x0a03)
 condition=bytes([2])+struct.pack('<i',base+10)+bytes([16,0,50,86]);bp=c.breakpoint(0,0,condition=condition,count=3);ack=c.debug_control('resume',0);event=c.wait_stopped(0,after=ack.position,timeout=5,reason=0);snap=c.read_variables(0);assert snap['position']==0 and snap['locals'][0]==base+13,(base,snap);done('Conditional breakpoint third qualifying hit',base=base,event=event,snapshot=snap)
 worker1=pause(1);c.debug_control('resume',1);wait(.2);worker2=pause(1);assert worker2['locals'][0]>worker1['locals'][0];same=c.read_variables(0);assert same['locals'][0]==snap['locals'][0];c.debug_control('resume',1);done('Peer progresses while breakpoint task stays paused',worker_counts=[worker1['locals'][0],worker2['locals'][0]])
 ack=c.debug_control('step',0);event=c.wait_stopped(0,after=ack.position,timeout=5,reason=1);stepped=c.read_variables(0);assert stepped['position']==2 and stepped['stack'][-1]==snap['locals'][0] and stepped['debug_flags']&1;done('Single step executes exactly LOAD_L',event=event,snapshot=stepped)
 c.remove_breakpoint(bp);c.debug_control('resume',0);wait(.1);snap2=pause(0);assert snap2['locals'][0]>snap['locals'][0];c.debug_control('resume',0);done('Remove breakpoint and resume progress')
 active=c.read_setting(0x50);digest=c.read_setting(0x51);assert digest==hashlib.sha256(p.read_bytes()).digest();v['active_program']={'slot':active.hex(),'sha256':digest.hex()}
 expect('Incompatible ISA refused',lambda:c.request('load_begin',total_size=100,sha256=bytes(32),isa_major=2,isa_minor=0,api_level=1,name='bad_major'),0x0902)
 expect('Above128KiB refused',lambda:c.request('load_begin',total_size=131073,sha256=bytes(32),isa_major=1,isa_minor=0,api_level=1,name='too_large'),0x0901)
 data=(r/'assets/arithmetic.sbp').read_bytes();assert len(data)<=512;begin(data)
 expect('Chunk CRC refused on board',lambda:c.request('load_chunk',expected='ack',index=0,data=data,crc32=zlib.crc32(data)^1),0x0b03)
 ack=c.request('load_chunk',expected='ack',index=0,data=data,crc32=zlib.crc32(data));assert ack.next_index==1
 ack2=c.request('load_chunk',expected='ack',index=0,data=data,crc32=zlib.crc32(data));assert ack2.next_index==1;c.request('load_end',timeout=10);done('Correct chunk accepted after bad CRC and duplicate not appended')
 broken=bytearray(data);broken[-1]^=1;begin(broken);chunks(broken);expect('Package CRC refused on board',lambda:c.request('load_end',timeout=10),0x0903)
 invalid=(r/'assets/invalid_opcode.sbp').read_bytes();begin(invalid);chunks(invalid);expect('Invalid opcode refused by verifier',lambda:c.request('load_end',timeout=10),0x0904)
 begin(data,digest=bytes(32));chunks(data);expect('Wrong package digest refused',lambda:c.request('load_end',timeout=10),0x0903)
 assert c.read_setting(0x50)==active and c.read_setting(0x51)==digest;old=pause(0);assert old['locals'][0]>snap2['locals'][0];c.debug_control('resume',0);assert c.status()['running']==[0,1];done('Old committed artifact and VM preserved after rejected candidates',counter=old['locals'][0],slot=active.hex(),sha256=digest.hex())
 c.load(r/'assets/trial_crash.sbp');expect('Runtime fault rolls trial back',lambda:c.request('start',timeout=12),0x0905);wait(.2);s=c.status();assert s['running']==[0,1] and s['board_mode']==2,s;assert c.read_setting(0x50)==active and c.read_setting(0x51)==digest;again=pause(0);assert again['locals'][0]>0;c.debug_control('resume',0);done('Previous program restored and running after trial failure',status=s,counter=again['locals'][0]);remove_program()
 v['completed']=True;save()
except BaseException as e:v['error']=repr(e);v['traceback']=traceback.format_exc();save();raise
finally:
 try:
  if loaded:remove_program()
  c.notify=old_notify;v['final_status']=safe();v['boot_after']=int.from_bytes(c.read_setting(2),'little');assert v['boot_after']==v['boot_before'];v['archive_after']=archive();assert v['archive_after']==v['archive_before'];v['observed_crash_counter']=int.from_bytes(c.read_setting(3),'little');assert v['observed_crash_counter']<=json.loads((r.parent/'post-ble-identity/controller-result.json').read_text())['crash_counter'];assert c.read_setting(0x30)==bytes([2]*32);v['cleanup_completed']=True;print({'functional_cases':len(v['cases']),'completed':v['completed'],'cleanup':True},flush=True)
 except BaseException as e:v['cleanup_error']=repr(e);raise
 finally:save()
