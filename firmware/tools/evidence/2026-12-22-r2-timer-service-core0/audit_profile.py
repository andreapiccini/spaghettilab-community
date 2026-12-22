import json,subprocess,re,shlex,hashlib
from pathlib import Path
r=Path(__file__).resolve().parent;w=r.parent;b=r/'sdk-board';ref=w/'v1-r2-vport-comm-hint-2026-12-22/sdk-board';f=w/'cpu-diagnostic-counters/firmware';xt='/Users/andreapiccini/.espressif/tools/xtensa-esp-elf/esp-14.2.0_20260121/xtensa-esp-elf/bin/xtensa-esp32s3-elf-'
def flags(p):return set(x for row in json.loads((p/'compile_commands.json').read_text()) for x in re.findall(r'-DSBB_[A-Z0-9_]+(?:=[^ ]+)?',row['command']))
assert flags(ref)==flags(b);assert json.loads((r/'sdkconfig-diff.json').read_text())['completed']
commands=json.loads((b/'compile_commands.json').read_text());result={}
for module in ['app/interpreter','app/scheduler','middleware/row_manager','middleware/safety_supervisor']:
 name=module.split('/')[-1];src=f/module/(name+'.c');cmd=next(x for x in commands if x['file']==str(src));args=shlex.split(cmd['command']);actual=Path(cmd['directory'])/args[args.index('-o')+1];dest=r/('control-'+name);dest.mkdir(exist_ok=True);control=dest/src.name
 overlay=f/'tools/evidence/2026-12-22-r2-vport-comm-hint/source'/module/src.name
 control.write_bytes(overlay.read_bytes() if overlay.exists() else subprocess.check_output(['git','show','8b0ca2a:firmware/'+module+'/'+src.name],cwd=f))
 if name=='interpreter':(dest/'turn_loop.inc').write_bytes(subprocess.check_output(['git','show','8b0ca2a:firmware/'+module+'/turn_loop.inc'],cwd=f))
 obj=dest/(name+'.c.o');args[args.index('-o')+1]=str(obj);args[args.index('-c')+1]=str(control)
 for flag in ['-MF','-MT']:
  if flag in args:i=args.index(flag);del args[i:i+2]
 args=[x for x in args if x!='-MD']+['-I'+str(src.parent)];p=subprocess.run(args,cwd=cmd['directory'],capture_output=True,text=True);(r/('control-'+name+'-compile.log')).write_text(p.stdout+p.stderr);assert p.returncode==0,p.stderr
 def sections(o):return {x.split()[1] for x in subprocess.check_output([xt+'objdump','-h',str(o)],text=True).splitlines() if len(x.split())>=7 and x.split()[0].isdigit() and x.split()[1].startswith(('.text.','.literal.'))}
 sec=sections(obj);assert sec==sections(actual),name;same={}
 for i,k in enumerate(sorted(sec)):
  a=dest/('control-'+str(i)+'.private');z=dest/('actual-'+str(i)+'.private')
  for source,out in [(obj,a),(actual,z)]:subprocess.run([xt+'objcopy','--dump-section',k+'='+str(out),str(source)],check=True,capture_output=True)
  same[k]=a.read_bytes()==z.read_bytes();assert same[k],(name,k)
 result[module]={'sections_identical':len(same),'source_sha256':hashlib.sha256(control.read_bytes()).hexdigest()}
d={'completed':True,'scope':'Same actual project flags e10; Interpreter/Scheduler/RowManager/Safety code+literal sections match exact e10 source (8b0ca2a plus saved overlay); only3 SDK affinity config changes allowed','added_flags':[],'removed_flags':[],'application_code_sections':result,'sdk_diff_reference':'sdkconfig-diff.json'};(r/'profile-audit.json').write_text(json.dumps(d,indent=2)+'\n')
p=r/'comm-audit.json';v=json.loads(p.read_text());v.update(sdk_config_unchanged=False,sdk_config_exact_whitelist='sdkconfig-diff.json',scope=d['scope']);p.write_text(json.dumps(v,indent=2)+'\n');print(d)
