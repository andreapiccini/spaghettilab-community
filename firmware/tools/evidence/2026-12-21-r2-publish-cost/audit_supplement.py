import subprocess,json,shlex,re,hashlib
from pathlib import Path
r=Path(__file__).resolve().parent;w=r.parent;f=w/'cpu-diagnostic-counters/firmware';xt='/Users/andreapiccini/.espressif/tools/xtensa-esp-elf/esp-14.2.0_20260121/xtensa-esp-elf/bin/xtensa-esp32s3-elf-'
elf=r/'sdk-board/backbone.elf';old=w/'v1-r2-critical-window-2026-12-21/sdk-board/backbone.elf'
def sections(p):return {x.split()[0]:int(x.split()[1]) for x in subprocess.check_output([xt+'size','-A',str(p)],text=True).splitlines() if x.startswith('.') and len(x.split())==3}
a,z=sections(old),sections(elf);delta={k:z.get(k,0)-a.get(k,0) for k in set(a)|set(z)}
d={'completed':False,'scope':'Approved192B publish phase supplement against actual window observer562088; frame growth32B; zero additional IRAM; no MCU timing claim','elf_sha256':hashlib.sha256(elf.read_bytes()).hexdigest(),'static_bytes':sum(delta.get(k,0) for k in ('.dram0.data','.dram0.bss','.noinit','.rtc.data','.rtc.bss','.rtc_noinit','.rtc.force_fast','.rtc.force_slow','.rtc_reserved')),'iram_allocated_delta':sum(v for k,v in delta.items() if k.startswith('.iram')),'iram_instruction_delta':delta.get('.iram0.text',0),'iram_padding_delta':delta.get('.iram0.text_end',0),'aliased_dram_reservation_delta':delta.get('.dram0.dummy',0),'text_delta':sum(v for k,v in delta.items() if 'text' in k),'frames':{}}
assert d['static_bytes']<=192 and d['iram_allocated_delta']<=0 and d['text_delta']<=4096,d
cmds=json.loads((r/'sdk-board/compile_commands.json').read_text())
def frames(module,name,off):
 c=next(x for x in cmds if x['file']==str(f/module/(name+'.c')));args=shlex.split(c['command']);o=r/(('off' if off else 'on')+'-supplement-'+name+'.o');args[args.index('-o')+1]=str(o)
 for flag in ('-MF','-MT'):
  if flag in args:i=args.index(flag);del args[i:i+2]
 args=[x for x in args if x!='-MD' and not(off and x.startswith('-DSBB_DIAG_R2_PUBLISH_COST_TRACE'))]+['-fstack-usage']
 p=subprocess.run(args,cwd=c['directory'],capture_output=True,text=True);assert p.returncode==0,p.stderr
 return {x.split('\t')[0].rsplit(':',1)[1]:int(x.split('\t')[1]) for x in o.with_suffix('.su').read_text().splitlines()}
for module,name in [('app/interpreter','interpreter'),('app/scheduler','scheduler'),('platform/esp32s3','hal_deadline_esp32s3'),('platform/esp32s3','hal_platform_services_esp32s3'),('middleware/internal_bus','internal_bus')]:
 before=frames(module,name,True);after=frames(module,name,False);growth={k:v-before[k] for k,v in after.items() if k in before};assert all(v<=32 for v in growth.values()),growth
 d['frames'][name]={'off':before,'on':after,'growth':growth}
text=subprocess.check_output([xt+'objdump','-d','--disassemble=alarm_callback',str(elf)],text=True);(r/'alarm-callback-disassembly.txt').write_text(text)
assert not re.search(r'__atomic_|__sync_|malloc|calloc|Semaphore|Mutex|syscall_snapshot',text),text
calls=re.findall(r'call\w*\s+([0-9a-f]+)\s+<([^>]+)>',text);assert calls;assert all(0x40370000<=int(addr,16)<0x403e0000 for addr,name in calls),calls;d['irq_callees']=calls
symbols=subprocess.check_output([xt+'nm','-S',str(elf)],text=True);assert re.search(r'3fc[0-9a-f]+ 0000001c B sbb_deadline_syscall_trace',symbols)
d['completed']=True;(r/'supplement-audit.json').write_text(json.dumps(d,indent=2)+'\n');print({k:v for k,v in d.items() if k!='frames'})
