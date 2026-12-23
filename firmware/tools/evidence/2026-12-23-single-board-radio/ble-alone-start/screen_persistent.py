import json,time,sys,subprocess
from pathlib import Path
r=Path(__file__).resolve().parent;sys.path.insert(0,str(r.parent));from bench_common import *
c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists();v={'completed':False,'scope':'BLE alone, WiFi OFF; control after failed combined case and target-only BLE scan before authenticated GATT test'};ok=False
try:
 safe(c);v['boot']=int.from_bytes(c.read_setting(2),'little');assert not c.radio_control('status')['enabled'];v['ble_start']=c.radio_control('ble');v['radio_ready']=ready(c,'ble_state',v);assert v['radio_ready']['wifi_state']==0
 with (r/'private-scan.log').open('w') as stream:
  proc=subprocess.Popen(['/Users/andreapiccini/Documents/Codex/2026-12-12/new-chat/work/venv/bin/python',str(r/'scan.py')],stdout=stream,stderr=subprocess.STDOUT);limit=time.monotonic()+25
  while proc.poll() is None:c.keepalive();c.receive();assert time.monotonic()<limit
 assert proc.returncode==0;scan=json.loads((r/'scan-result.json').read_text());assert len(scan['matches'])==1;v['scan']=scan;v['completed']=ok=True;print({'BLEscan':scan['matches'][0]['address'],'wifi_off':True},flush=True)
finally:
 if not ok:c.radio_control('stop')
 out.write_text(json.dumps(v,indent=2)+'\n')
