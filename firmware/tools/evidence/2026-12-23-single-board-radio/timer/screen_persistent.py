import json,runpy,hashlib
from pathlib import Path
r=Path(__file__).resolve().parent;w=r.parent.parent;c=EXISTING_CLIENT
assert json.loads((r.parent/'identity/controller-result.json').read_text())['completed'];assert str(c.hello().unique_id)=='30962499065124'
assets=w/'v1-r2-sustained-delay-2026-12-22';asset=json.loads((assets/'asset-manifest.json').read_text());assert asset['duration_us']==60000000
(r/'provenance.json').write_text(json.dumps({'image_sha256':'0cbf2494ddd55d1f20f37b538cfb8dd22efd51ce1e580d5e74276f1f0079b186','elf_sha256':json.loads((w/'v1-radio-flow-frames-2026-12-23/rapid-preflash.json').read_text())['elf_sha256'],'boot':int.from_bytes(c.read_setting(2),'little'),'selection':'mean lateness first; peaks reported separately, historical threshold result preserved','asset':asset},indent=2)+'\n')
m=runpy.run_path(str(w/'cpu-diagnostic-counters/firmware/tools/vm_delay_sustained.py'));m['run'](c,assets/'sustained.sbp',r/'result.json',expected_uid='30962499065124',expected_package_sha256=asset['package_sha256'])
