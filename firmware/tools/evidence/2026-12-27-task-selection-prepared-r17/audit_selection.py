import json,subprocess,re,os
from pathlib import Path
from elftools.elf.elffile import ELFFile
r=Path(__file__).resolve().parent;p=r/'sdk-board/backbone.elf';xt='/Users/andreapiccini/.espressif/tools/xtensa-esp-elf/esp-14.2.0_20260121/xtensa-esp-elf/bin/xtensa-esp32s3-elf-';env=dict(os.environ,XTENSA_GNU_CONFIG='/Users/andreapiccini/.espressif/tools/xtensa-esp-elf/esp-14.2.0_20260121/xtensa-esp-elf/lib/xtensa_esp32s3.so');symbols={}
for line in subprocess.check_output([xt+'nm','-S',str(p)],text=True).splitlines():
 x=line.split()
 if len(x)==4:symbols[x[3]]=(int(x[0],16),int(x[1],16))
 elif len(x)==3:symbols[x[2]]=(int(x[0],16),0)
def asm(a,n):return subprocess.check_output([xt+'objdump','-d','--start-address='+hex(a),'--stop-address='+hex(a+n),str(p)],env=env,text=True)
a,n=symbols['_frxt_dispatch'];dispatch=asm(a,40);assert re.search(r'call4\s+[0-9a-f]+\s+<__wrap_vTaskSwitchContext>',dispatch)
a,n=symbols['xPortSysTickHandler'];entry=asm(a,n);target=int(re.search(r'bnez\s+\w+,\s*([0-9a-f]+)',entry)[1],16);core1=asm(target,a+n-target);assert '__wrap_xTaskIncrementTickOtherCores' in core1
bodies={}
for name,original in [('__wrap_xTaskIncrementTickOtherCores','xTaskIncrementTickOtherCores'),('__wrap_vTaskSwitchContext','vTaskSwitchContext')]:
 a,n=symbols[name];text=asm(a,n);assert len(re.findall(r'call8\s+[0-9a-f]+\s+<'+original+'>',text))==1;assert 'callx' not in text;bodies[name]=text
 calls=re.findall(r'call8\s+([0-9a-f]+)\s+<([^>]+)>',text)
 assert all(0x40370000<=int(addr,16)<0x403e0000 for addr,name in calls),calls
 frames={}
with p.open('rb') as stream:
 e=ELFFile(stream)
 for s in e.get_section_by_name('.symtab').iter_symbols():
  if s.name in ['calibrateNativeTimer','hal_native_timer_sample','hal_native_timer_mark','scheduler_native_timer_poll','__wrap_xTaskIncrementTickOtherCores','__wrap_vTaskSwitchContext']:
   sec=e.get_section(s['st_shndx']);o=s['st_value']-sec['sh_addr'];b=sec.data()[o:o+3];assert b[0]==0x36;frames[s.name]=((int.from_bytes(b,'little')>>12)&0xfff)*8
runtime=sum(frames[x] for x in ['calibrateNativeTimer','hal_native_timer_sample','hal_native_timer_mark','scheduler_native_timer_poll']);irq=max(frames[x] for x in ['__wrap_xTaskIncrementTickOtherCores','__wrap_vTaskSwitchContext']);assert runtime<=256 and irq<=64
v={'passed':True,'scope':'Unloaded diagnostic only. Actual assembly call4 selects windowed C wrapper; no argument/return ABI altered. Original routines called once; wrapper calls all IRAM. Not physical validation','dispatch':dispatch,'core1_tick_branch':core1,'wrappers':bodies,'frames':frames,'runtime_extra_direct_bytes':runtime,'runtime_cap':256,'irq_extra_direct_bytes':irq,'irq_cap':64}
(r/'wrapper-stack-audit.json').write_text(json.dumps(v,indent=2)+'\n');print({k:v[k] for k in ['passed','frames','runtime_extra_direct_bytes','irq_extra_direct_bytes']})
