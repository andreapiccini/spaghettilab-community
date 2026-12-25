from pathlib import Path
import runpy,json,traceback
r=Path(__file__).resolve().parent.parent;w=r.parent
assert json.loads((r/'hour-retry/result.json').read_text())['completed']
out=r/'supplemental/result.json';assert not out.exists();v={'completed':False,'scope':'Same firmware3b: ordinaryOTA after post-hourJTAG, three additional60s timer windows and ten additionalarmed WiFi associations. Existing first2timer and10armed results retained. No baselinecomparison or new code. Bench only afterward','steps':[]}
def save():out.write_text(json.dumps(v,indent=2)+'\n')
try:
 for name in ['supplemental-ota','timer-repeat-3','timer-repeat-4','timer-repeat-5','overlap-repeat']:
  row={'name':name,'completed':False};v['steps'].append(row);save();print({'supplemental_phase':name},flush=True)
  runpy.run_path(str(r/name/'screen_persistent.py'),init_globals={key:globals()[key] for key in ['EXISTING_CLIENT','EXISTING_PORT','KEEP_PORT_OPEN','PERSISTENT_BENCH'] if key in globals()})
  p=r/('candidate-install-4' if name=='supplemental-ota' else name)/'result.json';check=json.loads(p.read_text());assert check['completed'],name
  row['completed']=True
  if 'criterion_passed' in check:row['timing_criterion_passed']=check['criterion_passed'];row['timing']=check['timing']
  save()
 v['completed']=True;save()
 # Intentional watchdog bench remains last after same-image physical repetitions.
 runpy.run_path(str(w/'v1-bench-final-2026-12-25/run/screen_persistent.py'),init_globals={key:globals()[key] for key in ['EXISTING_CLIENT','EXISTING_PORT','KEEP_PORT_OPEN','PERSISTENT_BENCH'] if key in globals()})
except BaseException as e:v['error']=repr(e);v['traceback']=traceback.format_exc();raise
finally:save()
