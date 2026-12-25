import json,subprocess,re,socket,time,hashlib
from pathlib import Path
r=Path(__file__).resolve().parent;root=r.parent;w=root.parent;out=r/'result.json';assert not out.exists();elf=root/'sdk-board/backbone.elf';gdb='/opt/espressif/tools/xtensa-esp-elf-gdb/16.3_20250913/xtensa-esp-elf-gdb/bin/xtensa-esp-elf-gdb-no-python';base=Path('/opt/espressif/tools/openocd-esp32/v0.12.0-esp32-20251215/openocd-esp32')
expr={'app_hash':'(unsigned)&esp_app_desc.app_elf_sha256','heaps':'(unsigned)&registered_heaps','heap_node_bytes':'sizeof(struct heap_t_)','heap_handle':'(unsigned)&((struct heap_t_*)0)->heap','heap_next':'(unsigned)&((struct heap_t_*)0)->next','heap_start':'(unsigned)&((struct heap_t_*)0)->start','heap_end':'(unsigned)&((struct heap_t_*)0)->end','heap_free':'(unsigned)&((struct multi_heap_info*)0)->free_bytes','heap_min':'(unsigned)&((struct multi_heap_info*)0)->minimum_free_bytes','heap_pool':'(unsigned)&((struct multi_heap_info*)0)->pool_size'}
expr.update({'backend':"(unsigned)&'hal_radio_esp32s3.c'::backend",'netif_offset':'(unsigned)&((WifiBackend*)0)->netif','ipinfo_offset':'(unsigned)&((struct esp_netif_obj*)0)->ip_info'})
expr.update({'slots_address':'(unsigned)&big_static_slots','slots_record_bytes':'sizeof(BigStaticSlot)','cache_owner':"(unsigned)&'tx.c'::replies_storage"})
a=[gdb,'-q','-batch',str(elf)]
for k,v in expr.items():a+=['-ex',f'printf "{k}=%u\\n",{v}']
import os
os.environ['XTENSA_GNU_CONFIG']='/opt/espressif/tools/xtensa-esp-elf-gdb/16.3_20250913/xtensa-esp-elf-gdb/lib/xtensa_esp32s3.so'
raw=subprocess.check_output(a,text=True);offset={k:int(v) for k,v in re.findall(r'^(\w+)=(\d+)$',raw,re.M)};assert len(offset)==len(expr),(raw,offset)
v={'completed':False,'scope':'Allocator bookkeeping only after rows isolated, exact running image, radio state supplied by controller; region minima are conservative, no payload/stack/credential reads or firmware calls'};server=None;conn=None;halted=False;start=0
save=lambda:out.write_text(json.dumps(v,indent=2)+'\n')
def cmd(command):
 if halted and command not in ['resume','shutdown'] and time.monotonic()-start>.15:raise TimeoutError('150ms halt guard')
 conn.sendall(command.encode()+b'\x1a');data=bytearray()
 while not data.endswith(b'\x1a'):
  part=conn.recv(65536)
  if not part:raise RuntimeError('debug connection closed')
  data.extend(part)
 return data[:-1].decode()
def read(addr,bits,n):return [int(x,0) for x in cmd(f'read_memory 0x{addr:x} {bits} {n}').split()]
try:
 log=(r/'private-openocd.log').open('wb');server=subprocess.Popen([str(base/'bin/openocd'),'-s',str(base/'share/openocd/scripts'),'-c','tcl_port 6669','-c','gdb_port 3336','-c','telnet_port 4447','-f','board/esp32s3-builtin.cfg','-c','adapter serial 02:00:00:00:00:01'],stdout=log,stderr=subprocess.STDOUT);limit=time.monotonic()+15
 while time.monotonic()<limit:
  assert server.poll() is None,'OpenOCD exited'
  try:conn=socket.create_connection(('127.0.0.1',6669),timeout=.5);break
  except OSError:time.sleep(.1)
 assert conn is not None;conn.settimeout(1);conn.setsockopt(socket.IPPROTO_TCP,socket.TCP_NODELAY,1);cmd('targets esp32s3.cpu0');cmd('halt');halted=True;start=time.monotonic();v['running_elf_sha256']=bytes(read(offset['app_hash'],8,32)).hex();assert v['running_elf_sha256']==hashlib.sha256(elf.read_bytes()).hexdigest()
 backend=read(offset['backend'],32,1)[0];assert backend
 netif=read(backend+offset['netif_offset'],32,1)[0];assert netif
 ipinfo=read(netif+offset['ipinfo_offset'],32,1)[0];assert ipinfo
 import ipaddress,struct
 data=read(ipinfo,32,3);v['ip_info']={name:str(ipaddress.IPv4Address(struct.pack('<I',word))) for name,word in zip(['ip','netmask','gateway'],data)};assert data[0]!=0
 cmd('resume');halted=False;v['halt_seconds']=time.monotonic()-start;cmd('shutdown');conn.close();conn=None;server.wait(timeout=10);v['completed']=True;save();print(v,flush=True)
except BaseException as e:v['error']=repr(e);save();raise
finally:
 if conn is not None:
  try:
   if halted:cmd('resume');halted=False
   cmd('shutdown')
  except Exception as e:v['cleanup_error']=repr(e)
  conn.close()
 if server is not None:
  try:server.wait(timeout=5)
  except subprocess.TimeoutExpired:server.terminate();server.wait(timeout=5)
 v['cores_resumed']=not halted;save()
