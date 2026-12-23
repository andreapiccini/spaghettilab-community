import json,time,hashlib,struct,zlib,traceback
from pathlib import Path
r=Path(__file__).resolve().parent.parent;c=EXISTING_CLIENT;out=r/'continuation/result.json';assert not out.exists();loaded=False;old_notify=c.notify
v={'completed':False,'scope':'Physical USB functional block on7adc, no firmware edits/flash or energized outputs; partial T02/T05/T06/T18','cases':[],'safety_trips':[]}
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
 assert str(c.hello().unique_id)=='30962499065124';v['boot_before']=int.from_bytes(c.read_setting(2),'little');assert v['boot_before']==399;v['archive_before']=archive();assert c.read_setting(0x30)==bytes([2]*32);assert int.from_bytes(c.read_setting(3),'little')==0
 v['initial_status']=c.status();assert v['initial_status']['running']==[0,1] and v['initial_status']['board_mode']==2;loaded=True
 p=r/'assets/debug_pair.sbp';active=c.read_setting(0x50);digest=c.read_setting(0x51);assert digest==hashlib.sha256(p.read_bytes()).digest();snap2=pause(0);c.debug_control('resume',0);data=(r/'assets/arithmetic.sbp').read_bytes();v['continuation_of']='result.json:host TypeError bytearray, no CRC result asserted';v['initial_counter']=snap2['locals'][0]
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
  c.notify=old_notify;v['final_status']=safe();v['boot_after']=int.from_bytes(c.read_setting(2),'little');assert v['boot_after']==v['boot_before'];v['archive_after']=archive();assert v['archive_after']==v['archive_before'];assert int.from_bytes(c.read_setting(3),'little')==0;assert c.read_setting(0x30)==bytes([2]*32);v['cleanup_completed']=True;print({'functional_cases':len(v['cases']),'completed':v['completed'],'cleanup':True},flush=True)
 except BaseException as e:v['cleanup_error']=repr(e);raise
 finally:save()
