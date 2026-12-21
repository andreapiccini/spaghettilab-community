import runpy,json
from pathlib import Path
r=Path(__file__).resolve().parent
runpy.run_path(str(r/'bench/controller.py'),init_globals={'EXISTING_CLIENT':EXISTING_CLIENT})
runpy.run_path(str(r/'multi/controller.py'),init_globals={'EXISTING_CLIENT':EXISTING_CLIENT})
a=json.loads((r/'bench/result.json').read_text());b=json.loads((r/'multi/result.json').read_text());assert a['completed'] and a['cleanup_completed'] and b['completed'] and b['cleanup_completed'];assert a['boot_before']==a['boot_after']==b['boot_before']==b['boot_after']
(r/'screen.json').write_text(json.dumps({'completed':True,'scope':'Same candidate,30s single absolute1ms+30s concurrent1/10/100ms, observergateOFF throughout captures; lifecycle outside windows','single_passed':not a['segments'][0]['over1ms'] and not a['segments'][0]['early_after_call'],'multi_passed':b['timing_passed'],'boot':a['boot_before']},indent=2)+'\n')
