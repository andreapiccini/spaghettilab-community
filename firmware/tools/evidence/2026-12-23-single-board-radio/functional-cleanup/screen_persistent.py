import json,sys
from pathlib import Path
r=Path(__file__).resolve().parent;sys.path.insert(0,str(r.parent));from bench_common import *
c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists();v={'completed':False,'scope':'Terminate incomplete malformed package upload via ordinary LoadEnd validation, then Stop/Delete old test program; no reset'}
try:
 v['status_before']=c.status()
 try:c.request('load_end',timeout=10)
 except RuntimeError as e:
  assert '0x0903' in str(e) or '0x0906' in str(e);v['incomplete_rejected']=str(e)
 c.request('stop',timeout=12);c.request('delete',confirm=True,timeout=12);pump(c,.5);v['status_after']=safe(c);v['completed']=True;print('Incomplete test upload ended; idle restored',flush=True)
finally:out.write_text(json.dumps(v,indent=2)+'\n')
