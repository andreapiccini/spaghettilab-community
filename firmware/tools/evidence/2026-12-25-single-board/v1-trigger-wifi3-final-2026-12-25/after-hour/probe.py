import json,subprocess,re,socket,time,hashlib
from pathlib import Path
r=Path(__file__).resolve().parent;root=r.parent;w=root.parent;out=r/'result.json';assert not out.exists();elf=root/'sdk-board/backbone.elf';gdb='/opt/espressif/tools/xtensa-esp-elf-gdb/16.3_20250913/xtensa-esp-elf-gdb/bin/xtensa-esp-elf-gdb-no-python';base=Path('/opt/espressif/tools/openocd-esp32/v0.12.0-esp32-20251215/openocd-esp32')
expr={'app_hash':'(unsigned)&esp_app_desc.app_elf_sha256','heaps':'(unsigned)&registered_heaps','heap_node_bytes':'sizeof(struct heap_t_)','heap_handle':'(unsigned)&((struct heap_t_*)0)->heap','heap_next':'(unsigned)&((struct heap_t_*)0)->next','heap_start':'(unsigned)&((struct heap_t_*)0)->start','heap_end':'(unsigned)&((struct heap_t_*)0)->end','heap_free':'(unsigned)&((struct multi_heap_info*)0)->free_bytes','heap_min':'(unsigned)&((struct multi_heap_info*)0)->minimum_free_bytes','heap_pool':'(unsigned)&((struct multi_heap_info*)0)->pool_size'}
expr.update({'slots_address':'(unsigned)&big_static_slots','slots_record_bytes':'sizeof(BigStaticSlot)','cache_owner':"(unsigned)&'tx.c'::replies_storage"})
expr.update({'sampler_failure':"(unsigned)&'sampler_digital.c'::sampler_dma_failure",'ready':'(unsigned)&pxReadyTasksLists','delayed1':'(unsigned)&xDelayedTaskList1','delayed2':'(unsigned)&xDelayedTaskList2','suspended':'(unsigned)&xSuspendedTaskList','termination':'(unsigned)&xTasksWaitingTermination','task_count':'(unsigned)&uxCurrentNumberOfTasks','tcb_stack':'(unsigned)&((TCB_t*)0)->pxStack','tcb_end':'(unsigned)&((TCB_t*)0)->pxEndOfStack','tcb_name':'(unsigned)&((TCB_t*)0)->pcTaskName','tcb_state':'(unsigned)&((TCB_t*)0)->xStateListItem','list_bytes':'sizeof(List_t)'})
expr.update({'power_retry':"(unsigned)&'power.c'::sbb_power_retry_stats",'power_failures':"(unsigned)&'power.c'::p.failures",'safety_history':"(unsigned)&'safety_supervisor.c'::safety.history_count",'safety_state':"(unsigned)&'safety_supervisor.c'::safety.state"})
a=[gdb,'-q','-batch',str(elf)]
for k,v in expr.items():a+=['-ex',f'printf "{k}=%u\\n",{v}']
import os
os.environ['XTENSA_GNU_CONFIG']='/opt/espressif/tools/xtensa-esp-elf-gdb/16.3_20250913/xtensa-esp-elf-gdb/lib/xtensa_esp32s3.so'
raw=subprocess.check_output(a,text=True);offset={k:int(v) for k,v in re.findall(r'^(\w+)=(\d+)$',raw,re.M)};assert len(offset)==len(expr),(raw,offset)
v={'completed':False,'scope':'Allocator bookkeeping only after rows isolated, exact running image, radio state supplied by controller; region minima are conservative, allocator and bounded stack-fill metadata only; no payload/credential output or firmware calls'};server=None;conn=None;halted=False;start=0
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
 v['last_digital_dma_failure']=read(offset['sampler_failure'],32,1)[0]
 meta=[int(x,0) for x in cmd(f"concat [read_memory 0x{offset['power_retry']:x} 32 8] [read_memory 0x{offset['power_failures']:x} 8 1] [read_memory 0x{offset['safety_history']:x} 8 1] [read_memory 0x{offset['safety_state']:x} 32 1]").split()];assert len(meta)==11;v['power_retry_words']=meta[:8];v['power_pending_failures']=meta[8];v['safety_history_count']=meta[9];v['safety_state']=meta[10]
 assert offset['heap_node_bytes']==36 and offset['heap_handle']==28 and offset['heap_next']==32
 assert offset['heap_start']==12 and offset['heap_end']==16 and offset['heap_free']==4 and offset['heap_min']==8 and offset['heap_pool']==12
 node=read(offset['heaps'],32,1)[0];seen=set();v['heap_regions']=[]
 while node:
  assert 0x3fc80000<=node<0x3fd00000 and node not in seen and len(seen)<24
  seen.add(node);words=read(node,32,9);caps=words[0]|words[1]|words[2];begin,end,handle,node=words[3],words[4],words[7],words[8]
  if not handle:continue
  assert 0x3c000000<=handle<0x3fd00000 or 0x600fe000<=handle<0x60100000
  h=read(handle,32,4);free,minimum,pool=h[1:4];assert 0<=minimum<=free<=pool<=end-begin+1
  v['heap_regions'].append({'start':hex(begin),'end':hex(end),'caps':caps,'free_bytes':free,'minimum_free_bytes':minimum,'pool_bytes':pool,'rtc':0x600fe000<=begin<0x60100000,'handle':handle})
 regions=v['heap_regions'];v['memory']={'ordinary_internal_free_bytes':sum(x['free_bytes'] for x in regions if x['caps']&2048 and x['caps']&4 and not x['rtc']),'rtc_free_bytes':sum(x['free_bytes'] for x in regions if x['caps']&2048 and x['rtc']),'psram_free_bytes':sum(x['free_bytes'] for x in regions if x['caps']&1024),'psram_pool_bytes':sum(x['pool_bytes'] for x in regions if x['caps']&1024),'ordinary_internal_pool_bytes':sum(x['pool_bytes'] for x in regions if x['caps']&2048 and x['caps']&4 and not x['rtc']),'ordinary_internal_minimum_free_sum_bytes':sum(x['minimum_free_bytes'] for x in regions if x['caps']&2048 and x['caps']&4 and not x['rtc']),'psram_minimum_free_sum_bytes':sum(x['minimum_free_bytes'] for x in regions if x['caps']&1024)}
 assert offset['slots_record_bytes']==12
 words=read(offset['slots_address'],32,24);owners=[{'owner':words[i],'block':words[i+1],'size':words[i+2]} for i in range(0,24,3) if words[i]]
 assert len(owners)==8 and len({x['owner'] for x in owners})==8
 cached=[x for x in owners if x['owner']==offset['cache_owner']];assert len(cached)==1 and cached[0]['size']==4992
 assert read(offset['cache_owner'],32,1)[0]==cached[0]['block']
 assert any(x['caps']&1024 and int(x['start'],16)<=cached[0]['block'] and cached[0]['block']+4992<=int(x['end'],16)+1 for x in v['heap_regions'])
 v['persistent_storage']={'used_slots':len(owners),'limit':8,'cache_bytes':4992,'cache_in_psram':True,'owners':owners}
 cmd('resume');halted=False;v['heap_halt_seconds']=time.monotonic()-start
 # Largest allocable block from TLSF free-list metadata, separate bounded snapshots.
 for region in v['heap_regions']:
  handle=region['handle'];lo=int(region['start'],16);hi=int(region['end'],16)+1
  script='set c [lindex [read_memory {handle+16} 32 1] 0]; set h [read_memory $c 32 9]; set fields [lindex $h 4]; set flcount [expr {{$fields&31}}]; set slcount [expr {{($fields>>14)&63}}]; set small [expr {{($fields>>23)&255}}]; set bitmap [lindex $h 6]; set largest 0; set seen 0; set complete 1; set end [expr {{[clock milliseconds]+20}}]; if {{$flcount<1||$flcount>31||$slcount<1||$slcount>32}} {{error "TLSF dimensions"}}; if {{$bitmap}} {{set fl [expr {{$flcount-1}}]; while {{$fl>=0&&!(($bitmap>>$fl)&1)}} {{incr fl -1}}; set slbits [lindex [read_memory [expr {{[lindex $h 7]+4*$fl}}] 32 1] 0]; set sl [expr {{$slcount-1}}]; while {{$sl>=0&&!(($slbits>>$sl)&1)}} {{incr sl -1}}; if {{$fl<0||$sl<0}} {{error "TLSF bitmap"}}; set block [lindex [read_memory [expr {{[lindex $h 8]+4*($fl*$slcount+$sl)}}] 32 1] 0]; while {{$block!=$c}} {{if {{$seen>=64||[clock milliseconds]>$end}} {{set complete 0;break}}; if {{$block<{lo}||$block+16>{hi}} {{error "TLSF bounds"}}; set b [read_memory $block 32 4]; set size [lindex $b 1]; if {{!($size&1)}} {{error "not free"}}; set size [expr {{$size&~3}}]; if {{$size>$largest}} {{set largest $size}}; set block [lindex $b 2]; incr seen}} }}; list $largest $slcount $small $complete $seen'.replace('{handle+16}',str(handle+16)).replace('{lo}',str(lo)).replace('{hi}',str(hi)).replace('{{','{').replace('}}','}')
  cmd('halt');halted=True;start=time.monotonic();values=[int(x,0) for x in cmd(script).split()];cmd('resume');halted=False
  assert len(values)==5 and values[3]==1,values
  size,slcount,small,_,nodes=values
  if size>=small and size:interval=(1<<(size.bit_length()-1))//slcount;fit=size&~(interval-1)
  else:fit=size
  region.update(largest_allocable_block_bytes=fit,largest_free_physical_block_bytes=size,largest_bucket_nodes=nodes,largest_halt_seconds=time.monotonic()-start)
  time.sleep(.025)
 v['memory']['ordinary_internal_largest_allocable_bytes']=max((x['largest_allocable_block_bytes'] for x in v['heap_regions'] if x['caps']&2048 and x['caps']&4 and not x['rtc']),default=0)
 v['memory']['psram_largest_allocable_bytes']=max((x['largest_allocable_block_bytes'] for x in v['heap_regions'] if x['caps']&1024),default=0)
 assert [offset[x] for x in ['tcb_stack','tcb_end','tcb_name','tcb_state','list_bytes']]==[48,72,52,4,20]
 lists=[offset['ready']+20*i for i in range(25)]+[offset[k] for k in ['delayed1','delayed2','suspended','termination']]
 # Read metadata only; one server-side batch avoids host-roundtrip pauses.
 script='set result {}; '
 for address in lists:
  script+=f'set a {address}; set h [read_memory $a 32 5]; set n [lindex $h 0]; set item [lindex $h 3]; set sentinel [expr {{$a+8}}]; if {{$n>64}} {{error "list count"}}; for {{set i 0}} {{$i<$n}} {{incr i}} {{if {{$item==$sentinel||$item<0x3fc80000||$item>=0x3fd00000}} {{error "list pointer"}}; set li [read_memory $item 32 5]; set owner [lindex $li 3]; if {{$owner+4!=$item||[lindex $li 4]!=$a}} {{error "list owner"}}; lappend result [join [read_memory $owner 32 19] ,]; set item [lindex $li 1]}}; if {{$item!=$sentinel}} {{error "list tail"}}; '
 script+=f'lappend result COUNT:[lindex [read_memory {offset["task_count"]} 32 1] 0]; join $result |'
 cmd('halt');halted=True;start=time.monotonic();raw=cmd(script);cmd('resume');halted=False;v['census_halt_seconds']=time.monotonic()-start
 parts=raw.split('|');assert parts[-1].startswith('COUNT:'),raw
 count=int(parts.pop().split(':')[1],0);tasks=[]
 for part in parts:
  words=[int(x,0) for x in part.split(',')];assert len(words)==19
  low,high=words[12],words[18];name=b''.join(x.to_bytes(4,'little') for x in words[13:17]).split(b'\0')[0].decode('ascii')
  assert 0x3fc80000<=low<high<0x3fd00000
  tasks.append({'name':name,'priority':words[11],'stack_start':low,'stack_end':high,'stack_range_bytes':high-low+1})
 assert len(tasks)==count and len({t['stack_start'] for t in tasks})==count
 v['tasks']=tasks;v['stack_method']='Standard A5 free prefix, first1024 bytes maximum, separate bounded halt per task, lower bound when prefix reaches cap; no stack contents returned. Lifecycle stable with radiosREADY; not a maximum-load guarantee.'
 # Prefix scan stops at first used byte; no monotonicity assumption beyond prefix.
 for task in tasks:
  low=task['stack_start'];limit=min(1024,task['stack_range_bytes']);limit-=limit%4
  script=f'set n 0; set done 0; set timed 0; set end [expr {{[clock milliseconds]+20}}]; for {{set off 0}} {{$off<{limit}&&!$done}} {{incr off 64}} {{if {{[clock milliseconds]>$end}} {{set timed 1; break}}; set bytes [expr {{{limit}-$off}}]; if {{$bytes>64}} {{set bytes 64}}; set words [read_memory [expr {{{low}+$off}}] 32 [expr {{$bytes/4}}]]; foreach word $words {{for {{set b 0}} {{$b<4}} {{incr b}} {{if {{(($word>>($b*8))&255)!=165}} {{set done 1; break}}; incr n}}; if {{$done}} {{break}}}} }}; list $n $done $timed'
  cmd('halt');halted=True;start=time.monotonic();values=[int(x,0) for x in cmd(script).split()];cmd('resume');halted=False
  assert len(values)==3;task.update(free_prefix_bytes=values[0],exact_free_prefix=bool(values[1]),scan_timed_out=bool(values[2]),halt_seconds=time.monotonic()-start)
  time.sleep(.025)
 v['stack_census_complete']=True;cmd('shutdown');conn.close();conn=None;server.wait(timeout=10);v['completed']=True;save();print({'heap_and_stack_metadata_completed':True,'tasks':len(tasks),'minimum_prefix_bytes':min(x['free_prefix_bytes'] for x in tasks)},flush=True)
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
