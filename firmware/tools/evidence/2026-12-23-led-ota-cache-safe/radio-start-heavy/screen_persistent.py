import json,sys,subprocess
from pathlib import Path
r=Path(__file__).resolve().parent;sys.path.insert(0,str(r.parent));from bench_common import *
c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists();v={'completed':False,'scope':'Warm ADC with radioOFF, start both radios; prior DHCP address used only as hint, TCP must authenticate exact UID'};loaded=False;ok=False
try:
 assert json.loads((r.parent/'candidate-install-3/result.json').read_text())['completed'];v['boot']=int.from_bytes(c.read_setting(2),'little');safe(c);loaded=True;setup_capture(c);v['warm_adc']=capture(c);clear_program(c);loaded=False;v['both_ready']=start_both(c,v)
 old=json.loads((W/'v1-radio-service-fairness-2026-12-23/radio-start/result.json').read_text());v['ip_info']={'ip':old['ip_info']['ip'],'source':'previous lease; exact UID/authentication verification required in TCP screen'};v['rows_before_probe']=c.read_rows();assert all(x['mode']==x['state']==0 and not x['last_error'] for x in v['rows_before_probe']);p=r.parent/'memory-heavy-ready/probe.py'
 with (r/'private-probe.log').open('w') as stream:proc=subprocess.run(['/Users/andreapiccini/Documents/Codex/2026-12-12/new-chat/work/venv/bin/python',str(p)],stdout=stream,stderr=subprocess.STDOUT,timeout=30)
 assert proc.returncode==0;v['memory_both_ready']=json.loads((r.parent/'memory-heavy-ready/result.json').read_text())['memory'];v['completed']=ok=True
finally:
 if loaded:clear_program(c)
 if not ok:c.radio_control('stop')
 out.write_text(json.dumps(v,indent=2)+'\n')
