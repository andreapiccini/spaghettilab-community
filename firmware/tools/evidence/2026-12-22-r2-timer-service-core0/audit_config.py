import re,json,hashlib
from pathlib import Path
r=Path(__file__).resolve().parent;w=r.parent
before=(r/'sdkconfig-before').read_text();p=r/'sdk-board/sdkconfig';after=p.read_text()
def values(s):
 d={}
 for x in s.splitlines():
  m=re.fullmatch(r'(CONFIG_\w+)=(.*)',x)
  if m:d[m[1]]=m[2]
  else:
   m=re.fullmatch(r'# (CONFIG_\w+) is not set',x)
   if m:d[m[1]]=None
 return d
a,z=values(before),values(after);diff={k:{'before':a.get(k),'after':z.get(k)} for k in set(a)|set(z) if a.get(k)!=z.get(k)}
expected={'CONFIG_FREERTOS_TIMER_TASK_AFFINITY_CPU0':{'before':None,'after':'y'},'CONFIG_FREERTOS_TIMER_TASK_NO_AFFINITY':{'before':'y','after':None},'CONFIG_FREERTOS_TIMER_SERVICE_TASK_CORE_AFFINITY':{'before':'0x7FFFFFFF','after':'0x0'}}
d={'completed':False,'scope':'Exact standard SDK TimerSvc pin only; every other config key must match e10','diff':diff,'keys_before':len(a),'keys_after':len(z),'before_sha256':hashlib.sha256(before.encode()).hexdigest(),'after_sha256':hashlib.sha256(after.encode()).hexdigest()};assert diff==expected and set(a)==set(z),diff;d['completed']=True;(r/'sdkconfig-diff.json').write_text(json.dumps(d,indent=2)+'\n');print(d)
