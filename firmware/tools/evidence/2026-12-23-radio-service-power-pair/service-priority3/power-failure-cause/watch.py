import json,subprocess,re,socket,time,hashlib,traceback
from pathlib import Path
r=Path(__file__).resolve().parent;w=r.parent.parent;elf=w/'v1-radio-service-fairness-2026-12-23/sdk-board/backbone.elf';out=r/'watch-result.json';assert not out.exists()
gdb='/Users/andreapiccini/.espressif/tools/xtensa-esp-elf-gdb/16.3_20250913/xtensa-esp-elf-gdb/bin/xtensa-esp-elf-gdb-no-python';xt='/Users/andreapiccini/.espressif/tools/xtensa-esp-elf/esp-14.2.0_20260121/xtensa-esp-elf/bin/xtensa-esp32s3-elf-'
expr={'app_hash':'(unsigned)&esp_app_desc.app_elf_sha256','terminate':"(unsigned)&'power.c'::failure",'system_last':"(unsigned)&'health_supervisor.c'::health.parts[4].last"}
fields={'phase':32,'pending':8,'failures':8,'configured':8,'cycle_started':64,'next_cycle':64,'reading.timestamp_us':64,'reading.status':32}
expr.update({k.replace('.','_'):"(unsigned)&'power.c'::p."+k for k in fields})
a=[gdb,'-q','-batch',str(elf)]
for k,v in expr.items():a+=['-ex',f'printf "{k}=%u\\n",{v}']
import os
os.environ['XTENSA_GNU_CONFIG']='/Users/andreapiccini/.espressif/tools/xtensa-esp-elf-gdb/16.3_20250913/xtensa-esp-elf-gdb/lib/xtensa_esp32s3.so'
raw=subprocess.check_output(a,text=True);offset={k:int(v) for k,v in re.findall(r'^(\w+)=(\d+)$',raw,re.M)};assert len(offset)==len(expr),(raw,offset);(r/'offsets.json').write_text(json.dumps(offset,indent=2)+'\n')
v={'completed':False,'scope':'One read-only hardware breakpoint after Power failure entry; callerPC and numeric Power acquisition metadata only; no firmware change or SDK calls; diagnostic halt not timing qualification'};server=None;conn=None;halted=False;armed=False;halt_at=0;bp=offset['terminate']+3
save=lambda:out.write_text(json.dumps(v,indent=2)+'\n')
def cmd(text):
 if halted and text not in ['resume','shutdown'] and time.monotonic()-halt_at>.15:raise TimeoutError('150ms halt guard')
 conn.sendall(text.encode()+b'\x1a');data=bytearray()
 while not data.endswith(b'\x1a'):
  part=conn.recv(65536)
  if not part:raise RuntimeError('debug connection closed')
  data.extend(part)
 return data[:-1].decode()
def read(addr,bits=32,count=1):return [int(x,0) for x in cmd(f'read_memory 0x{addr:x} {bits} {count}').split()]
def register(name):
 raw=cmd('reg '+name);matches=re.findall(r'0x[0-9a-fA-F]+',raw);assert matches,raw;return int(matches[-1],16)
try:
 base=Path('/Users/andreapiccini/.espressif/tools/openocd-esp32/v0.12.0-esp32-20251215/openocd-esp32');log=(r/'private-openocd.log').open('wb');server=subprocess.Popen([str(base/'bin/openocd'),'-s',str(base/'share/openocd/scripts'),'-c','tcl_port 6669','-c','gdb_port 3336','-c','telnet_port 4447','-f','board/esp32s3-builtin.cfg','-c','adapter serial 1C:29:04:C2:15:24'],stdout=log,stderr=subprocess.STDOUT);limit=time.monotonic()+15
 while time.monotonic()<limit:
  assert server.poll() is None
  try:conn=socket.create_connection(('127.0.0.1',6669),timeout=.5);break
  except OSError:time.sleep(.1)
 assert conn;conn.settimeout(1);conn.setsockopt(socket.IPPROTO_TCP,socket.TCP_NODELAY,1);cmd('targets esp32s3.cpu0');cmd('halt');halted=True;halt_at=time.monotonic();running=bytes(read(offset['app_hash'],8,32)).hex();assert running==hashlib.sha256(elf.read_bytes()).hexdigest();cmd(f'bp 0x{bp:x} 2 hw');armed=True;cmd('resume');halted=False;v['initial_halt_seconds']=time.monotonic()-halt_at;(r/'armed.json').write_text(json.dumps({'armed':True,'break_address':hex(bp)})+'\n');save()
 limit=time.monotonic()+60
 while time.monotonic()<limit:
  if cmd('esp32s3.cpu0 curstate').strip()=='halted':
   halted=True;halt_at=time.monotonic();v['pc']=hex(register('pc'));ra=register('a0');v['caller_return_pc']=hex((ra&0x3fffffff)|0x40000000);v['metadata']={}
   for name,bits in fields.items():
    z=read(offset[name.replace('.','_')],32,2) if bits==64 else read(offset[name.replace('.','_')],bits,1);v['metadata'][name]=z[0]|(z[1]<<32) if bits==64 else z[0]
   z=read(offset['system_last'],32,2);v['system_timestamp_us']=z[0]|(z[1]<<32);cmd(f'rbp 0x{bp:x}');armed=False;cmd('resume');halted=False;v['capture_halt_seconds']=time.monotonic()-halt_at;v['captured']=True;break
  time.sleep(.005)
 if armed:cmd(f'rbp 0x{bp:x}');armed=False
 cmd('shutdown');conn.close();conn=None;server.wait(timeout=10)
 if v.get('captured'):v['caller_source']=subprocess.check_output([xt+'addr2line','-pfie',str(elf),v['caller_return_pc']],text=True).strip()
 v['completed']=True;save();print({k:v.get(k) for k in ['captured','caller_source','metadata']},flush=True)
except BaseException as e:v['error']=repr(e);v['traceback']=traceback.format_exc();save();raise
finally:
 if conn:
  try:
   if armed:cmd(f'rbp 0x{bp:x}');armed=False
   if halted:cmd('resume');halted=False
   cmd('shutdown')
  except Exception as e:v['cleanup_error']=repr(e)
  conn.close()
 if server:
  try:server.wait(timeout=5)
  except subprocess.TimeoutExpired:server.terminate();server.wait(timeout=5)
 v['cores_resumed']=not halted;v['breakpoint_removed']=not armed;save()
