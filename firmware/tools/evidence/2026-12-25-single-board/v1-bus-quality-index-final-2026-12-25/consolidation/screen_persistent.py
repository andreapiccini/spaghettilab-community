from pathlib import Path
import runpy,json,time,traceback
r=Path(__file__).resolve().parent.parent
proof=json.loads((r/'overlap/result.json').read_text());assert proof['completed'] and proof['cleanup_completed'] and len(proof['cycles'])==10
out=r/'consolidation/result.json';assert not out.exists();v={'resumed_from':'consolidation-first-attempt/result.json','completed':False,'scope':'Same exact R15 firmware, targeted physical consolidation after10 armed WiFi associations','steps':json.loads((r/'consolidation-first-attempt/result.json').read_text())['steps'][:-1]}
def save():out.write_text(json.dumps(v,indent=2)+'\n')
try:
 for name in ['ota-negative','vm','events-retry','debug-retry','settings','recorder','ip-retry','tcp-retry','timer-retry','radio-negative-retry','adc2-both','memory-stack-retry','restore-after-negative','tcp-protected','adc2-protected','timer-protected']:
  row={'name':name,'completed':False};v['steps'].append(row);save();print({'qualification_phase':name},flush=True)
  runpy.run_path(str(r/name/'screen_persistent.py'),init_globals={key:globals()[key] for key in ['EXISTING_CLIENT','EXISTING_PORT','KEEP_PORT_OPEN','PERSISTENT_BENCH'] if key in globals()})
  p=r/name/('controller-result.json' if name in ['ip-retry','memory-stack-retry'] else 'result.json')
  if name=='restore-after-negative':p=r/'candidate-install-2/result.json'
  check=json.loads(p.read_text());assert check['completed'],name
  if name in ['short','twenty']:assert all(x.get('completed') for x in check['cases'])
  assert all(check.get(k,True) is not False for k in ['functional_pass','observed_pass']),name
  row['completed']=True;save()
 v['completed']=True
except BaseException as e:v['error']=repr(e);v['traceback']=traceback.format_exc();raise
finally:save()
