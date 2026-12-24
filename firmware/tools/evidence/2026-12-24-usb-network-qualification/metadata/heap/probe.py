import json,subprocess,re,socket,time,hashlib
from pathlib import Path
r=Path(__file__).resolve().parent;root=r.parent;w=root.parent.parent;out=r/'result.json';assert not out.exists();elf=w/'v1-i2c-pair-urgent-lean-2026-12-24/sdk-board/backbone.elf';gdb='/Users/andreapiccini/.espressif/tools/xtensa-esp-elf-gdb/16.3_20250913/xtensa-esp-elf-gdb/bin/xtensa-esp-elf-gdb-no-python';base=Path('/Users/andreapiccini/.espressif/tools/openocd-esp32/v0.12.0-esp32-20251215/openocd-esp32')
expr={'app_hash':'(unsigned)&esp_app_desc.app_elf_sha256','heaps':'(unsigned)&registered_heaps','heap_node_bytes':'sizeof(struct heap_t_)','heap_handle':'(unsigned)&((struct heap_t_*)0)->heap','heap_next':'(unsigned)&((struct heap_t_*)0)->next','heap_start':'(unsigned)&((struct heap_t_*)0)->start','heap_end':'(unsigned)&((struct heap_t_*)0)->end','heap_free':'(unsigned)&((struct multi_heap_info*)0)->free_bytes','heap_min':'(unsigned)&((struct multi_heap_info*)0)->minimum_free_bytes','heap_pool':'(unsigned)&((struct multi_heap_info*)0)->pool_size'}
expr.update({'slots_address':'(unsigned)&big_static_slots','slots_record_bytes':'sizeof(BigStaticSlot)','cache_owner':"(unsigned)&'tx.c'::replies_storage"})
a=[gdb,'-q','-batch',str(elf)]
for k,v in expr.items():a+=['-ex',f'printf "{k}=%u\\n",{v}']
import os
os.environ['XTENSA_GNU_CONFIG']='/Users/andreapiccini/.espressif/tools/xtensa-esp-elf-gdb/16.3_20250913/xtensa-esp-elf-gdb/lib/xtensa_esp32s3.so'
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
 log=(r/'private-openocd.log').open('wb');server=subprocess.Popen([str(base/'bin/openocd'),'-s',str(base/'share/openocd/scripts'),'-c','tcl_port 6669','-c','gdb_port 3336','-c','telnet_port 4447','-f','board/esp32s3-builtin.cfg','-c','adapter serial 1C:29:04:C2:15:24'],stdout=log,stderr=subprocess.STDOUT);limit=time.monotonic()+15
 while time.monotonic()<limit:
  assert server.poll() is None,'OpenOCD exited'
  try:conn=socket.create_connection(('127.0.0.1',6669),timeout=.5);break
  except OSError:time.sleep(.1)
 assert conn is not None;conn.settimeout(1);conn.setsockopt(socket.IPPROTO_TCP,socket.TCP_NODELAY,1);cmd('targets esp32s3.cpu0');cmd('halt');halted=True;start=time.monotonic();v['running_elf_sha256']=bytes(read(offset['app_hash'],8,32)).hex();assert v['running_elf_sha256']==hashlib.sha256(elf.read_bytes()).hexdigest()
 assert offset['heap_node_bytes']==36 and offset['heap_handle']==28 and offset['heap_next']==32
 assert offset['heap_start']==12 and offset['heap_end']==16 and offset['heap_free']==4 and offset['heap_min']==8 and offset['heap_pool']==12
 node=read(offset['heaps'],32,1)[0];seen=set();v['heap_regions']=[]
 while node:
  assert 0x3fc80000<=node<0x3fd00000 and node not in seen and len(seen)<24
  seen.add(node);words=read(node,32,9);caps=words[0]|words[1]|words[2];begin,end,handle,node=words[3],words[4],words[7],words[8]
  if not handle:continue
  assert 0x3c000000<=handle<0x3fd00000 or 0x600fe000<=handle<0x60100000
  h=read(handle,32,4);free,minimum,pool=h[1:4];assert 0<=minimum<=free<=pool<=end-begin+1
  v['heap_regions'].append({'start':hex(begin),'end':hex(end),'caps':caps,'free_bytes':free,'minimum_free_bytes':minimum,'pool_bytes':pool,'rtc':0x600fe000<=begin<0x60100000})
 regions=v['heap_regions'];v['memory']={'ordinary_internal_free_bytes':sum(x['free_bytes'] for x in regions if x['caps']&2048 and x['caps']&4 and not x['rtc']),'rtc_free_bytes':sum(x['free_bytes'] for x in regions if x['caps']&2048 and x['rtc']),'psram_free_bytes':sum(x['free_bytes'] for x in regions if x['caps']&1024),'psram_pool_bytes':sum(x['pool_bytes'] for x in regions if x['caps']&1024),'ordinary_internal_pool_bytes':sum(x['pool_bytes'] for x in regions if x['caps']&2048 and x['caps']&4 and not x['rtc']),'ordinary_internal_minimum_free_sum_bytes':sum(x['minimum_free_bytes'] for x in regions if x['caps']&2048 and x['caps']&4 and not x['rtc']),'psram_minimum_free_sum_bytes':sum(x['minimum_free_bytes'] for x in regions if x['caps']&1024)}
 assert offset['slots_record_bytes']==12
 words=read(offset['slots_address'],32,24);owners=[{'owner':words[i],'block':words[i+1],'size':words[i+2]} for i in range(0,24,3) if words[i]]
 assert len(owners)==8 and len({x['owner'] for x in owners})==8
 cached=[x for x in owners if x['owner']==offset['cache_owner']];assert len(cached)==1 and cached[0]['size']==4992
 assert read(offset['cache_owner'],32,1)[0]==cached[0]['block']
 assert any(x['caps']&1024 and int(x['start'],16)<=cached[0]['block'] and cached[0]['block']+4992<=int(x['end'],16)+1 for x in v['heap_regions'])
 v['persistent_storage']={'used_slots':len(owners),'limit':8,'cache_bytes':4992,'cache_in_psram':True,'owners':owners}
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
