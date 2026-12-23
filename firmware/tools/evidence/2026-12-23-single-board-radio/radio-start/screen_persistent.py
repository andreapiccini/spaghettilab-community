import json,time,sys,subprocess
from pathlib import Path
r=Path(__file__).resolve().parent;sys.path.insert(0,str(r.parent));from bench_common import *
c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists();v={'completed':False,'scope':'Warm ADC allocation, both radios READY, assigned IP metadata; no new pairing or firmware write'};loaded=False;ok=False
try:
 assert json.loads((r.parent/'identity/controller-result.json').read_text())['completed'];v['boot']=int.from_bytes(c.read_setting(2),'little');v['archive']=archive(c);safe(c);loaded=True;setup_capture(c);v['warm_adc']=capture(c);clear_program(c);loaded=False;v['both_ready']=start_both(c,v)
 p=r.parent/'ip-readout/probe.py'
 with (r/'private-probe.log').open('w') as stream:proc=subprocess.run(['/Users/andreapiccini/Documents/Codex/2026-12-12/new-chat/work/venv/bin/python',str(p)],stdout=stream,stderr=subprocess.STDOUT,timeout=30)
 assert proc.returncode==0;m=json.loads((r.parent/'ip-readout/result.json').read_text());assert m['completed'] and m['cores_resumed'];v['ip_info']=m['ip_info'];assert int.from_bytes(c.read_setting(2),'little')==v['boot'];v['completed']=ok=True;print({'radio_start_pass':True,'ip':v['ip_info']['ip']},flush=True)
finally:
 if loaded:clear_program(c)
 if not ok:c.radio_control('stop')
 out.write_text(json.dumps(v,indent=2)+'\n')
