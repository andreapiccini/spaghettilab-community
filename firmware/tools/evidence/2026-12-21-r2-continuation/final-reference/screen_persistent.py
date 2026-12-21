import json,hashlib,runpy
from pathlib import Path
r=Path(__file__).resolve().parent.parent;c=EXISTING_CLIENT
probe=json.loads((r.parent/'v1-r2-continuation-2026-12-21/recovery-identify4/result.json').read_text());old=json.loads((r/'candidate-install-1/result.json').read_text())
sha='25d53db13ff2003e28ef440d1a884c195ded4618c10176d44f564645d5506b91'
assert probe['completed'] and probe['cores_resumed'] and probe['running_app_elf_sha256']=='48a89584c6222f30b1031b5c6adb2f7969bed93b7a7349a2e269c9d9309a41a0'
ref=r.parent/'v1-readiness-2026-12-20/sdk-board'
assert hashlib.sha256((ref/'backbone.elf').read_bytes()).hexdigest()==probe['running_app_elf_sha256']
assert hashlib.sha256((r/'sdk-board/backbone.bin').read_bytes()).hexdigest()==sha
assert 'CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE=y' in (ref/'sdkconfig').read_text().splitlines()
assert str(c.hello().unique_id)=='30962499065124'
boot=int.from_bytes(c.read_setting(2),'little');assert boot==289 and boot>old['boot_count_before_upload']+1
status=c.status();rows=c.read_rows();assert status['program_state']==0 and status['board_mode']==1 and not status['running']
assert len(rows)==16 and all(x['mode']==x['state']==x['net']==x['last_error']==0 for x in rows)
b=c.black_box();data=b.pop('data');b['data_sha256']=hashlib.sha256(data).hexdigest();assert b==old['archive_before']
proof={'completed':True,'image_sha256':sha,'running_app_elf_sha256':probe['running_app_elf_sha256'],'boot':boot,'status':status,'rows_isolated':True,'archive':b,'sdk_confirmation_notification_observed':False,'sdk_boot_confirmation_inferred':True,'inference':'Exact reference app descriptor survives subsequent boots/power cycle without another OTA selection; SDK rollback enabled rejects a pending-unconfirmed image on its next boot. Not a replayed notification or direct flash state read.','screen_completed':False}
(r/'recovery-ready.json').write_text(json.dumps(proof,indent=2)+'\n')
runpy.run_path(str(r/'measure_off.py'),init_globals={'EXISTING_PORT':EXISTING_PORT,'IMAGE_NAME':'candidate'})
assert str(c.hello().unique_id)=='30962499065124'
runpy.run_path(str(r/'functional.py'),init_globals={'EXISTING_PORT':EXISTING_PORT,'EXISTING_CLIENT':c})
assert int.from_bytes(c.read_setting(2),'little')==boot
proof['screen_completed']=True;(r/'recovery-ready.json').write_text(json.dumps(proof,indent=2)+'\n');print({'reference_identified_and_screened':True,'boot':boot},flush=True)
