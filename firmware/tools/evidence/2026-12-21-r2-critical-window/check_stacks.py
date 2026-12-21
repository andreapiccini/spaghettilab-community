import json,subprocess,re,socket,time,hashlib,traceback,sys
from pathlib import Path
r=Path(__file__).resolve().parent;elf=r/'sdk-board/backbone.elf';out=r/('stack-'+sys.argv[1]);out.mkdir();gdb='/Users/andreapiccini/.espressif/tools/xtensa-esp-elf-gdb/16.3_20250913/xtensa-esp-elf-gdb/bin/xtensa-esp32s3-elf-gdb';base=Path('/Users/andreapiccini/.espressif/tools/openocd-esp32/v0.12.0-esp32-20251215/openocd-esp32');xt='/Users/andreapiccini/.espressif/tools/xtensa-esp-elf/esp-14.2.0_20260121/xtensa-esp-elf/bin/xtensa-esp32s3-elf-';d={'completed':False,'scope':'Idle-only Runtime and worker watermark snapshot; aggregate watermark only,no RAM dump,no breakpoints or firmware calls; not timing qualification','commands':[]};server=None;s=None;halted=False
expr={'stack':'(unsigned)&((TCB_t*)0)->pxStack','end':'(unsigned)&((TCB_t*)0)->pxEndOfStack','name':'(unsigned)&((TCB_t*)0)->pcTaskName','list_bytes':'sizeof(List_t)','list_next':'(unsigned)&((List_t*)0)->xListEnd.pxNext','list_end':'(unsigned)&((List_t*)0)->xListEnd','item_next':'(unsigned)&((ListItem_t*)0)->pxNext','item_owner':'(unsigned)&((ListItem_t*)0)->pvOwner','ready_count':'sizeof(pxReadyTasksLists)/sizeof(List_t)'}
def save():(out/'result.json').write_text(json.dumps(d,indent=2)+'\n')
def command(c):
 s.sendall(c.encode()+b'\x1a');b=bytearray()
 while not b.endswith(b'\x1a'):
  x=s.recv(65536)
  if not x:raise RuntimeError('OpenOCD closed')
  b.extend(x)
 ans=b[:-1].decode();d['commands'].append({'command':c,'reply':ans});return ans
word=lambda a:int(command(f'read_memory 0x{a:x} 32 1'),0)
try:
 proof=json.loads((r/'candidate-install-1/result.json').read_text());assert proof['completed'] and proof['sdk_confirmation_observed'];
 session=json.loads((r.parent/'runtime-window-session44-2026-12-21/session-44-state.json').read_text());assert session['actions'][-1]['completed'] and session['actions'][-1]['status_after']['program_state']==0,'Never halt during active bench';d['image_sha256']=json.loads((r/'candidate-build.json').read_text())['image']['sha256'];d['elf_sha256']=hashlib.sha256(elf.read_bytes()).hexdigest()
 a=[gdb,'-q','-batch',str(elf)]
 for k,v in expr.items():a+=['-ex',f'printf "{k}=%u\n",{v}']
 text=subprocess.check_output(a,text=True);offset={k:int(v) for k,v in re.findall(r'^(\w+)=(\d+)$',text,re.M)};assert len(offset)==len(expr);d['offsets']=offset
 nm=subprocess.check_output([xt+'nm',str(elf)],text=True);sym={x.split()[2]:int(x.split()[0],16) for x in nm.splitlines() if len(x.split())==3};lists=[sym['pxReadyTasksLists']+i*offset['list_bytes'] for i in range(offset['ready_count'])]+[sym[k] for k in ('xDelayedTaskList1','xDelayedTaskList2','xSuspendedTaskList')]
 log=(out/'private-openocd.log').open('wb');server=subprocess.Popen([str(base/'bin/openocd'),'-s',str(base/'share/openocd/scripts'),'-f','board/esp32s3-builtin.cfg'],stdout=log,stderr=subprocess.STDOUT);limit=time.monotonic()+15
 while time.monotonic()<limit:
  assert server.poll() is None,'OpenOCD exited'
  try:s=socket.create_connection(('127.0.0.1',6666),timeout=.5);break
  except OSError:time.sleep(.1)
 assert s is not None;s.settimeout(8);s.setsockopt(socket.IPPROTO_TCP,socket.TCP_NODELAY,1);command('targets esp32s3.cpu0');command('halt');halted=True;start=time.monotonic();tcbs=set();command('proc sbb_stack_unused {base size} {set free 0; while {$free < $size} {set count 128; if {$size-$free < 128} {set count [expr {$size-$free}]}; foreach byte [read_memory [expr {$base+$free}] 8 $count] {if {$byte != 165} {return $free}; incr free}}; return $free}')
 for addr in lists:
  sentinel=addr+offset['list_end'];node=word(addr+offset['list_next']);seen=set()
  while node!=sentinel:
   assert node not in seen and len(seen)<64;seen.add(node);tcbs.add(word(node+offset['item_owner']));node=word(node+offset['item_next'])
 matches={}
 for tcb in tcbs:
  assert 0x3fc80000<=tcb<0x3fd00000
  name=bytes(int(x,0) for x in command(f'read_memory 0x{tcb+offset["name"]:x} 8 16').split()).split(b'\0')[0]
  if name in (b'runtime',b'services'):
   assert name.decode() not in matches
   stack=word(tcb+offset['stack']);end=word(tcb+offset['end']);expected=16384 if name==b'runtime' else 4096
   assert expected-15<=end-stack+1<=expected
   # Aggregate inside OpenOCD; no RAM bytes returned to host or persisted.
   unused=int(command(f'sbb_stack_unused 0x{stack:x} {end-stack+1}'),0)
   matches[name.decode()]={'stack_bytes':end-stack+1,'free_watermark_bytes':unused}
 assert set(matches)=={'runtime','services'};d['stacks']=matches
 for symbol in ['sbb_runtime_service_task_heap_bytes','sbb_runtime_service_queue_heap_bytes','sbb_runtime_service_internal_free','sbb_runtime_service_internal_largest']:
  d[symbol]=word(sym[symbol])
 fields=['count','invalid','max_us','begin_us','end_us','lock','caller_pc','irq_before','irq_after','deadline_us','first_us','last_us','applied_request','enabled'];values=[int(x,0) for x in command(f'read_memory 0x{sym["sbb_deadline_lock_trace"]:x} 32 {len(fields)}').split()];assert len(values)==len(fields);d['lock_trace']=dict(zip(fields,values))
 fields2=['current.deadline_us','current.entered_us','current.armed_us','current.ready_us','current.irq_entry','current.flags','worst.deadline_us','worst.entered_us','worst.armed_us','worst.irq_us','worst.ready_us','worst.resume_us','worst.phase','worst.irq_phase','worst.flags','count','invalid','canceled'];values2=[int(x,0) for x in command(f'read_memory 0x{sym["sbb_deadline_resume_trace"]:x} 32 {len(fields2)}').split()];assert len(values2)==len(fields2);d['resume_trace']=dict(zip(fields2,values2))
 d['deadline_heap_bytes']=word(sym['sbb_deadline_heap_bytes']);d['deadline_irq_core']=word(sym['sbb_deadline_irq_core']);assert d['deadline_heap_bytes']<=4096 and d['deadline_irq_core']==1
 fields3=['version','irq_us','deadline_us','context_meta','vm_pc','flags','invalid_irq_samples'];values3=[int(x,0) for x in command(f'read_memory 0x{sym["sbb_deadline_syscall_trace"]:x} 32 {len(fields3)}').split()];d['syscall_trace']=dict(zip(fields3,values3))
 addr=sym['sbb_critical_window_trace'];header=['version','current_epoch','invalid','canceled'];values=[int(x,0) for x in command(f'read_memory 0x{addr:x} 32 4').split()];window=dict(zip(header,values))
 prefix=['id','program_epoch','deadline_us','ready_us','resume_us','armed_us','flags'];values=[int(x,0) for x in command(f'read_memory 0x{addr+16:x} 32 7').split()];sample=dict(zip(prefix,values));sample['phase_us']=[int(x,0) for x in command(f'read_memory 0x{addr+44:x} 16 14').split()]
 tail=['other_vm_us','fragment_max_us','fragment_pt','fragment_begin_us','syscall_pre_us','syscall_post_us','syscall_max_us','syscall_meta','syscall_pc','syscall_begin_us','syscall_end_us','counts'];values=[int(x,0) for x in command(f'read_memory 0x{addr+72:x} 32 12').split()];sample.update(dict(zip(tail,values)));window['worst']=sample;d['critical_window']=window
 d['tasks_enumerated']=len(tcbs);command('resume');halted=False;d['halted_seconds']=time.monotonic()-start;command('shutdown');s.close();s=None;server.wait(timeout=10)
 d['completed']=matches['services']['free_watermark_bytes']>=2048 and matches['runtime']['free_watermark_bytes']>=512 and d['sbb_runtime_service_task_heap_bytes']+d['sbb_runtime_service_queue_heap_bytes']+d['deadline_heap_bytes']<=12288
 save();print({k:v for k,v in d.items() if k not in ('commands','offsets')},flush=True);assert d['completed'],'Stack/heap gate failed'

except BaseException as e:d['error']=repr(e);d['traceback']=traceback.format_exc();save();raise
finally:
 if s is not None:
  try:
   if halted:command('resume');halted=False
   command('shutdown')
  except Exception as e:d['cleanup_error']=repr(e)
  s.close()
 if server is not None:
  try:server.wait(timeout=5)
  except subprocess.TimeoutExpired:server.terminate();server.wait(timeout=5)
 d['cores_resumed']=not halted;save()
