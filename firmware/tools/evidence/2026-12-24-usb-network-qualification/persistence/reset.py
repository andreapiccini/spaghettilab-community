"""Exact-image identity check and normal reset of the single authorized native target."""
import json,subprocess,re,socket,time,hashlib,os,sys
from pathlib import Path
r=Path(sys.argv[1]).resolve();r.mkdir(parents=True,exist_ok=True)
out=r/'result.json';assert not out.exists()
w=Path(__file__).resolve().parents[2]
elf=w/'v1-i2c-pair-urgent-lean-2026-12-24/sdk-board/backbone.elf'
expected='6b34636dc8144e2d95336e25bc0c1fefcd1764d328ecf3ba8a32cf72914f58ae'
assert hashlib.sha256(elf.read_bytes()).hexdigest()==expected
gdb='/Users/andreapiccini/.espressif/tools/xtensa-esp-elf-gdb/16.3_20250913/xtensa-esp-elf-gdb/bin/xtensa-esp-elf-gdb-no-python'
env=dict(os.environ,XTENSA_GNU_CONFIG='/Users/andreapiccini/.espressif/tools/xtensa-esp-elf-gdb/16.3_20250913/xtensa-esp-elf-gdb/lib/xtensa_esp32s3.so')
args=[gdb,'-q','-batch',str(elf)]
for name,expr in {'app_hash':'(unsigned)&esp_app_desc.app_elf_sha256','boot_guard':"(unsigned)&'hal_system_esp32s3.c'::boot_guard_armed"}.items():
 args+=['-ex',f'printf "{name}=%u\\n",{expr}']
raw=subprocess.check_output(args,text=True,env=env)
offset={key:int(value) for key,value in re.findall(r'^(\w+)=(\d+)$',raw,re.M)}
assert set(offset)=={'app_hash','boot_guard'}
base=Path('/Users/andreapiccini/.espressif/tools/openocd-esp32/v0.12.0-esp32-20251215/openocd-esp32')
v={'completed':False,'scope':'Bounded public identity/boot-guard metadata and normal reset only; no flash, SDK function call, key/eFuse or erase; deliberate reset interval excluded from functional timing qualification'}
server=conn=None;halted=False;start=0
def save():out.write_text(json.dumps(v,indent=2)+'\n')
def cmd(command):
 if halted and command not in ['resume','shutdown'] and time.monotonic()-start>.15:raise TimeoutError('150ms halt guard')
 conn.sendall(command.encode()+b'\x1a');data=bytearray()
 while not data.endswith(b'\x1a'):
  part=conn.recv(65536)
  if not part:raise RuntimeError('debug connection closed')
  data.extend(part)
 return data[:-1].decode()
try:
 with (r/'private-openocd.log').open('wb') as log:
  server=subprocess.Popen([str(base/'bin/openocd'),'-s',str(base/'share/openocd/scripts'),'-c','tcl_port 6669','-c','gdb_port 3336','-c','telnet_port 4447','-f','board/esp32s3-builtin.cfg','-c','adapter serial 1C:29:04:C2:15:24'],stdout=log,stderr=subprocess.STDOUT)
 limit=time.monotonic()+15
 while time.monotonic()<limit:
  assert server.poll() is None,'OpenOCD exited'
  try:conn=socket.create_connection(('127.0.0.1',6669),timeout=.5);break
  except OSError:time.sleep(.1)
 assert conn is not None
 conn.settimeout(1);conn.setsockopt(socket.IPPROTO_TCP,socket.TCP_NODELAY,1)
 cmd('targets esp32s3.cpu0');cmd('halt');halted=True;start=time.monotonic()
 v['running_elf_sha256']=bytes(int(x,0) for x in cmd(f'read_memory 0x{offset["app_hash"]:x} 8 32').split()).hex()
 assert v['running_elf_sha256']==expected,'Unknown firmware: no reset attempted'
 v['boot_guard_armed']=int(cmd(f'read_memory 0x{offset["boot_guard"]:x} 32 1'),0)
 assert v['boot_guard_armed']==0,'Unconfirmed firmware: no reset attempted'
 cmd('resume');halted=False;v['halt_seconds']=time.monotonic()-start
 cmd('reset run');v['normal_reset_performed']=True
 time.sleep(2);cmd('shutdown');conn.close();conn=None;server.wait(timeout=10)
 v['completed']=True
except BaseException as e:v['error']=repr(e);raise
finally:
 if conn is not None:
  try:
   if halted:cmd('resume');halted=False
   cmd('shutdown')
  except BaseException as e:v['cleanup_error']=repr(e)
  conn.close()
 if server is not None:
  try:server.wait(timeout=5)
  except subprocess.TimeoutExpired:server.terminate();server.wait(timeout=5)
 v['cores_resumed']=not halted;save()
