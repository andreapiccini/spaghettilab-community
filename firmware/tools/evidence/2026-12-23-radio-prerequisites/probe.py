import json,subprocess,re,socket,time,hashlib
from pathlib import Path
r=Path(__file__).resolve().parent;w=r.parent;out=r/'public-metadata.json';assert not out.exists();elf=w/'v1-pulse-idle-final-2026-12-22/sdk-board/backbone.elf'
source=(w/'v1-rmt-channel-pool-2026-12-22/memory-before/resource_probe_live.py').read_text();gdb=re.search("gdb='([^']+)'",source).group(1);base=Path('/Users/andreapiccini/.espressif/tools/openocd-esp32/v0.12.0-esp32-20251215/openocd-esp32')
expr={'app_hash':'(unsigned)&esp_app_desc.app_elf_sha256','part_head':"(unsigned)&'partition.c'::s_partition_list",'part_size':'sizeof(partition_list_item_t)','next':'(unsigned)&((partition_list_item_t*)0)->next.sle_next','label':'(unsigned)&((partition_list_item_t*)0)->info.label','address':'(unsigned)&((partition_list_item_t*)0)->info.address','size':'(unsigned)&((partition_list_item_t*)0)->info.size'}
a=[gdb,'-q','-batch',str(elf)]
for k,v in expr.items():a+=['-ex',f'printf "{k}=%u\\n",{v}']
raw=subprocess.check_output(a,text=True);offset={k:int(v) for k,v in re.findall(r'^(\w+)=(\d+)$',raw,re.M)};assert len(offset)==len(expr),(raw,offset)
v={'completed':False,'scope':'Read-only public application identity, partition descriptors and three public eFuse configuration words; no key blocks, credential data, SDK calls, writes or reset','partitions':[]};server=None;conn=None;halted=False;start=0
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
 log=(r/'private-openocd.log').open('wb');server=subprocess.Popen([str(base/'bin/openocd'),'-s',str(base/'share/openocd/scripts'),'-f','board/esp32s3-builtin.cfg','-c','adapter serial 1C:29:04:C2:15:24'],stdout=log,stderr=subprocess.STDOUT);limit=time.monotonic()+15
 while time.monotonic()<limit:
  assert server.poll() is None,'OpenOCD exited'
  try:conn=socket.create_connection(('127.0.0.1',6666),timeout=.5);break
  except OSError:time.sleep(.1)
 assert conn is not None;conn.settimeout(1);conn.setsockopt(socket.IPPROTO_TCP,socket.TCP_NODELAY,1);cmd('targets esp32s3.cpu0');cmd('halt');halted=True;start=time.monotonic()
 v['running_elf_sha256']=bytes(read(offset['app_hash'],8,32)).hex();assert v['running_elf_sha256']==hashlib.sha256(elf.read_bytes()).hexdigest()
 wr=read(0x6000702c,32,1)[0];rd=read(0x60007030,32,1)[0];purpose=read(0x60007038,32,1)[0]
 v['key3_public_configuration']={'purpose':(purpose>>4)&15,'required_hmac_up_purpose':8,'read_protected':bool(rd&(1<<3)),'key_write_protected':bool(wr&(1<<26)),'purpose_write_protected':bool(wr&(1<<11))}
 node=read(offset['part_head'],32,1)[0];seen=set();assert node
 while node:
  assert node not in seen and len(seen)<24 and (0x3c000000<=node<0x3e000000 or 0x3fc80000<=node<0x3fd00000);seen.add(node)
  data=bytes(read(node,8,offset['part_size']));label=data[offset['label']:offset['label']+17].split(b'\0')[0].decode('ascii');address=int.from_bytes(data[offset['address']:offset['address']+4],'little');size=int.from_bytes(data[offset['size']:offset['size']+4],'little');v['partitions'].append({'label':label,'address':address,'size':size});node=int.from_bytes(data[offset['next']:offset['next']+4],'little')
 cmd('resume');halted=False;v['halt_seconds']=time.monotonic()-start;assert v['halt_seconds']<.2;cmd('shutdown');conn.close();conn=None;server.wait(timeout=10);v['completed']=True;save();print(v,flush=True)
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
