import runpy,json,hashlib
from pathlib import Path
r=Path(__file__).resolve().parent;w=r.parent.parent;c=EXISTING_CLIENT
proof=w/'v1-r2-vport-restored-after-poll-only-2026-12-22';install=json.loads((proof/'candidate-install-1/result.json').read_text());health=json.loads((proof/'health.json').read_text());assert install['completed'] and install['sdk_confirmation_observed'] and health['completed'];assert install['image_sha256']=='e10acd7f1641dcf2282c7453581cb46148552060d146aec14f9f638315683604';assert int.from_bytes(c.read_setting(2),'little')==health['boot']
asset=json.loads((r.parent/'asset-manifest.json').read_text());assert asset['duration_us']==60000000
(r/'provenance.json').write_text(json.dumps({'reference_image_sha256':install['image_sha256'],'reference_elf_sha256':'e3564f34dd7abc9b41c9dc2d02d5c2ad681d0aa394e5f3c31df25df6910a2dfc','boot':health['boot'],'install_proof_sha256':hashlib.sha256((proof/'candidate-install-1/result.json').read_bytes()).hexdigest(),'asset':asset},indent=2)+'\n')
module=runpy.run_path(str(w/'cpu-diagnostic-counters/firmware/tools/vm_delay_sustained.py'));module['run'](c,r.parent/'sustained.sbp',r/'result.json',expected_uid='30962499065124',expected_package_sha256=asset['package_sha256'])
