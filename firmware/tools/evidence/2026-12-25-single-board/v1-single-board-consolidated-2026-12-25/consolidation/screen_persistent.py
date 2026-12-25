from pathlib import Path
import runpy,json,traceback
r=Path(__file__).resolve().parent.parent
assert json.loads((r/'timer/result.json').read_text())['completed']
assert json.loads((r.parent/'v1-row-bus-host-checks-2026-12-25/result.json').read_text())['completed']
out=r/'consolidation/result.json';assert not out.exists();v={'completed':False,'scope':'R19 selected RowHintON/BusQualityOFF, complete same-image physical functional consolidation; timing criteria reported independently, no widening','steps':[],'open_timing_criteria':([] if json.loads((r/'timer/result.json').read_text())['criterion_passed'] else ['timer']),'radio_association_case_completed':False}
def save():out.write_text(json.dumps(v,indent=2)+'\n')
try:
 # Keep radio availability failures visible, without preventing unrelated USB tests.
 try:
  runpy.run_path(str(r/'overlap/screen_persistent.py'),init_globals={key:globals()[key] for key in ['EXISTING_CLIENT','EXISTING_PORT','KEEP_PORT_OPEN','PERSISTENT_BENCH'] if key in globals()})
 except RuntimeError as error:
  v['association_error']=str(error)
  if str(error)!='wifi_state ERROR':raise
 test=json.loads((r/'overlap/result.json').read_text());assert test['cleanup_completed'] and not test['faults'];v['radio_association_case_completed']=test['completed'];save()
 for name in ['short','twenty','limits','trigger-level','ota-negative','vm','events-retry','debug-retry','settings','recorder','ip-retry','tcp-retry','timer-retry','radio-negative-retry','adc2-both','memory-stack-retry','restore-after-negative','tcp-protected','adc2-protected','timer-protected']:
  row={'name':name,'completed':False};v['steps'].append(row);save();print({'qualification_phase':name},flush=True)
  runpy.run_path(str(r/name/'screen_persistent.py'),init_globals={key:globals()[key] for key in ['EXISTING_CLIENT','EXISTING_PORT','KEEP_PORT_OPEN','PERSISTENT_BENCH'] if key in globals()})
  p=r/name/('controller-result.json' if name in ['ip-retry','memory-stack-retry'] else 'result.json')
  if name=='restore-after-negative':p=r/'candidate-install-2/result.json'
  check=json.loads(p.read_text());assert check['completed'],name
  if name in ['short','twenty']:assert all(x.get('completed') for x in check['cases'])
  assert all(check.get(k,True) is not False for k in ['functional_pass','observed_pass']),name
  if check.get('criterion_passed',True) is False:v['open_timing_criteria'].append(name)
  row['completed']=True;save()
 v['completed']=True
except BaseException as e:v['error']=repr(e);v['traceback']=traceback.format_exc();raise
finally:save()
