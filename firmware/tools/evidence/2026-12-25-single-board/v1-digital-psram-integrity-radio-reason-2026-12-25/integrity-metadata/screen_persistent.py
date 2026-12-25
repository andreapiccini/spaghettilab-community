import json,time,sys,subprocess,traceback
from pathlib import Path
r=Path(__file__).resolve().parent;sys.path.insert(0,str(r.parent))
from bench_common import *
c=EXISTING_CLIENT;out=r/'controller-result.json';assert not out.exists()
v={'completed':False,'scope':'Preserve latched fault and inspect exact-image Power/Safety metadata; no recovery, reset, deploy or energized output'}
def save():out.write_text(json.dumps(v,indent=2)+'\n')
try:
 v['status']=c.status();v['rows']=c.read_rows();v['radio']=c.radio_control('status')
 assert v['status']['program_state']==0 and not v['status']['running'] and not v['radio']['enabled']
 assert all(x['mode']==0 for x in v['rows'])
 v['boot']=int.from_bytes(c.read_setting(2),'little');v['crash']=int.from_bytes(c.read_setting(3),'little');v['archive']=archive(c);save()
 with (r/'private-probe.log').open('w') as stream:
  child=subprocess.Popen([sys.executable,str(r/'probe.py')],stdout=stream,stderr=subprocess.STDOUT)
  while child.poll() is None:c.keepalive();c.receive()
 assert child.returncode==0,'Read-only fault probe failed'
 assert json.loads((r.parent/'integrity/result.json').read_text())['completed']
 v['probe']=json.loads((r/'result.json').read_text());assert v['probe']['completed'] and v['probe']['cores_resumed']
 words=v['probe']['psram_integrity_words'];v['integrity']={'version':words[0],'pages':words[1],'cycles':words[2],'mismatches':words[3],'cache_errors':words[4],'allocation_errors':words[5],'max_round_us':words[7],'observed_seconds':((words[10]+(words[11]<<32))-(words[8]+(words[9]<<32)))/1e6};assert words[0]==1 and words[1]>=5000 and words[2]>=300 and not any(words[3:6]) and v['integrity']['observed_seconds']>=600
 v['final_status']=c.status();v['final_rows']=c.read_rows();v['completed']=True;v['cleanup_completed']=True
except BaseException as e:v['error']=repr(e);v['traceback']=traceback.format_exc();raise
finally:save()
