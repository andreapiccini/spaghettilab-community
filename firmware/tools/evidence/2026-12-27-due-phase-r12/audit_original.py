import json, hashlib
from pathlib import Path
from elftools.elf.elffile import ELFFile
r=Path(__file__).resolve().parent
ref=r.parent/'timer-bus-empty-wake-r9-2026-12-27'
wanted=[x['name'] for x in json.loads((r/'candidate-build.json').read_text())['placement']['exact_symbols']]
def bodies(path):
 with path.open('rb') as stream:
  elf=ELFFile(stream); symbols=elf.get_section_by_name('.symtab'); out={}
  for s in symbols.iter_symbols():
   if s.name in wanted:
    sec=elf.get_section(s['st_shndx']); offset=s['st_value']-sec['sh_addr'];out[s.name]=sec.data()[offset:offset+s['st_size']]
  return out
before=bodies(ref/'sdk-board/backbone.elf');after=bodies(r/'sdk-board/backbone.elf')
assert set(before)==set(after)==set(wanted)
assert before==after,[x for x in wanted if before[x]!=after[x]]
out={'passed':True,'scope':'All 30 selected original critical machine-code bodies identical to R9; literal relocations separately handled by ELF placement audit','sha256':{k:hashlib.sha256(v).hexdigest() for k,v in after.items()}}
(r/'original-critical-code.json').write_text(json.dumps(out,indent=2)+'\n')
print('30 original critical bodies identical')
