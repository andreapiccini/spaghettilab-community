import json,subprocess,shlex,hashlib,shutil
from pathlib import Path
r=Path(__file__).resolve().parent;w=r.parent;b=w/'v1-runtime-r2-2026-12-21/sanitized';f=w/'cpu-diagnostic-counters/firmware';q=r/'negative-old-policy';q.mkdir(exist_ok=False)
commands=subprocess.check_output(['ninja','-t','commands','test_scheduler'],cwd=b,text=True).splitlines();link=shlex.split(commands[-1]);manifest={}
if link[:2]==[':', '&&']:link=link[2:]
if link[-2:]==['&&',':']:link=link[:-2]
for module in ['scheduler']:
 src=f/f'app/{module}/{module}.c';dest=q/module;dest.mkdir();old=dest/src.name;text=src.read_text();line='#if defined(SBB_EXPERIMENT_R2_FIRST_RESUME_DISPATCH) && SBB_EXPERIMENT_R2_FIRST_RESUME_DISPATCH';assert text.count(line)==1;old.write_text(text.replace(line,'#if 0 /* private negative: old resume order */'));args=shlex.split(next(x for x in commands if ' -c '+str(src) in x));obj=dest/(module+'.c.o');args[args.index('-o')+1]=str(obj);args[args.index('-c')+1]=str(old)
 for flag in ['-MF','-MT']:
  if flag in args:i=args.index(flag);del args[i:i+2]
 args=[x for x in args if x!='-MD']+['-I'+str(src.parent)]
 p=subprocess.run(args,cwd=b,capture_output=True,text=True);(dest/'compile.log').write_text(p.stdout+p.stderr);assert p.returncode==0,p.stderr
 names={x for x in link if x.endswith('/'+module+'/lib'+module+'.a')};assert len(names)==1,names;lib=names.pop();private=dest/('lib'+module+'.a');shutil.copy2(b/lib,private);subprocess.run(['/usr/bin/ar','r',str(private),str(obj)],check=True,capture_output=True);link=[str(private) if x==lib else x for x in link];manifest[module]=hashlib.sha256(old.read_bytes()).hexdigest()
link[link.index('-o')+1]=str(q/'negative-test');p=subprocess.run(link,cwd=b,capture_output=True,text=True);(q/'link.log').write_text(p.stdout+p.stderr);assert p.returncode==0,p.stderr
p=subprocess.run([str(q/'negative-test')],cwd=b,capture_output=True,text=True);(q/'result.log').write_text(p.stdout+p.stderr)
required=['test_first_step_precedes_peer_publication_and_keeps_ordinary_progress:FAIL']
assert p.returncode and all(x in p.stdout for x in required),p.stdout+p.stderr
v={'completed':True,'scope':'Private Q8 host oracle: disable first-resume policy in Scheduler only; all other source/flags unchanged, never firmware','expected_failures_observed':required,'exit':p.returncode,'control':'first-resume branch disabled','source_sha256':manifest};(q/'result.json').write_text(json.dumps(v,indent=2)+'\n');print(v)
