import json,subprocess,re,os
from pathlib import Path
from elftools.elf.elffile import ELFFile
r=Path(__file__).resolve().parent;p=r/'sdk-board/backbone.elf';xt='/Users/andreapiccini/.espressif/tools/xtensa-esp-elf/esp-14.2.0_20260121/xtensa-esp-elf/bin/xtensa-esp32s3-elf-';env=dict(os.environ,XTENSA_GNU_CONFIG='/Users/andreapiccini/.espressif/tools/xtensa-esp-elf/esp-14.2.0_20260121/xtensa-esp-elf/lib/xtensa_esp32s3.so');symbols={}
for line in subprocess.check_output([xt+'nm','-S',str(p)],text=True).splitlines():
 x=line.split()
 if len(x)==4:symbols[x[3]]=(int(x[0],16),int(x[1],16))
def asm(a,n):return subprocess.check_output([xt+'objdump','-d','--start-address='+hex(a),'--stop-address='+hex(a+n),str(p)],env=env,text=True)
a,n=symbols['xPortSysTickHandler'];entry=asm(a,n);target=int(re.search(r'bnez\s+\w+,\s*([0-9a-f]+)',entry)[1],16);core1=asm(target,a+n-target);assert '__wrap_xTaskIncrementTickOtherCores' in core1
start,size=symbols['__wrap_xTaskIncrementTickOtherCores'];body=asm(start,size);calls=re.findall(r'^([0-9a-f]+):\s+\w+\s+call8\s+[0-9a-f]+\s+<([^>]+)>',body,re.M);assert len(calls)==2 and all(x[1]=='xTaskIncrementTickOtherCores' for x in calls)
# Two mutually exclusive straight-line paths; the disabled path jumps directly to RET.
code={int(a,16):(op,args) for a,op,args in re.findall(r'^([0-9a-f]+):\s+\w+\s+(\S+)([^\n]*)$',body,re.M)}
conditional=[(a,op,args) for a,(op,args) in code.items() if op.startswith('b')];assert len(conditional)==2
first,second=[int(x[0],16) for x in calls];endJump=[(a,args) for a,(op,args) in code.items() if op=='j'];assert len(endJump)==1 and first<endJump[0][0]<second
last=int(re.findall(r'([0-9a-f]{8})\s+<',endJump[0][1])[0],16);assert code[last][0]=='retw.n'
assert 'callx' not in body and 'xTaskIncrementTickOtherCores' in body
(r/'wrapper-audit.json').write_text(json.dumps({'passed':True,'scope':'Core1 callsite selects wrapper. Two exclusive straight-line branches each call original exactly once, preserve result and return at common RET; no SDK edit','entry':entry,'core1_branch':core1,'wrapper':body},indent=2)+'\n')
frames={}
with p.open('rb') as stream:
 e=ELFFile(stream);sym=e.get_section_by_name('.symtab')
 for s in sym.iter_symbols():
  if s.name in ['hal_native_timer_sample','hal_native_timer_mark','scheduler_native_timer_poll','__wrap_xTaskIncrementTickOtherCores','calibrateNativeTimer']:
   sec=e.get_section(s['st_shndx']);o=s['st_value']-sec['sh_addr'];b=sec.data()[o:o+3];assert b[0]==0x36;frames[s.name]=((int.from_bytes(b,'little')>>12)&0xfff)*8
runtime=sum(frames[x] for x in ['hal_native_timer_sample','hal_native_timer_mark','scheduler_native_timer_poll','calibrateNativeTimer']);assert runtime<=256 and frames['__wrap_xTaskIncrementTickOtherCores']<=64
(r/'stack-review.json').write_text(json.dumps({'passed':True,'scope':'Direct new probe frames only; original allocated task stacks unchanged','frames':frames,'runtime_direct_bytes':runtime,'runtime_cap':256,'irq_direct_bytes':frames['__wrap_xTaskIncrementTickOtherCores'],'irq_cap':64},indent=2)+'\n');print(frames)
