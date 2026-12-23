import json,time,subprocess,hashlib
from pathlib import Path
r=Path(__file__).resolve().parent;c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists();v={'completed':False,'scope':'Radio prerequisite public read-only inspection after USB recovery, no pairing/provisioning or radio activation'}
def save():out.write_text(json.dumps(v,indent=2)+'\n')
def safe():
 s=c.status();rows=c.read_rows();assert s['program_state']==0 and s['board_mode']==1 and not s['running'];assert len(rows)==16 and all(x['mode']==0 and x['state']==0 and not x['last_error'] for x in rows);return s
def archive():
 a=c.black_box();raw=a.pop('data');a['data_sha256']=hashlib.sha256(raw).hexdigest();return a
try:
 assert str(c.hello().unique_id)=='30962499065124';v['boot_before']=int.from_bytes(c.read_setting(2),'little');assert v['boot_before']==402;v['status_before']=safe();v['archive_before']=archive();v['active_slot']=c.read_setting(0x50).hex();assert v['active_slot']=='ff';assert int.from_bytes(c.read_setting(3),'little')==0
 resp=c.request('radio_control',expected='radio_control',action=0);assert not resp.pairing_code and not resp.password and not resp.ssid;v['radio_status']={'enabled':resp.enabled,'paired':resp.paired,'wifi_state':resp.wifi_state,'ble_state':resp.ble_state,'error':resp.error}
 with (r/'private-probe.log').open('w') as stream:p=subprocess.run(['/Users/andreapiccini/Documents/Codex/2026-12-12/new-chat/work/venv/bin/python',str(r/'probe.py')],stdout=stream,stderr=subprocess.STDOUT,timeout=30)
 assert p.returncode==0;probe=json.loads((r/'public-metadata.json').read_text());assert probe['completed'] and probe['cores_resumed'];until=time.monotonic()+2
 while time.monotonic()<until:c.keepalive();c.receive()
 v['status_after']=safe();assert int.from_bytes(c.read_setting(2),'little')==v['boot_before'];v['archive_after']=archive();assert v['archive_after']==v['archive_before'];v['completed']=True;save();print({'radio_prerequisites':probe,'boot':v['boot_before']},flush=True)
except BaseException as e:v['error']=repr(e);save();raise
finally:save()
