import json,runpy,hashlib
from pathlib import Path
r=Path(__file__).resolve().parent;w=r.parent;c=EXISTING_CLIENT
proof=json.loads((w/'v1-r2-vport-restored-after-services-q8-2026-12-22/candidate-install-1/result.json').read_text());assert proof['completed'] and proof['sdk_confirmation_observed'] and proof['image_sha256']=='e10acd7f1641dcf2282c7453581cb46148552060d146aec14f9f638315683604'
assert json.loads((w/'v1-r2-vport-restored-after-services-q8-2026-12-22/health.json').read_text())['completed']
asset=json.loads((r/'asset-manifest.json').read_text());m=runpy.run_path(str(r/'diagnostic_controller.py'));m['run'](c,r/'timer_only.sbp',r/'result.json',expected_uid='30962499065124',expected_package_sha256=asset['package_sha256'])
