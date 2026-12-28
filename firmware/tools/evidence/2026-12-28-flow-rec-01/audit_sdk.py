import json,pathlib,subprocess,hashlib
from elftools.elf.elffile import ELFFile
r=pathlib.Path.cwd(); b=r/'firmware/build/sdk-flow-identity'; ref=r.parent/'timer-capture-prefix-r50-2026-12-28/sdk-board'
def sections(p):
 with p.open('rb') as f:
  e=ELFFile(f);return {s.name:s['sh_size'] for s in e.iter_sections()}
a=sections(ref/'backbone.elf');z=sections(b/'backbone.elf')
static_names=['.dram0.data','.dram0.bss','.noinit','.rtc.data','.rtc.bss']
d={'static_section_deltas':{k:z.get(k,0)-a.get(k,0) for k in static_names}}
d['static_delta']=sum(d['static_section_deltas'].values())
d['new_frames']={}
with (b/'backbone.elf').open('rb') as f:
 e=ELFFile(f); sym=e.get_section_by_name('.symtab')
 for x in sym.iter_symbols():
  if x.name in ['readIdentity','snapshotIdentity','programIdentityComplete','programIdentityMutating','programIdentityBindingLocked','programIdentityStatusLocked','programIdentityFinalizeLocked','advanceGenerationLocked']:
   s=e.get_section(x['st_shndx']);o=x['st_value']-s['sh_addr'];code=s.data()[o:o+3];w=int.from_bytes(code,'little');frame=None
   if w&0xfff==0x136:frame=(w>>12)*8
   d['new_frames'][x.name]={'bytes':x['st_size'],'stack_frame':frame,'section':s.name}
d['image_sha256']=hashlib.sha256((b/'backbone.bin').read_bytes()).hexdigest()
print(json.dumps(d,indent=2));(b/'identity-budget.json').write_text(json.dumps(d,indent=2)+'\n')
