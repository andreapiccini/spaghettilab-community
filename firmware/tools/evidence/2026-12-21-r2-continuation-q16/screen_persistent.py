import runpy,json
from pathlib import Path
r=Path(__file__).resolve().parent
import hashlib
assert json.loads((r/'resource-audit.json').read_text())['completed']
assert json.loads((r/'candidate-install-1/result.json').read_text())['sdk_confirmation_observed']
c=EXISTING_CLIENT
assert str(c.hello().unique_id)=='30962499065124'  # Fresh session after debugger USB interaction.
original_boot=int.from_bytes(c.read_setting(2),'little')
def archive():
 b=c.black_box();v=b.pop('data');b['data_sha256']=hashlib.sha256(v).hexdigest();return b
original_archive=archive()
runpy.run_path(str(r/'bench/controller.py'),init_globals={'EXISTING_CLIENT':EXISTING_CLIENT})
runpy.run_path(str(r/'multi/controller.py'),init_globals={'EXISTING_CLIENT':EXISTING_CLIENT})
a=json.loads((r/'bench/result.json').read_text());b=json.loads((r/'multi/result.json').read_text());assert a['completed'] and a['cleanup_completed'] and b['completed'] and b['cleanup_completed'];assert a['boot_before']==a['boot_after']==b['boot_before']==b['boot_after']
(r/'screen.json').write_text(json.dumps({'completed':True,'scope':'Same candidate,30s single absolute1ms+30s concurrent1/10/100ms, observergateOFF throughout captures; lifecycle outside windows','single_passed':not a['segments'][0]['over1ms'] and not a['segments'][0]['early_after_call'],'multi_passed':b['timing_passed'],'boot':a['boot_before']},indent=2)+'\n')

assert int.from_bytes(c.read_setting(2),'little')==original_boot
assert archive()==original_archive
assert c.read_setting(0x30)==bytes([2]*32)
(r/'screen-integrity.json').write_text(json.dumps({'completed':True,'boot':original_boot,'archive_before_after':original_archive,'levels_info_restored':True,'scope':'Same-image60s timing window, after idle-only stack check; no debugger halt inside capture'},indent=2)+'\n')
