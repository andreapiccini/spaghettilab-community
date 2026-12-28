from pathlib import Path
import json,re,subprocess,hashlib
r=Path(__file__).resolve().parent;f=r.parent/'cpu-diagnostic-counters/firmware';elf=r/'sdk-board/backbone.elf';m=r/'sdk-board/backbone.map';xt='/Users/andreapiccini/.espressif/tools/xtensa-esp-elf/esp-14.2.0_20260121/xtensa-esp-elf/bin/xtensa-esp32s3-elf-'
wanted=set(re.findall(r':([A-Za-z0-9_]+) \(noflash_text\)',(f/'platform/esp32s3/r2_wake_cluster_extended.lf').read_text()+(f/'platform/esp32s3/program_manager_runtime.lf').read_text()+(f/'platform/esp32s3/runtime_prefix.lf').read_text()+(f/'platform/esp32s3/runtime_prefix_wait.lf').read_text()+(f/'platform/esp32s3/runtime_prefix_heartbeat.lf').read_text()+(f/'platform/esp32s3/deadline_early_handoff.lf').read_text()+(f/'platform/esp32s3/row_empty_prefix.lf').read_text()+(f/'platform/esp32s3/round_accounting.lf').read_text()+(f/'platform/esp32s3/capture_idle_prefix.lf').read_text()+(f/'platform/esp32s3/native_fixture_alarm.lf').read_text()));assert len(wanted)==33
symbols={}
for line in subprocess.check_output([xt+'nm','-S',str(elf)],text=True).splitlines():
 x=line.split()
 if len(x)==4 and x[3] in wanted:assert x[3] not in symbols;symbols[x[3]]=(int(x[0],16),int(x[1],16))
assert set(symbols)==wanted
text=m.read_text();lines=text.splitlines();sections={};fills={}
for i,line in enumerate(lines):
 z=re.match(r' \*fill\*\s+(0x[0-9a-f]+)\s+(0x[0-9a-f]+)',line)
 if z:
  a,n=map(lambda x:int(x,16),z.groups())
  if n and 0x40370000<=a<0x403e0000:assert (a+n) not in fills;fills[a+n]=(a,n)
 z=re.match(r' \.(text|literal)\.([^\s]+)\s*(.*)$',line)
 if not z or z[2] not in wanted:continue
 tail=z[3] or lines[i+1];v=re.search(r'(0x[0-9a-f]+)\s+(0x[0-9a-f]+)',tail)
 if not v:continue
 a,n=map(lambda x:int(x,16),v.groups())
 if not 0x40370000<=a<0x403e0000:continue
 key=(z[1],z[2]);assert key not in sections;sections[key]=(a,n)
assert len(sections)==65
assert {(kind,name) for kind in ('text','literal') for name in wanted if (kind,name) not in sections}=={('literal','context_task')}
# context_task has no literal input section; verify its complete nine-byte body.
a,n=symbols['context_task'];assert n==9
import os
assembly=subprocess.check_output([xt+'objdump','-d','--start-address='+hex(a),'--stop-address='+hex(a+n),str(elf)],env=dict(os.environ,XTENSA_GNU_CONFIG='/Users/andreapiccini/.espressif/tools/xtensa-esp-elf/esp-14.2.0_20260121/xtensa-esp-elf/lib/xtensa_esp32s3.so'),text=True)
assert 'l32r' not in assembly
used_fill=set();rows=[]
for (kind,name),(a,n) in sorted(sections.items()):
 if kind=='text':assert symbols[name]==(a,n),(name,symbols[name],(a,n))
 pad=0;cursor=a
 if n:
  while cursor in fills:
   start,size=fills[cursor];used_fill.add((start,size));pad+=size;cursor=start
  assert pad<=15,(name,pad)
 rows.append({'kind':kind,'name':name,'address':hex(a),'bytes':n,'preceding_padding_bytes':pad})
code=sum(v['bytes'] for v in rows if v['kind']=='text');literal=sum(v['bytes'] for v in rows if v['kind']=='literal');padding=sum(n for a,n in used_fill);total=code+literal+padding
original=json.loads((r/'r2-budget.json').read_text());assert code==original['code_bytes'] and literal==original['literal_bytes'];assert total<=8192,total
v={'passed':True,'scope':'Exact selected text/literal input sections plus all contiguous preceding map fill; text sizes/addresses matched ELF nm, no code/literal omitted; conservative bound FAIL retained separately','elf_sha256':hashlib.sha256(elf.read_bytes()).hexdigest(),'map_sha256':hashlib.sha256(m.read_bytes()).hexdigest(),'code_bytes':code,'literal_bytes':literal,'exact_padding_bytes':padding,'total_bytes':total,'cap':8192,'conservative_bound':original['upper_bound_bytes'],'sections':rows}
(r/'exact-budget.json').write_text(json.dumps(v,indent=2)+'\n');print({k:v[k] for k in ('passed','code_bytes','literal_bytes','exact_padding_bytes','total_bytes','cap')})
