import json,subprocess,re,shlex,hashlib
from pathlib import Path
r=Path(__file__).resolve().parent;w=r.parent;b=r/'sdk-board';ref=w/'v1-r2-vport-comm-hint-2026-12-22/sdk-board';f=w/'cpu-diagnostic-counters/firmware';xt='/Users/andreapiccini/.espressif/tools/xtensa-esp-elf/esp-14.2.0_20260121/xtensa-esp-elf/bin/xtensa-esp32s3-elf-'
def flags(p):return set(x for row in json.loads((p/'compile_commands.json').read_text()) for x in re.findall(r'-DSBB_[A-Z0-9_]+(?:=[^ ]+)?',row['command']))
base,candidate=flags(ref),flags(b);assert candidate-base=={'-DSBB_RUNTIME_FRAGMENT_INSTRUCTIONS=8'} and base-candidate=={'-DSBB_RUNTIME_FRAGMENT_INSTRUCTIONS=16'},(candidate-base,base-candidate)
assert (b/'sdkconfig').read_bytes()==(ref/'sdkconfig').read_bytes()
commands=json.loads((b/'compile_commands.json').read_text());frames={}
for module,name in [('app/scheduler','scheduler'),('app/interpreter','interpreter')]:
 src=f/module/(name+'.c');cmd=next(x for x in commands if x['file']==str(src));args=shlex.split(cmd['command']);stacks={}
 for label in ['control','candidate']:
  source=src
  if label=='control':source=r/('control-'+name+'.c');source.write_bytes(subprocess.check_output(['git','show','e892d47:firmware/'+module+'/'+name+'.c'],cwd=f))
  a=args[:];obj=r/(label+'-'+name+'.o');a[a.index('-o')+1]=str(obj);a[a.index('-c')+1]=str(source)
  for flag in ['-MF','-MT']:
   if flag in a:i=a.index(flag);del a[i:i+2]
  a=[x for x in a if x!='-MD']+['-I'+str(src.parent),'-fstack-usage'];p=subprocess.run(a,cwd=cmd['directory'],capture_output=True,text=True);(r/(label+'-'+name+'-compile.log')).write_text(p.stdout+p.stderr);assert p.returncode==0,p.stderr
  stacks[label]={x.split('\t')[0].rsplit(':',1)[1]:int(x.split('\t')[1]) for x in obj.with_suffix('.su').read_text().splitlines()}
 growth={k:v-stacks['control'][k] for k,v in stacks['candidate'].items() if k in stacks['control']};new={k:v for k,v in stacks['candidate'].items() if k not in stacks['control']};assert all(x<=32 for x in growth.values()) and all(x<=256 for x in new.values()),(name,growth,new)
 frames[name]={'control':stacks['control'],'candidate':stacks['candidate'],'growth':growth,'new':new}
symbols={}
d={'completed':True,'scope':'Same e10 except Q8 instead Q16; no SDK config change; Scheduler/Interpreter frames audited vs exact e892d47','elf_sha256':hashlib.sha256((b/'backbone.elf').read_bytes()).hexdigest(),'added_flags':sorted(candidate-base),'removed_flags':sorted(base-candidate),'symbols':symbols,'frames':frames,'sdk_config_identical':True};(r/'profile-audit.json').write_text(json.dumps(d,indent=2)+'\n');print({k:v for k,v in d.items() if k!='frames'})
