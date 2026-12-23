import json,subprocess,time,hashlib
from pathlib import Path
r=Path(__file__).resolve().parent;c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists();d={'completed':False,'scope':'Final post Pulse/VM07/32/ADC bounded heap and owner/Safety metadata on isolated rows, then controlled normal reset; no Safety bypass, no SDK function calls'}
def safe():
 s=c.status();rows=c.read_rows();assert s['program_state']==0 and s['board_mode']==1 and not s['running'];assert len(rows)==16 and all(x['mode']==0 and x['net']==0 and x['state'] in (0,3) for x in rows);return s
def archive():
 a=c.black_box();raw=a.pop('data');a['data_sha256']=hashlib.sha256(raw).hexdigest();return a
try:
 assert str(c.hello().unique_id)=='30962499065124';d['before']=safe();d['boot_before']=int.from_bytes(c.read_setting(2),'little');proof=json.loads((r.parent/'candidate-install-1/result.json').read_text());assert proof['completed'] and proof['sdk_confirmation_observed'];assert d['boot_before']==proof['boot_count_before_upload']+1
 d['archive_before']=archive();d['crash_counter_before']=int.from_bytes(c.read_setting(3),'little')
 with (r/'probe-private.log').open('w') as stream:p=subprocess.run(['/Users/andreapiccini/Documents/Codex/2026-12-12/new-chat/work/venv/bin/python',str(r/'resource_probe_live.py')],stdout=stream,stderr=subprocess.STDOUT,timeout=30)
 d['probe_exit']=p.returncode;assert p.returncode==0
 until=time.monotonic()+3
 while time.monotonic()<until:EXISTING_PORT.read(4096)
 assert str(c.hello().unique_id)=='30962499065124';d['after']=safe();rows=c.read_rows();assert all(x['state']==0 and not x['last_error'] for x in rows);d['boot_after']=int.from_bytes(c.read_setting(2),'little');assert d['boot_after']==d['boot_before']+1
 d['crash_counter_after']=int.from_bytes(c.read_setting(3),'little');assert d['crash_counter_after']==d['crash_counter_before']==0
 d['archive_after']=archive();assert d['archive_after']==d['archive_before'];assert c.read_setting(0x30)==bytes([2]*32)
 memory=json.loads((r/'resource-live.json').read_text());assert memory['psram_region_count']==1
 d['psram_used_pct']=memory['psram_used_pct'];d['psram_peak_used_pct_observed']=100*(1-memory['psram_sum_per_region_minimum_bytes']/memory['psram_pool_bytes'])
 assert d['psram_used_pct']<95 and d['psram_peak_used_pct_observed']<95
 c.request('subscribe',network=12,max_rate_hz=1,threshold=float('nan'));d['memory_used_topic_samples']=[]
 until=time.monotonic()+2
 try:
  while time.monotonic()<until:
   c.keepalive();m=c.receive()
   if m is not None and m.WhichOneof('body')=='values':
    for value in m.values.items:
     if value.network==12 and value.WhichOneof('data')=='real_value':d['memory_used_topic_samples'].append(float(value.real_value))
 finally:c.request('subscribe',network=12,max_rate_hz=1,threshold=float('nan'),unsubscribe=True)
 assert d['memory_used_topic_samples'] and max(d['memory_used_topic_samples'])<=95
 d['completed']=True
except BaseException as e:d['error']=repr(e);raise
finally:out.write_text(json.dumps(d,indent=2)+'\n')
