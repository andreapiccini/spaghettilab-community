from pathlib import Path
import runpy,json,traceback
r=Path(__file__).resolve().parent.parent;w=r.parent
assert json.loads((r/'hour-retry/result.json').read_text())['completed']
out=r/'supplemental/result.json';assert not out.exists();v={'completed':False,'scope':'Same selectedR19: ordinaryOTA after post-hourJTAG, two additional60s timer windows and ten additionalarmed WiFi associations. Existing first3timer windows and firstarmed association outcomes retained. No baselinecomparison or new code. Bench only afterward','steps':[]}
def save():out.write_text(json.dumps(v,indent=2)+'\n')
try:
 for name in ['supplemental-ota','timer-repeat-4','timer-repeat-5','overlap-repeat','flash-write-load']:
  row={'name':name,'completed':False};v['steps'].append(row);save();print({'supplemental_phase':name},flush=True)
  try:
   runpy.run_path(str(r/name/'screen_persistent.py'),init_globals={key:globals()[key] for key in ['EXISTING_CLIENT','EXISTING_PORT','KEEP_PORT_OPEN','PERSISTENT_BENCH'] if key in globals()})
  except RuntimeError as error:
   if name not in ('overlap-repeat','flash-write-load') or str(error)!='wifi_state ERROR':raise
   row['association_error']=str(error)
  p=r/('candidate-install-4' if name=='supplemental-ota' else name)/'result.json';check=json.loads(p.read_text());assert check['completed'] or (name in ('overlap-repeat','flash-write-load') and check.get('cleanup_completed') and not check.get('faults') and row.get('association_error')=='wifi_state ERROR'),name
  row['scenario_passed']=check['completed']
  row['completed']=True
  if 'criterion_passed' in check:row['timing_criterion_passed']=check['criterion_passed'];row['timing']=check['timing']
  save()
 v['completed']=True;save()
 # Intentional watchdog bench remains last after same-image physical repetitions.
 runpy.run_path(str(w/'v1-bench-final-2026-12-25/run/screen_persistent.py'),init_globals={key:globals()[key] for key in ['EXISTING_CLIENT','EXISTING_PORT','KEEP_PORT_OPEN','PERSISTENT_BENCH'] if key in globals()})
except BaseException as e:v['error']=repr(e);v['traceback']=traceback.format_exc();raise
finally:save()
