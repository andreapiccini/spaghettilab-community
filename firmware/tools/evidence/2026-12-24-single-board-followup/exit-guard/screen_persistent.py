import json,time,hashlib
from pathlib import Path
r=Path(__file__).resolve().parent;c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists();v={'completed':False,'scope':'Readonly post-OTA guard, exact UID, no new reset or provisioning'}
try:
 proof=json.loads((r.parent/'ota-restore/install/result.json').read_text());assert proof['completed'] and proof['sdk_confirmation_observed'];v['uid']=c.hello().unique_id;assert v['uid']==30962499065124;v['boot']=int.from_bytes(c.read_setting(2),'little');assert v['boot']==proof['boot_count_before_upload']+1;v['crash_counter']=int.from_bytes(c.read_setting(3),'little');assert v['crash_counter']==0
 v['radio']=c.radio_control('status');assert not v['radio']['enabled'];v['status']=c.status();assert v['status']['program_state']==0 and v['status']['board_mode']==1 and not v['status']['running'];v['rows']=c.read_rows();assert len(v['rows'])==16 and all(x['mode']==x['state']==x['net']==0 and not x['last_error'] for x in v['rows']);a=c.black_box();a['data_sha256']=hashlib.sha256(a.pop('data')).hexdigest();v['archive']=a;assert a==proof['archive_before'];v['levels']=list(c.read_setting(0x0030));assert v['levels']==[2]*32;until=time.monotonic()+3
 while time.monotonic()<until:c.keepalive();c.receive()
 assert int.from_bytes(c.read_setting(2),'little')==v['boot'];v['completed']=True;print({'final_guard':True,'boot':v['boot'],'crash':v['crash_counter']},flush=True)
except BaseException as e:v['error']=repr(e);raise
finally:out.write_text(json.dumps(v,indent=2)+'\n')
