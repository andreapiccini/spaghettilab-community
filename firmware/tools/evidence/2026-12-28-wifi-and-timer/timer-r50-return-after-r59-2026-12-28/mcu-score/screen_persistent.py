import json,sys,runpy,hashlib,time
from pathlib import Path
r=Path(__file__).resolve().parent;w=r.parent.parent;c=EXISTING_CLIENT;fixture=w/'timer-phase-mcu-score-2026-12-27'
sys.path.insert(0,str(w/'v1-sb20-quiet-guard-2026-12-25'));from bench_common import start_both,pump
proof=json.loads((r.parent/'candidate-install/result.json').read_text());assert proof['completed'] and proof['sdk_confirmation_observed'] and proof['image_sha256']==json.loads((r.parent/'candidate-build.json').read_text())['image']['sha256']
asset=json.loads((fixture/'asset-manifest.json').read_text());v={'scope':'Exact R50 return after rejected R59 diagnostic, R50 unchanged endpoint, same60s includingstartup, diagnostic not normal performance','image_sha256':proof['image_sha256'],'asset':asset};(r/'provenance.json').write_text(json.dumps(v,indent=2)+'\n')
assert json.loads((w/'readability-sdk-final-2026-12-27/screen/result.json').read_text())['completed']
assert json.loads((r.parent/'candidate-install/result.json').read_text())['sdk_confirmation_observed']
oldNotify = c.notify
oldRequest = c.request
started = None
cpuSamples = []

def observe(message):
 oldNotify(message)
 if started is None or not 3 <= time.monotonic() - started <= 59:
  return
 kind = message.WhichOneof('body')
 values = []
 if kind == 'values':
  values = message.values.items
 elif kind == 'event':
  values = [message.event]
 for value in values:
  if value.network == 11 and value.WhichOneof('data') == 'real_value':
   cpuSamples.append({'host_elapsed_s': time.monotonic() - started, 'device_time_us': value.time_us, 'aggregate_load_percent': value.real_value, 'quality': value.quality})

def request(body, *args, **kwargs):
 global started
 reply = oldRequest(body, *args, **kwargs)
 if body == 'start':
  started = time.monotonic()
  oldRequest('subscribe', network=11, max_rate_hz=1, threshold=float('nan'))
 return reply

logPath = Path(SESSION_LOG_PATH)
(r/'raw-log-offset.json').write_text(json.dumps({'offset':logPath.stat().st_size if logPath.exists() else 0},indent=2)+'\n')
try:
 state = {}
 start_both(c, state)
 (r/'radio-setup.json').write_text(json.dumps(state, indent=2)+'\n')
 c.notify = observe
 c.request = request
 m = runpy.run_path(str(fixture/'runner_histogram.py'))
 m['run'](c, fixture/'phase_score.sbp', r/'result.json', expected_uid='30962499065124', expected_package_sha256=asset['package_sha256'])
finally:
 try:
  c.request('subscribe', network=11, unsubscribe=True)
 finally:
  c.notify = oldNotify
  c.request = oldRequest
  c.radio_control('stop')
  pump(c, .5)
  report = {'scope': 'Existing CPU_LOAD topic1Hz, aggregate busy percentage averaged across both cores, samples3..59s after Start; not per-core or task cost', 'samples': cpuSamples}
  if cpuSamples:
   data = [v['aggregate_load_percent'] for v in cpuSamples]
   report['mean_percent'] = sum(data)/len(data)
   report['min_percent'] = min(data)
   report['max_percent'] = max(data)
  (r/'cpu-load.json').write_text(json.dumps(report, indent=2)+'\n')

