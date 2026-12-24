import json,runpy,hashlib
from pathlib import Path
r=Path(__file__).resolve().parent;w=r.parent.parent;c=EXISTING_CLIENT
assert json.loads((r.parent/'tcp-data/result.json').read_text())['completed'];proof=json.loads((r.parent/'candidate-install-1/result.json').read_text());assert proof['completed'] and proof['sdk_confirmation_observed'];assert str(c.hello().unique_id)=='30962499065124'
assets=w/'v1-r2-sustained-delay-2026-12-22';asset=json.loads((assets/'asset-manifest.json').read_text());assert asset['duration_us']==60000000
(r/'provenance.json').write_text(json.dumps({'image_sha256':proof['image_sha256'],'elf_sha256':json.loads((r.parent/'rapid-preflash.json').read_text())['elf_sha256'],'boot':int.from_bytes(c.read_setting(2),'little'),'selection':'mean lateness first; peaks reported separately, historical threshold result preserved','asset':asset},indent=2)+'\n')
import sys;sys.path.insert(0,str(r.parent));from bench_common import start_both,pump
start_both(c,{})
try:
 m=runpy.run_path(str(w/'cpu-diagnostic-counters/firmware/tools/vm_delay_sustained.py'));m['run'](c,assets/'sustained.sbp',r/'result.json',expected_uid='30962499065124',expected_package_sha256=asset['package_sha256'])
finally:
 c.radio_control('stop');pump(c,.5)
