import json,subprocess,re,hashlib
from pathlib import Path
r=Path(__file__).resolve().parent;w=r.parent;b=r/'sdk-board';ref=w/'v1-r2-vport-comm-hint-2026-12-22/sdk-board';xt='/Users/andreapiccini/.espressif/tools/xtensa-esp-elf/esp-14.2.0_20260121/xtensa-esp-elf/bin/xtensa-esp32s3-elf-'
def sections(p):return {x.split()[0]:int(x.split()[1]) for x in subprocess.check_output([xt+'size','-A',str(p/'backbone.elf')],text=True).splitlines() if x.startswith('.') and len(x.split())==3}
a,z=sections(ref),sections(b);delta={k:z.get(k,0)-a.get(k,0) for k in set(a)|set(z)}
static=['.dram0.data','.dram0.bss','.noinit','.rtc.data','.rtc.bss','.rtc_noinit','.rtc.force_fast','.rtc.force_slow','.rtc_reserved']
d={'completed':False,'scope':'First-resume Q8 vs e10; quantum shortened with same logical budget, mean-first comparison; physical qualification pending','elf_sha256':hashlib.sha256((b/'backbone.elf').read_bytes()).hexdigest(),'static_bytes':sum(delta.get(k,0) for k in static),'text_delta':sum(v for k,v in delta.items() if 'text' in k),'iram_delta':sum(v for k,v in delta.items() if k.startswith('.iram')),'dram_alias_reservation_delta':delta.get('.dram0.dummy',0),'config_identical':(b/'sdkconfig').read_bytes()==(ref/'sdkconfig').read_bytes()}
assert 0<=d['static_bytes']<=72 and abs(d['text_delta'])<=5120 and d['iram_delta']==0 and d['config_identical'],d
commands=json.loads((b/'compile_commands.json').read_text());diag=sorted(set(x for c in commands for x in re.findall(r'-DSBB_DIAG_[A-Z0-9_]+(?:=[^ ]+)?',c['command'])));assert not diag,diag;d['compiled_diagnostic_flags']=diag
symbols=subprocess.check_output([xt+'nm',str(b/'backbone.elf')],text=True)
for name in ['sbb_deadline_lock_trace','sbb_deadline_resume_trace','sbb_deadline_syscall_trace','sbb_critical_window_trace','sbb_row_lock_trace']:assert not re.search(r'\b'+name+r'$',symbols,re.M),name
before=json.loads((w/'v1-r2-vport-comm-hint-2026-12-22/resource-audit.json').read_text());after=json.loads((r/'resource-audit.json').read_text());d['frame_growth']={}
for module,values in after['frames'].items():
 old=before['frames'][module];old=old.get('candidate',old);new=values.get('candidate',values)
 growth={k:v-old[k] for k,v in new.items() if k in old};assert all(v<=32 for v in growth.values()),(module,growth);d['frame_growth'][module]=growth
text=subprocess.check_output([xt+'objdump','-d','--disassemble=alarm_callback',str(b/'backbone.elf')],text=True);(r/'alarm-callback-disassembly.txt').write_text(text)
assert not re.search(r'__atomic_|__sync_|malloc|calloc|Semaphore|Mutex|syscall_snapshot',text)
calls=re.findall(r'call\w*\s+([0-9a-f]+)\s+<([^>]+)>',text);assert calls and all(0x40370000<=int(addr,16)<0x403e0000 for addr,name in calls),calls;d['irq_callees']=calls
assert after['completed'];d['completed']=True;(r/'supplement-audit.json').write_text(json.dumps(d,indent=2)+'\n');print({k:v for k,v in d.items() if k!='frame_growth'})
p=r/'comm-audit.json';v=json.loads(p.read_text());v.update(scope=d['scope'],deadline_trace_on=False,other_diagnostic_flags_off=True,compiled_diagnostic_flags=[]);p.write_text(json.dumps(v,indent=2)+'\n')
