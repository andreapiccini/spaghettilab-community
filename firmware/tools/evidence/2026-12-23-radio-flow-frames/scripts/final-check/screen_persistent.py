import json,hashlib,time
from pathlib import Path
r=Path(__file__).resolve().parent;c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists();v={'completed':False,'scope':'Read-only final recovery check; no radio or program start'}
try:
 assert c.local_uid==30962499065124;v['boot']=int.from_bytes(c.read_setting(2),'little');assert v['boot']==json.loads((r.parent/'candidate-install-1/result.json').read_text())['boot_count_before_upload']+1;v['crash_counter']=int.from_bytes(c.read_setting(3),'little');v['radio']=c.radio_control('status');assert not v['radio']['enabled'] and v['radio']['wifi_state']==0 and v['radio']['ble_state']==0;v['status']=c.status();rows=c.read_rows();assert v['status']['program_state']==0 and v['status']['board_mode']==1 and not v['status']['running'];assert all(x['mode']==0 and x['state']==0 and not x['last_error'] for x in rows);a=c.black_box();raw=a.pop('data');a['data_sha256']=hashlib.sha256(raw).hexdigest();v['archive']=a;assert c.read_setting(0x30)==bytes([2]*32);v['completed']=True;print({'recovered_final':True,'boot':v['boot'],'crash_counter':v['crash_counter'],'radio_off':True},flush=True)
finally:out.write_text(json.dumps(v,indent=2)+'\n')
