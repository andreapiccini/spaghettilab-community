import json,subprocess,re,socket,time,hashlib
from pathlib import Path
w=Path(__file__).resolve().parents[2];c=EXISTING_CLIENT;p=EXISTING_PORT;
assert str(c.hello().unique_id)=='30962499065124'
s0=c.status();assert s0['program_state']==0 and s0['board_mode']==1 and not s0['running']
assert all(x['mode']==0 and x['state']==0 and not x['last_error'] for x in c.read_rows())
boot_before=int.from_bytes(c.read_setting(2),'little')
r=w/'v1-r2-first-resume-q8-2026-12-22';b=Path('/Users/andreapiccini/.espressif/tools/openocd-esp32/v0.12.0-esp32-20251215/openocd-esp32');gdb='/Users/andreapiccini/.espressif/tools/xtensa-esp-elf-gdb/16.3_20250913/xtensa-esp-elf-gdb/bin/xtensa-esp32s3-elf-gdb';out=r/'recovered-identity-reset.json';d={'completed':False,'scope':'Targeted nativeUSB debug identity; reset only if public image identity matches candidate or qualified e10; no flash/memory write/function call','commands':[],'boot_before':boot_before};proc=None;s=None;halted=False;start=0
elf=w/'v1-r2-first-resume-q8-2026-12-22/sdk-board/backbone.elf';txt=subprocess.check_output([gdb,'-q','-batch',str(elf),'-ex','printf "HASH_ADDR=%u\\n", &esp_app_desc.app_elf_sha256'],text=True);addr=int(re.search(r'HASH_ADDR=(\d+)',txt)[1]);allowed=[hashlib.sha256((w/'v1-r2-event-services-b-2026-12-22/sdk-board/backbone.elf').read_bytes()).hexdigest(),hashlib.sha256(elf.read_bytes()).hexdigest(),hashlib.sha256((w/'v1-r2-vport-comm-hint-2026-12-22/sdk-board/backbone.elf').read_bytes()).hexdigest()]
def cmd(x):
 if halted and x not in ['resume','reset run','shutdown'] and time.monotonic()-start>.15:raise TimeoutError('150ms budget')
 s.sendall(x.encode()+b'\x1a');v=bytearray()
 while not v.endswith(b'\x1a'):
  y=s.recv(65536)
  if not y:raise RuntimeError('debug closed')
  v.extend(y)
 a=v[:-1].decode();d['commands'].append({'command':x,'reply':a});return a
try:
 log=(r/'private-usb-recovery.log').open('wb');proc=subprocess.Popen([str(b/'bin/openocd'),'-s',str(b/'share/openocd/scripts'),'-f','board/esp32s3-builtin.cfg','-c','adapter serial 1C:29:04:C2:15:24'],stdout=log,stderr=subprocess.STDOUT)
 limit=time.monotonic()+12
 while time.monotonic()<limit:
  if proc.poll() is not None:raise RuntimeError('Target debug unavailable')
  try:s=socket.create_connection(('127.0.0.1',6666),timeout=.3);break
  except OSError:time.sleep(.1)
 assert s is not None;s.settimeout(.3);s.setsockopt(socket.IPPROTO_TCP,socket.TCP_NODELAY,1);cmd('targets esp32s3.cpu0');cmd('halt');halted=True;start=time.monotonic();vals=cmd(f'read_memory 0x{addr:x} 8 32').split();assert len(vals)==32
 h=bytes(int(v,0) for v in vals).hex();d['running_app_elf_sha256']=h;assert h in allowed,'Unknown image, resume only'
 cmd('reset run');halted=False;d['normal_reset_requested']=True;d['probe_seconds']=time.monotonic()-start;cmd('shutdown');d['completed']=True
except BaseException as e:d['error']=repr(e)
finally:
 if s is not None:
  try:
   if halted:cmd('resume');halted=False
   cmd('shutdown')
  except Exception as e:d['cleanup_error']=repr(e)
  s.close()
 if proc is not None:
  try:proc.wait(timeout=3)
  except subprocess.TimeoutExpired:proc.terminate();proc.wait(timeout=3)
 d['cores_resumed']=not halted;out.write_text(json.dumps(d,indent=2)+'\n');print({k:v for k,v in d.items() if k!='commands'})

assert d['completed'],d
until=time.monotonic()+4
while time.monotonic()<until:p.read(4096)
assert str(c.hello().unique_id)=='30962499065124'
d['boot_after']=int.from_bytes(c.read_setting(2),'little');assert d['boot_after']==boot_before+1
d['health_samples']=[];until=time.monotonic()+10
while time.monotonic()<until:
 c.keepalive();c.receive()
 if not d['health_samples'] or time.monotonic()-d['health_samples'][-1]['host_at']>1:
  status=c.status();rows=c.read_rows();assert status['program_state']==0 and status['board_mode']==1 and not status['running'];assert len(rows)==16 and all(x['mode']==0 and x['state']==0 and not x['last_error'] for x in rows)
  d['health_samples'].append({'host_at':time.monotonic(),'status':status})
d['health_seconds']=10;d['levels']=list(c.read_setting(0x30));assert d['levels']==[2]*32
a=c.black_box();v=a.pop('data');a['data_sha256']=hashlib.sha256(v).hexdigest();d['archive']=a
assert int.from_bytes(c.read_setting(2),'little')==d['boot_after']
out.write_text(json.dumps(d,indent=2)+'\n');print({'identity_verified':d['running_app_elf_sha256'],'boot':d['boot_after'],'health10s':True})
