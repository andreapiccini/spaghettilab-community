import json,sys,time,runpy
from pathlib import Path
r=Path(__file__).resolve().parent;sys.path.insert(0,str(r.parent));from bench_common import *
c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists();v={'completed':False,'scope':'Keep candidate only after passed hour/cleanup; otherwise ordinary recovery then normal OTA of unmodified reference568cf, no forced unlock or boot selection'}
try:
 proof=json.loads((r.parent/'hour/result.json').read_text());passed=proof.get('completed') and proof.get('cleanup_completed') and not proof.get('error') and proof.get('elapsed',0)>=3600
 metadata=json.loads((r.parent/'after-hour/result.json').read_text());v['after_hour_metadata']=metadata;passed=passed and metadata.get('completed') and metadata.get('retry_words',[1])[0]==0 and metadata.get('urgent_selftest')==1 and metadata.get('urgent_owner')==0
 if passed:
  safe(c);assert not c.radio_control('status')['enabled'];v['rollback_needed']=False;v['selected_image']='d2419a1002bbbb8fb447f9d68351572c85aa51a752497683fe3b7cc94305ba93';v['completed']=True
 else:
  v['rollback_needed']=True;c.radio_control('stop');s=c.status()
  if s['program_state']!=0:c.request('stop',timeout=12);c.request('delete',confirm=True,timeout=12);pump(c,.5)
  rows=c.read_rows();assert all(x['mode']==0 for x in rows),'Rows not free, rollback blocked'
  if any(x['state'] or x['last_error'] for x in rows):
   c.load(r.parent/'recover.sbp');c.request('start',timeout=12);pump(c,1);snap=c.read_variables(0);v['recovery_snapshot']=snap;assert snap['state']==5 and snap['locals'][0]==0 and not snap['error_code'];clear_program(c)
  safe(c);runpy.run_path(str(r/'install.py'),init_globals={'EXISTING_CLIENT':c,'EXISTING_PORT':EXISTING_PORT,'KEEP_PORT_OPEN':True});proof=json.loads((r/'install/result.json').read_text());assert proof['completed'] and proof['sdk_confirmation_observed'];v['selected_image']='568cf4f08e0b86a371bf10f624f1ef33b4d2548e732542bd96c63c7af9dfff05';v['completed']=True
except BaseException as e:v['error']=repr(e);raise
finally:out.write_text(json.dumps(v,indent=2)+'\n')
