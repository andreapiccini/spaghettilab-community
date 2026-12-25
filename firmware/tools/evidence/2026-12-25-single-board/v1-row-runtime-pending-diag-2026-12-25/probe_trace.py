import json,subprocess,re,socket,time,hashlib,os,traceback,sys
from pathlib import Path
root=Path(__file__).resolve().parent;r=Path(sys.argv[1]);out=r/'trace-result.json';assert not out.exists();elf=root/'sdk-board/backbone.elf';gdb='/opt/espressif/tools/xtensa-esp-elf-gdb/16.3_20250913/xtensa-esp-elf-gdb/bin/xtensa-esp-elf-gdb-no-python';base=Path('/opt/espressif/tools/openocd-esp32/v0.12.0-esp32-20251215/openocd-esp32');names=['sbb_deadline_lock_trace','sbb_deadline_resume_trace','sbb_deadline_syscall_trace','sbb_critical_window_trace','sbb_row_lock_trace'];expr={'app':'(unsigned)&esp_app_desc.app_elf_sha256'}
for n in names:expr[n]='(unsigned)&'+n;expr[n+'_size']='sizeof('+n+')'
expr['radio']="(unsigned)&'hal_radio_esp32s3.c'::sbb_radio_start_diag";expr['radio_size']="sizeof('hal_radio_esp32s3.c'::sbb_radio_start_diag)"
a=[gdb,'-q','-batch',str(elf)]
for k,z in expr.items():a+=['-ex',f'printf "{k}=%u\\n",{z}']
raw=subprocess.check_output(a,env=dict(os.environ,XTENSA_GNU_CONFIG='/opt/espressif/tools/xtensa-esp-elf-gdb/16.3_20250913/xtensa-esp-elf-gdb/lib/xtensa_esp32s3.so'),text=True);off={k:int(z) for k,z in re.findall(r'^(\w+)=(\d+)$',raw,re.M)};assert len(off)==len(expr)
v={'completed':False,'scope':'Bounded existing trace/radio metadata after Stop/Delete/radioOFF only; no payload, stack or key reads, no firmware calls; outside functional window'};server=conn=None;halted=False;at=0
save=lambda:out.write_text(json.dumps(v,indent=2)+'\n')
def cmd(text):
 if halted and text not in ['resume','shutdown'] and time.monotonic()-at>.15:raise TimeoutError('150ms halt guard')
 conn.sendall(text.encode()+b'\x1a');b=bytearray()
 while not b.endswith(b'\x1a'):
  x=conn.recv(65536)
  if not x:raise RuntimeError('OpenOCD closed')
  b.extend(x)
 return b[:-1].decode()
def read(a,b,n):return [int(x,0) for x in cmd(f'read_memory 0x{a:x} {b} {n}').split()]
try:
 with (r/'private-openocd.log').open('w') as stream:
  server=subprocess.Popen([str(base/'bin/openocd'),'-s',str(base/'share/openocd/scripts'),'-f','board/esp32s3-builtin.cfg','-c','adapter serial 02:00:00:00:00:01','-c','gdb_port 3336','-c','tcl_port 6669','-c','telnet_port 4447'],stdout=stream,stderr=subprocess.STDOUT);limit=time.monotonic()+15
  while time.monotonic()<limit:
   assert server.poll() is None
   try:conn=socket.create_connection(('127.0.0.1',6669),timeout=.5);break
   except OSError:time.sleep(.1)
  assert conn is not None;conn.settimeout(1);conn.setsockopt(socket.IPPROTO_TCP,socket.TCP_NODELAY,1);cmd('targets esp32s3.cpu0');cmd('halt');halted=True;at=time.monotonic();v['running_elf_sha256']=bytes(read(off['app'],8,32)).hex();assert v['running_elf_sha256']==hashlib.sha256(elf.read_bytes()).hexdigest()
  for n in names+['radio']:
   size=off[n+'_size'];assert 0<size<=512 and size%4==0;v[n]=read(off[n],32,size//4)
  cmd('resume');halted=False;v['halt_seconds']=time.monotonic()-at;cmd('shutdown');conn.close();conn=None;server.wait(timeout=10);v['completed']=True
except BaseException as e:v['error']=repr(e);v['traceback']=traceback.format_exc();raise
finally:
 if conn:
  try:
   if halted:cmd('resume');halted=False
   cmd('shutdown')
  except Exception as e:v['cleanup_error']=repr(e)
  conn.close()
 if server:
  try:server.wait(timeout=5)
  except subprocess.TimeoutExpired:server.terminate();server.wait(timeout=5)
 v['cores_resumed']=not halted;save()
