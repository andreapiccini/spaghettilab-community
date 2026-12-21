import json,hashlib
from pathlib import Path
r=Path(__file__).resolve().parent.parent;c=EXISTING_CLIENT
probe=json.loads((r/'recovery-identify2/result.json').read_text())
manifest=json.loads((r/'candidate-build.json').read_text());old=json.loads((r/'candidate-install-1/result.json').read_text())
assert probe['completed'] and probe['cores_resumed']
assert probe['running_app_elf_sha256']=='137cbd1f7b270d6861199103be7a885605704e60a9082d59221ca7072ea7b70f'
assert hashlib.sha256((r/'sdk-board/backbone.elf').read_bytes()).hexdigest()==probe['running_app_elf_sha256']
assert hashlib.sha256((r/'sdk-board/backbone.bin').read_bytes()).hexdigest()==manifest['image']['sha256']=='13e328f051aa00eb3f1f8f81d10d49429a6233b36d75f92c4e6ef31375990dbc'
assert 'CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE=y' in (r/'sdk-board/sdkconfig').read_text().splitlines()
assert str(c.hello().unique_id)=='30962499065124'
boot=int.from_bytes(c.read_setting(2),'little');assert boot==285 and boot>old['boot_count_before_upload']+1
status=c.status();rows=c.read_rows();assert status['program_state']==0 and status['board_mode']==1 and not status['running']
assert len(rows)==16 and all(x['mode']==x['state']==x['net']==x['last_error']==0 for x in rows)
b=c.black_box();data=b.pop('data');b['data_sha256']=hashlib.sha256(data).hexdigest();assert b==old['archive_before']
assert c.read_setting(0x30)==bytes([2]*32)
d={'completed':True,'image_sha256':manifest['image']['sha256'],'running_app_elf_sha256':probe['running_app_elf_sha256'],'boot':boot,'status':status,'rows_isolated':True,'archive':b,'sdk_confirmation_notification_observed':False,'sdk_boot_confirmation_inferred':True,'inference':'Exact candidate app descriptor is still executing after multiple subsequent boots/power cycles, without further OTA selection; SDK rollback enabled rejects an unconfirmed pending app on its next boot. Confirmation is inferred from this survival,not a replayed notification or direct flash state read.','no_further_upload':True,'no_debugger_inside_timing_windows':True}
(r/'recovery-ready.json').write_text(json.dumps(d,indent=2)+'\n');print({'recovered_candidate':True,'boot':boot,'rollback_confirmation_inferred':True},flush=True)
