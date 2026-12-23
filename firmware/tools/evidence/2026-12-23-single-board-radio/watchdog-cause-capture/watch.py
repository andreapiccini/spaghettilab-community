import json,subprocess,re,socket,time,hashlib,traceback
from pathlib import Path
r=Path(__file__).resolve().parent;w=r.parent.parent;elf=w/'v1-radio-flow-frames-2026-12-23/sdk-board/backbone.elf';out=r/'watch-result.json';assert not out.exists()
gdb='/Users/andreapiccini/.espressif/tools/xtensa-esp-elf-gdb/16.3_20250913/xtensa-esp-elf-gdb/bin/xtensa-esp32s3-elf-gdb'
expr={'app_hash':'(unsigned)&esp_app_desc.app_elf_sha256','fault':"(unsigned)&'health_supervisor.c'::health.fault.cause",'service_stamp':"(unsigned)&'health_supervisor.c'::service_stamp",'runtime_stamp':"(unsigned)&'health_supervisor.c'::runtime_stamp",'system_last':"(unsigned)&'health_supervisor.c'::health.parts[4].last",'list_bytes':'sizeof(List_t)','list_next':'(unsigned)&((List_t*)0)->xListEnd.pxNext','list_end':'(unsigned)&((List_t*)0)->xListEnd','item_next':'(unsigned)&((ListItem_t*)0)->pxNext','item_owner':'(unsigned)&((ListItem_t*)0)->pvOwner','ready_count':'sizeof(pxReadyTasksLists)/sizeof(List_t)','ready_base':'(unsigned)&pxReadyTasksLists','delay1':'(unsigned)&xDelayedTaskList1','delay2':'(unsigned)&xDelayedTaskList2','suspended':'(unsigned)&xSuspendedTaskList','pending':'(unsigned)&xPendingReadyList','name':'(unsigned)&((TCB_t*)0)->pcTaskName','priority':'(unsigned)&((TCB_t*)0)->uxPriority','top':'(unsigned)&((TCB_t*)0)->pxTopOfStack','state_container':'(unsigned)&((TCB_t*)0)->xStateListItem.pxContainer','event_container':'(unsigned)&((TCB_t*)0)->xEventListItem.pxContainer'}
a=[gdb,'-q','-batch',str(elf)]
for k,v in expr.items():a+=['-ex',f'printf "{k}=%u\\n",{v}']
raw=subprocess.check_output(a,text=True);offset={k:int(v) for k,v in re.findall(r'^(\w+)=(\d+)$',raw,re.M)};assert len(offset)==len(expr),(raw,offset)
(r/'offsets.json').write_text(json.dumps(offset,indent=2)+'\n')
v={'completed':False,'scope':'One watchdog reproduction, read-only RTOS scheduling metadata and savedPC at health-fault watchpoint; no stack/payload/credentials dump, no firmware/register-state patch or watchdog change','elf_sha256':hashlib.sha256(elf.read_bytes()).hexdigest()};server=None;conn=None;halted=False;watch=False;halt_at=0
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
def snap(tcb):
 container=read(tcb+offset['state_container'])[0];priority=read(tcb+offset['priority'])[0];top=read(tcb+offset['top'])[0];assert 0x3c000000<=top<0x3fe00000
 syst=read(offset['system_last'],32,2);system=syst[0]|(syst[1]<<32);stamp=read(offset['service_stamp'])[0]
 return {'tcb':hex(tcb),'priority':priority,'state_container':hex(container),'event_container':hex(read(tcb+offset['event_container'])[0]),'ready_list_for_priority':hex(offset['ready_base']+priority*offset['list_bytes']),'is_ready':container==offset['ready_base']+priority*offset['list_bytes'],'saved_pc':hex(read(top+4)[0]),'service_stamp_mod32':stamp,'system_timestamp_us':system,'service_age_relative_to_system_us':(system-stamp)&0xffffffff,'runtime_stamp_mod32':read(offset['runtime_stamp'])[0]}
try:
 base=Path('/Users/andreapiccini/.espressif/tools/openocd-esp32/v0.12.0-esp32-20251215/openocd-esp32');log=(r/'private-openocd.log').open('wb');server=subprocess.Popen([str(base/'bin/openocd'),'-s',str(base/'share/openocd/scripts'),'-c','tcl_port 6669','-c','gdb_port 3336','-c','telnet_port 4447','-f','board/esp32s3-builtin.cfg','-c','adapter serial 1C:29:04:C2:15:24'],stdout=log,stderr=subprocess.STDOUT);limit=time.monotonic()+15
 while time.monotonic()<limit:
  assert server.poll() is None,'OpenOCD exited'
  try:conn=socket.create_connection(('127.0.0.1',6669),timeout=.5);break
  except OSError:time.sleep(.1)
 assert conn is not None;conn.settimeout(1);conn.setsockopt(socket.IPPROTO_TCP,socket.TCP_NODELAY,1);cmd('targets esp32s3.cpu0')
 finder='proc sbb_find_service {roots ln le it io no} {foreach root $roots {set item [lindex [read_memory [expr {$root+$ln}] 32 1] 0];set end [expr {$root+$le}];set limit 0;while {$item != $end && $item != 0 && $limit < 64} {incr limit;set owner [lindex [read_memory [expr {$item+$io}] 32 1] 0];set name {};foreach n [read_memory [expr {$owner+$no}] 8 16] {if {$n == 0} {break};append name [format %c $n]};if {$name eq {services}} {return $owner};set item [lindex [read_memory [expr {$item+$it}] 32 1] 0]}};return 0}'
 cmd(finder);cmd('halt');halted=True;halt_at=time.monotonic();running=bytes(read(offset['app_hash'],8,32)).hex();assert running==v['elf_sha256'];assert read(offset['fault'],16)[0]==0
 roots=[offset['ready_base']+i*offset['list_bytes'] for i in range(offset['ready_count'])]+[offset[k] for k in ['delay1','delay2','suspended','pending']]
 tcb=int(cmd('sbb_find_service {'+' '.join(map(str,roots))+'} '+' '.join(str(offset[k]) for k in ['list_next','list_end','item_next','item_owner','name'])),0);assert tcb
 v['baseline']=snap(tcb);cmd(f'wp 0x{offset["fault"]:x} 2 w');watch=True;cmd('resume');halted=False;v['initial_halt_seconds']=time.monotonic()-halt_at;v['armed']=True;save();(r/'armed.json').write_text(json.dumps({'armed':True,'image':running,'service':v['baseline']})+'\n');print('RTOS watchpoint armed, no firmware changes',flush=True)
 limit=time.monotonic()+110
 while time.monotonic()<limit:
  state=cmd('esp32s3.cpu0 curstate').strip()
  if state=='halted':
   halted=True;halt_at=time.monotonic();v['fault_cause']=read(offset['fault'],16)[0];v['at_fault']=snap(tcb);cmd(f'rwp 0x{offset["fault"]:x}');watch=False;cmd('resume');halted=False;v['fault_halt_seconds']=time.monotonic()-halt_at;v['captured']=True;break
  time.sleep(.005)
 if watch:cmd(f'rwp 0x{offset["fault"]:x}');watch=False
 cmd('shutdown');conn.close();conn=None;server.wait(timeout=10);v['completed']=True;save();print({k:v.get(k) for k in ['captured','fault_cause','at_fault']},flush=True)
except BaseException as e:v['error']=repr(e);v['traceback']=traceback.format_exc();save();raise
finally:
 if conn is not None:
  try:
   if watch:cmd(f'rwp 0x{offset["fault"]:x}');watch=False
   if halted:cmd('resume');halted=False
   cmd('shutdown')
  except Exception as e:v['cleanup_error']=repr(e)
  conn.close()
 if server is not None:
  try:server.wait(timeout=5)
  except subprocess.TimeoutExpired:server.terminate();server.wait(timeout=5)
 v['cores_resumed']=not halted;v['watch_removed']=not watch;save()
