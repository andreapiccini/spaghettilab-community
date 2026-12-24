import json,runpy,traceback
from pathlib import Path
r=Path(__file__).resolve().parent;out=r/'result.json';assert not out.exists();v={'completed':False,'scope':'Same-image physical VM17/events15/debug11/settings17 regression, stop at first failed case; radioOFF, rowsisolated','actions':[]}
def save():out.write_text(json.dumps(v,indent=2)+'\n')
try:
 assert json.loads((r.parent/'both-ten/result.json').read_text())['cleanup_completed']
 for name in ['vm','events','debug','settings']:
  row={'name':name,'completed':False};v['actions'].append(row);save()
  runpy.run_path(str(r.parent/name/'screen_persistent.py'),init_globals={'EXISTING_CLIENT':EXISTING_CLIENT,'EXISTING_PORT':EXISTING_PORT,'KEEP_PORT_OPEN':True})
  proof=json.loads((r.parent/name/'result.json').read_text());assert proof['completed'] and proof['cleanup_completed'] and not proof.get('error');row['completed']=True;row['cases']=len(proof.get('cases',[]));save()
 v['completed']=True
except BaseException as e:v['error']=repr(e);v['traceback']=traceback.format_exc();raise
finally:save()
