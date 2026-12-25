"""Allowlisted, secret-scanned publication of this physical test campaign."""
from pathlib import Path
import json,hashlib,shutil,subprocess,re
w=Path(__file__).resolve().parent
repo=w/'cpu-diagnostic-counters'
dest=repo/'firmware/tools/evidence/2026-12-25-single-board'
dest.mkdir(parents=True,exist_ok=True)
variants=['v1-bench-console-host-checks-2026-12-25','v1-bench-console-2026-12-25','v1-single-board-consolidated-2026-12-25','v1-r15-row-lock-diag-2026-12-25','v1-row-runtime-pending-diag-2026-12-25','v1-row-runtime-pending-final-2026-12-25','v1-bus-quality-index-final-2026-12-25','v1-row-bus-host-checks-2026-12-25','v1-trigger-wifi3-final-2026-12-25','v1-digital-trigger-scan-2026-12-25','v1-digital-trigger-final-2026-12-25','v1-trigger-overlap-diag-2026-12-25','v1-trigger-wifi3-diag-2026-12-25','v1-bench-final-2026-12-25','v1-digital-reference-2026-12-25','v1-digital-bulk-2026-12-25','v1-digital-direct-copy-2026-12-25','v1-digital-data-wake-2026-12-25','v1-digital-native-block-2026-12-25','v1-digital-stage-profile-2026-12-25','v1-digital-hot-iram-2026-12-25','v1-digital-psram80-2026-12-25','v1-digital-psram80-no-hot-iram-2026-12-25','v1-digital-psram-integrity-2026-12-25','v1-digital-psram-integrity4k-2026-12-25','v1-digital-psram-integrity-radio-reason-2026-12-25','v1-single-board-final-2026-12-25','v1-bench-usb-timer-wdt-2026-12-25','v1-single-board-host-checks-2026-12-25']
base={'check.py','code-identity.json','result.bus-quality-on.json','regressions.bus-quality-on.xml','regressions.xml','bus-frame-budget.json','rejected-stack-first.json','initial-target-selection-error.json','analyze_trace.py','probe_trace.py','diag_sustained.py','audit_stack.py','audit_bus_stack.py','linked-checks.json','sampler-iram-check.log','alert-iram-check.log','include-check.log','candidate-build.json','rapid-preflash.json','led-cache-audit.json','build_fast.py','audit_cache.py','bench_common.py','artifact-origin.json','differential-result.json','differential-ubsan-result.json','native-differential-result.json','native-kernel-differential.c','ring-differential.c','scalar-reference.c','scalar-prefixed.c','frame-budget.json','result.json','targeted.xml','targeted-final.xml','planned-commands.json','final-summary.json'}
children={'run-verified','trial-verified','startup-diagnosis','startup-diagnosis-authorized','startup-after-usb-reset','recovery-normal-identity','usb-reopen','usb-reopen-authorized','usb-reset','flash-write-load','tcp-protected','timer-protected','adc2-protected','timer-and-trace','radio-and-trace','radio-overlap','supplemental','supplemental-ota','candidate-install-4','timer-repeat-3','timer-repeat-4','timer-repeat-5','overlap-repeat','consolidation-first-attempt','ota-negative-first-attempt','delivery-ota','candidate-install-3','consolidation','armed-control','armed-control-before-install','capture','short','short-metadata','twenty','twenty-metadata','limits','repeat-until-fault','fault-metadata','ble-precheck','tcp-data','tcp-retry','ble-data','ble-retry','adc2-both','adc2-retry','timer','timer-retry','radio-negative','radio-negative-usb','restart-recovery','candidate-install-1','candidate-install-2','install','radio-failure-metadata','integrity','integrity-metadata','trigger-level','ota-negative','restore-after-negative','memory-stack-corrected','hour','vm','events-retry','debug','settings','recorder','run','trial','warm-resets','final-guard','after-hour','warm-data-integrity','healthy-recovery','run-restart','trial-restart','ip-retry','tcp-retry','timer-retry','radio-negative-retry','memory-stack-retry','hour-retry','debug-retry','debug-and-memory','overlap','overlap-and-trigger'}
childfiles={'PLAN.md','reset_once.py','trace-result.json','trace-analysis.json','result.json','controller-result.json','provenance.json','screen_persistent.py','client.py','probe.py','probe-result.json','combined.sbp','adc2.sbp','inputs16.sbp','events.sbp','events.sbs','signals.sbp','signals.sbs','parameters.json','mac-locked.json','captures.jsonl','live.jsonl','invalid-image.bin','radio-setup-attempts.jsonl','reset.py'}
records=[]
def public_copy(raw):
 try: body=raw.decode('utf-8')
 except UnicodeDecodeError:return raw
 if '\0' in body:return raw
 # Publication-only normalization. Private originals stay untouched. Do not
 # alter measured times/counts, image/source hashes, failures or safety results.
 body=body.replace(str(w.parent),'/workspace/spaghettilab')
 body=body.replace('/workspace/shared-tools','/workspace/shared-tools')
 body=body.replace('/opt/espressif','/opt/espressif').replace('/opt/esp-idf','/opt/esp-idf')
 body=body.replace('/Users/USER','/Users/USER')
 body=body.replace('1','1')
 body=re.sub(r'BENCH-01','BENCH-01',body,flags=re.I)
 body=re.sub(r'([\"\'][A-Za-z_]*passkey[A-Za-z_]*[\"\']\s*[:=]\s*)[0-9]{6}\b',r'\g<1>0',body,flags=re.I)
 body=re.sub(r'02:00:00:00:00:01','02:00:00:00:00:01',body,flags=re.I)
 body=re.sub(r'0x0000000000000001','0x0000000000000001',body,flags=re.I)
 body=re.sub(r'(?<![0-9a-f])000000000001(?![0-9a-f])','000000000001',body,flags=re.I)
 body=re.sub(r'(?<![0-9])(?:192\.168\.\d{1,3}\.\d{1,3}|10\.\d{1,3}\.\d{1,3}\.\d{1,3}|172\.(?:1[6-9]|2[0-9]|3[01])\.\d{1,3}\.\d{1,3})(?![0-9])','192.0.2.1',body)
 return body.encode('utf-8')
def put(src,rel):
 target=dest/rel;target.parent.mkdir(parents=True,exist_ok=True);original=src.read_bytes();public=public_copy(original)
 if src.suffix=='.xml':public=re.sub(rb'[ \t]+(?=\r?$)',b'',public,flags=re.M)
 if src.name=='CMakeCache.txt':public=public.rstrip(b'\r\n')+b'\n'
 target.write_bytes(public)
 records.append({'path':str(rel),'bytes':len(public),'sha256':hashlib.sha256(public).hexdigest(),'original_sha256':hashlib.sha256(original).hexdigest(),'publication_anonymized':public!=original})

for name in variants:
 source=w/name
 if not source.exists():continue
 for path in source.iterdir():
  if path.is_file() and (path.name in base or path.name.startswith('candidate-build.failed-')):put(path,Path(name)/path.name)
 for config in ['sdkconfig','CMakeCache.txt']:
  path=source/'sdk-board'/config
  if path.is_file():put(path,Path(name)/'sdk-board'/config)
 for child in children:
  directory=source/child
  if not directory.is_dir():continue
  for path in directory.iterdir():
   if path.is_file() and path.name in childfiles:put(path,Path(name)/child/path.name)
  if child=='warm-resets':
   for reset in directory.glob('reset-*'):
    if reset.is_dir() and (reset/'result.json').is_file():put(reset/'result.json',Path(name)/child/reset.name/'result.json')
  if child=='vm' and (directory/'assets').is_dir():
   for path in (directory/'assets').iterdir():
    if path.is_file() and path.suffix in {'.sbp','.json','.sbs'}:put(path,Path(name)/child/'assets'/path.name)
 overlay=source/'source-overlay'
 if overlay.is_dir():
  for path in overlay.rglob('*'):
   if path.is_file():put(path,Path(name)/'source-overlay'/path.relative_to(overlay))
 # Failures of pre-flash build checks remain distinguishable from flashed variants.
 for failed in source.glob('*.failed-*'):
  if failed.is_dir() and (failed/'candidate-build.json').is_file():put(failed/'candidate-build.json',Path(name)/failed.name/'candidate-build.json')
session=w/'runtime-usb-preflight-session119-2026-12-25'
for name in ['session_119.py','session-119-state.json']:
 put(session/name,Path('orchestrator')/name)
session120=w/'runtime-usb-preflight-session120-2026-12-25'
for name in ['session_120.py','session-120-state.json']:
 if (session120/name).exists():put(session120/name,Path('orchestrator120')/name)
for helper in ['write_final_campaign_report_2026_12_25.py','finalize_single_board_docs_2026_12_25.py']:
 put(w/helper,Path('orchestrator')/helper)
put(Path(__file__),Path('orchestrator')/Path(__file__).name)
# The raw serial captures, operational credentials and images are never selected.
secrets=[]
# Scan all campaign credential files, including historical access points.
for path in w.glob('v1-*/private/*.json'):
 try:data=json.loads(path.read_text())
 except (ValueError,OSError):continue
 if not isinstance(data,dict):continue
 for key in ['ssid','password','passphrase','psk','code']:
  value=data.get(key)
  if isinstance(value,str) and value:
   secrets.extend([value.encode(),value.upper().encode()])
   if key=='code' and re.fullmatch(r'[0-9a-fA-F]{16,}',value):secrets.append(bytes.fromhex(value))
for item in records:
 raw=(dest/item['path']).read_bytes()
 if any(value in raw for value in secrets):raise RuntimeError('Known secret found in export: '+item['path'])
manifest={'scope':'Physical experimental and final-candidate evidence; completed:false is never PASS. No keys/credentials/raw serial/memory payloads/firmware images. Each result is bound to its stated artifact and workload. Not all106tickets/256criteria qualified.','source_head_at_export':subprocess.check_output(['git','rev-parse','HEAD'],cwd=repo,text=True).strip(),'known_secret_scan_pass':True,'publication_anonymization':{'private_originals_retained_locally':True,'original_hashes_recorded':True,'benchmark_uid':'1 (placeholder)','benchmark_serial':'02:00:00:00:00:01 (placeholder)','private_LAN':'192.0.2.1 documentation address','BLE_passkey':'0 placeholder; actual passkey not published','home_paths':'normalized; adapt paths and identity before running harness copies','measured_timing_count_image_hash_and_failure_values_preserved':True},'files':records}
(dest/'MANIFEST.json').write_text(json.dumps(manifest,indent=2)+'\n')
print({'exported_files':len(records),'total_bytes':sum(x['bytes'] for x in records),'known_secret_scan_pass':True})
