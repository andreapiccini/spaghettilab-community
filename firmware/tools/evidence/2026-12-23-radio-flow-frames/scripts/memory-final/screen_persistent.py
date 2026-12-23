import json,time,subprocess,hashlib
from pathlib import Path
r=Path(__file__).resolve().parent;c=EXISTING_CLIENT;out=r/'controller-result.json';assert not out.exists();v={'completed':False,'scope':'Warm heap after ADC/recorder/timer and controlled radio stop; readonly identity guard'}
try:
 proof=json.loads((r.parent/'candidate-install-1/result.json').read_text());assert proof['completed'] and proof['sdk_confirmation_observed'];v['boot']=int.from_bytes(c.read_setting(2),'little');assert v['boot']==proof['boot_count_before_upload']+1;v['radio']=c.radio_control('status');assert not v['radio']['enabled'];s=c.status();rows=c.read_rows();assert s['program_state']==0 and s['board_mode']==1 and not s['running'];assert all(x['mode']==0 and x['state']==0 and not x['last_error'] for x in rows)
 with (r/'private-probe.log').open('w') as stream:p=subprocess.run(['/Users/andreapiccini/Documents/Codex/2026-12-12/new-chat/work/venv/bin/python',str(r/'probe.py')],stdout=stream,stderr=subprocess.STDOUT,timeout=30)
 assert p.returncode==0;m=json.loads((r/'result.json').read_text());assert m['completed'] and m['cores_resumed'];v['memory']=m['memory'];assert int.from_bytes(c.read_setting(2),'little')==v['boot'];v['completed']=True;print({'radio_off_memory':v['memory']},flush=True)
except BaseException as e:v['error']=repr(e);raise
finally:out.write_text(json.dumps(v,indent=2)+'\n')
