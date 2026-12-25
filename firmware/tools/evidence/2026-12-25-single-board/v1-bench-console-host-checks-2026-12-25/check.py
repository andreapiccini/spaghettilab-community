import subprocess,pathlib,json,time
r=pathlib.Path(__file__).resolve().parent;w=r.parent;b=w/'v1-row-bus-host-checks-2026-12-25/build';v={'completed':False,'scope':'Existing actual bench console parser/table regression after unbuffered diagnostic stdio; no MCU timing claim','steps':[]}
try:
 for name,args in [('build',['cmake','--build',str(b),'--target','test_bench_console','-j4']),('test',['ctest','--test-dir',str(b),'-R','^bench_console$','--no-tests=error','--output-on-failure','--timeout','30','--output-junit',str(r/'regressions.xml')])]:
  t=time.monotonic()
  with (r/(name+'.log')).open('w') as stream:p=subprocess.run(args,stdout=stream,stderr=subprocess.STDOUT)
  v['steps'].append({'step':name,'args':args,'exit':p.returncode,'seconds':time.monotonic()-t});assert p.returncode==0,name
 v['completed']=True
except BaseException as e:v['error']=repr(e)
finally:(r/'result.json').write_text(json.dumps(v,indent=2)+'\n');print(v)
