import json,hashlib,shutil,time
from pathlib import Path
root=Path(__file__).resolve().parent;w=root.parent;dest=w/'cpu-diagnostic-counters/firmware/tools/evidence/2026-12-24-wifi-system-precedence';dest.mkdir(parents=True,exist_ok=True)
variants=['v1-radio-freshness-2026-12-24','v1-radio-wpa-observer-2026-12-24','v1-radio-stage-observer-2026-12-24','v1-wifi-system-precedence-2026-12-24','v1-wifi-system-precedence-r2-2026-12-24','v1-wifi-system-precedence-final-2026-12-24']
# Deliberate allowlist: no private files, binary recordings, credentials, SDKimages or LANmetadata.
base={'candidate-build.json','rapid-preflash.json','led-cache-audit.json','build_fast.py','audit_cache.py','bench_common.py','artifact-origin.json'}
children={'short','trace-short','trace-readonly','ble-only','ble-metadata','wifi-only','wifi-metadata','candidate-install-1','both-short','both-metadata','both-ten','ten-metadata','overlap','overlap-metadata','digital-controls','tcp-data','tcp-current-ip','ble-data','ble-current-ip','timer','timer-usb','radio-negative','radio-negative-usb','memory-stack','memory-stack-corrected','memory-stack-usb','functional-chain','vm','events','debug','settings','adc2-both','hour','after-hour','final-guard'}
records=[]
def put(src,rel):
 target=dest/rel;target.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(src,target);records.append({'path':str(rel),'bytes':target.stat().st_size,'sha256':hashlib.sha256(target.read_bytes()).hexdigest()})
for name in variants:
 source=w/name
 if not source.exists():continue
 for path in source.iterdir():
  if path.is_file() and path.name in base:put(path,Path(name)/path.name)
 for config in ['sdkconfig','CMakeCache.txt']:
  path=source/'sdk-board'/config
  if path.is_file():put(path,Path(name)/'sdk-board'/config)
 for child in children:
  directory=source/child
  if not directory.is_dir():continue
  for path in directory.iterdir():
   if not path.is_file() or path.name.startswith('private'):continue
   if path.name in {'result.json','controller-result.json','provenance.json','screen_persistent.py','client.py','probe.py','combined.sbp','adc2.sbp','events.sbp','events.sbs'}:put(path,Path(name)/child/path.name)
  if child=='vm' and (directory/'assets').is_dir():
   for path in (directory/'assets').iterdir():
    if path.is_file() and path.suffix in {'.sbp','.json','.sbs'}:put(path,Path(name)/child/'assets'/path.name)
 overlay=source/'source-overlay'
 if overlay.is_dir():
  for path in overlay.rglob('*'):
   if path.is_file():put(path,Path(name)/'source-overlay'/path.relative_to(overlay))
session=w/'runtime-usb-preflight-session117-2026-12-24'
for name in ['session_117.py','session-117-state.json']:
 path=session/name
 if path.is_file():put(path,Path('orchestrator')/name)
for name in ['export_checkpoint.py']:
 path=root/name
 if path.is_file():put(path,Path('orchestrator')/name)
# Scan known secrets in every exported byte; never print them.
secrets=[]
for path,keys in [(w/'v1-flow-reply-cache-psram-2026-12-23/private/wifi-current.json',['ssid','password']),(w/'v1-radio-home-2026-12-23/private/pairing.json',['code'])]:
 data=json.loads(path.read_text());secrets.extend(str(data[k]).encode() for k in keys if data.get(k))
for item in records:
 raw=(dest/item['path']).read_bytes()
 if any(value in raw for value in secrets):raise RuntimeError('Known secret found in export: '+item['path'])
manifest={'scope':'Physical experiment evidence snapshot; completed:false is never PASS. Results refer to each frozen image, not all firmware functions. No private payload/credentials/images.','source_head_at_export':__import__('subprocess').check_output(['git','rev-parse','HEAD'],cwd=w/'cpu-diagnostic-counters',text=True).strip(),'files':records}
(dest/'MANIFEST.json').write_text(json.dumps(manifest,indent=2)+'\n');print({'exported_files':len(records),'known_secret_scan_pass':True})
