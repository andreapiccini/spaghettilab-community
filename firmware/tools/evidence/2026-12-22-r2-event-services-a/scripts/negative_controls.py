import json,subprocess,shlex,hashlib,shutil
from pathlib import Path
r=Path(__file__).resolve().parent;w=r.parent;b=w/'v1-runtime-r2-2026-12-21/sanitized';f=w/'cpu-diagnostic-counters/firmware'
for target,module,name,required in [('io_access','middleware/io_access','io_access','test_all_resource_slots_retry_in_order_and_reload_discards_pending:FAIL'),('watchpoints','app/debug_control','watchpoints','test_last_remove_releases_stale_hits_before_new_watch_activation:FAIL')]:
 q=r/('negative-'+target);q.mkdir(exist_ok=False);source=f/module/(name+'.c');private=q/source.name
 if target=='io_access':
  text=source.read_text();line='    pending_bits[w]|=UINT32_C(1)<<(i%32u);pending_words|=(uint8_t)(1u<<w);';assert text.count(line)==1;text=text.replace(line,'    (void)i;(void)w; /* PRIVATE NEGATIVE: retry is never indexed. */');private.write_text(text)
 else:private.write_bytes(subprocess.check_output(['git','show','e892d47:firmware/'+module+'/'+name+'.c'],cwd=f))
 commands=subprocess.check_output(['ninja','-t','commands','test_'+target],cwd=b,text=True).splitlines();link=shlex.split(commands[-1])
 if link[:2]==[':', '&&']:link=link[2:]
 if link[-2:]==['&&',':']:link=link[:-2]
 args=shlex.split(next(x for x in commands if ' -c '+str(source) in x));obj=q/(name+'.c.o');args[args.index('-o')+1]=str(obj);args[args.index('-c')+1]=str(private)
 for flag in ['-MF','-MT']:
  if flag in args:i=args.index(flag);del args[i:i+2]
 args=[x for x in args if x!='-MD']+['-I'+str(source.parent)]
 p=subprocess.run(args,cwd=b,capture_output=True,text=True);(q/'compile.log').write_text(p.stdout+p.stderr);assert p.returncode==0,p.stderr
 libname=module.split('/')[-1];libs={x for x in link if x.endswith('/'+libname+'/lib'+libname+'.a')};assert len(libs)==1,libs;lib=libs.pop();archive=q/('lib'+libname+'.a');shutil.copy2(b/lib,archive);subprocess.run(['/usr/bin/ar','r',str(archive),str(obj)],check=True,capture_output=True);link=[str(archive) if x==lib else x for x in link];link[link.index('-o')+1]=str(q/'negative-test')
 p=subprocess.run(link,cwd=b,capture_output=True,text=True);(q/'link.log').write_text(p.stdout+p.stderr);assert p.returncode==0,p.stderr
 p=subprocess.run([str(q/'negative-test')],cwd=b,capture_output=True,text=True);(q/'result.log').write_text(p.stdout+p.stderr);assert p.returncode and required in p.stdout,p.stdout+p.stderr
 d={'completed':True,'scope':'Private host control only, never firmware','target':target,'control':'retry index omitted' if target=='io_access' else 'exact e892d47 Watchpoints implementation','expected_failure':required,'exit':p.returncode,'control_source_sha256':hashlib.sha256(private.read_bytes()).hexdigest()};(q/'result.json').write_text(json.dumps(d,indent=2)+'\n');print(d)
