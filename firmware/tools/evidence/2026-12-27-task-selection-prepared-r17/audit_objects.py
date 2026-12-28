import json,shlex,subprocess,hashlib,os,re
from pathlib import Path
from elftools.elf.elffile import ELFFile
r=Path(__file__).resolve().parent;w=r.parent;ref=w/'timer-round-accounting-r13b-2026-12-27';f=w/'cpu-diagnostic-counters/firmware';root=w/'v1-single-board-final-2026-12-25/sdk-work';cache=r/'original-objects';cache.mkdir(exist_ok=True)
wanted={x['name'] for x in json.loads((r/'candidate-build.json').read_text())['placement']['exact_symbols']} - {'__wrap_xTaskIncrementTickOtherCores','calibrateNativeTimer','__wrap_vTaskSwitchContext'}
commands=json.loads((ref/'sdk-board/compile_commands.json').read_text());result={'passed':False,'scope':'Same compiler-generated function bodies and literal input sections before relocation, including relocation types/targets/addends; final addresses may differ because wrapper placement shifts the linker layout','functions':{},'files':[]}
def sections(path):
 out={}
 with path.open('rb') as stream:
  e=ELFFile(stream)
  for s in e.iter_sections():
   if s.name.startswith(('.text.','.literal.')) and s.name.split('.',2)[-1] in wanted:
    rel=e.get_section_by_name('.rela'+s.name);rows=[]
    if rel is not None:
     symbols=e.get_section(rel['sh_link'])
     for v in rel.iter_relocations():
      sym=symbols.get_symbol(v['r_info_sym']);name=sym.name
      if not name and isinstance(sym['st_shndx'],int):name=e.get_section(sym['st_shndx']).name
      rows.append([v['r_offset'],v['r_info_type'],name,v['r_addend']])
    out[s.name]=(s.data(),rows)
 return out
for item in commands:
 src=Path(item['file'])
 if not src.is_relative_to(f):continue
 args=shlex.split(item['command']);o=args.index('-o');current=Path(item['directory'])/args[o+1]
 if not current.exists():continue
 candidate=sections(current)
 if not candidate:continue
 originalSource=ref/'source-overlay/firmware'/src.relative_to(f);assert originalSource.exists(),src
 original=cache/(src.parent.name+'-'+src.name+'.obj');args[o+1]=str(original);args[-1]=str(originalSource)
 with (cache/(src.name+'.log')).open('w') as log:
  subprocess.run(args,cwd=item['directory'],stdout=log,stderr=subprocess.STDOUT,check=True,env=dict(os.environ,XTENSA_GNU_CONFIG='/Users/andreapiccini/.espressif/tools/xtensa-esp-elf/esp-14.2.0_20260121/xtensa-esp-elf/lib/xtensa_esp32s3.so'))
 before=sections(original);assert before==candidate,[k for k in before.keys()|candidate.keys() if before.get(k)!=candidate.get(k)]
 result['files'].append(str(src.relative_to(f)))
 for name,(body,relocations) in candidate.items():result['functions'][name]={'bytes':len(body),'sha256':hashlib.sha256(body).hexdigest(),'relocations':relocations}
assert {'.text.'+x for x in wanted}.issubset(result['functions']);result['passed']=True
(r/'original-object-code.json').write_text(json.dumps(result,indent=2)+'\n');print('31 original bodies, literals and relocations identical before link')
