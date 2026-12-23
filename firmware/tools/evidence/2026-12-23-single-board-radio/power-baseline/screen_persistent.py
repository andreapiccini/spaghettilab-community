import json,subprocess,hashlib,time
from pathlib import Path
r=Path(__file__).resolve().parent;c=EXISTING_CLIENT;out=r/'controller-result.json';assert not out.exists();v={'completed':False,'scope':'New single-board campaign read-only identity and allocator metadata; no firmware write'}
try:
 assert c.local_uid==30962499065124;v['boot']=int.from_bytes(c.read_setting(2),'little');v['crash_counter']=int.from_bytes(c.read_setting(3),'little');v['status']=c.status();v['rows']=c.read_rows();v['radio']=c.radio_control('status');assert v['status']['program_state']==0 and v['status']['board_mode']==1 and not v['status']['running'];assert all(x['mode']==0 and x['state']==0 and not x['last_error'] for x in v['rows']);assert not v['radio']['enabled']
 a=c.black_box();raw=a.pop('data');a['data_sha256']=hashlib.sha256(raw).hexdigest();v['archive']=a
 with (r/'private-probe.log').open('w') as stream:p=subprocess.run(['/Users/andreapiccini/Documents/Codex/2026-12-12/new-chat/work/venv/bin/python',str(r/'probe.py')],stdout=stream,stderr=subprocess.STDOUT,timeout=30)
 assert p.returncode==0;m=json.loads((r/'result.json').read_text());assert m['completed'] and m['cores_resumed'];v['memory']=m['memory'];v['power_metadata']=m['power_metadata'];assert int.from_bytes(c.read_setting(2),'little')==v['boot'];v['completed']=True;print({'identity_pass':True,'boot':v['boot'],'memory':v['memory']},flush=True)
finally:out.write_text(json.dumps(v,indent=2)+'\n')
