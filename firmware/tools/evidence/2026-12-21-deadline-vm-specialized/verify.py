"""Offline checks of captured MCU records; no simulated or new physical test."""
import hashlib,json,math,statistics,struct
from pathlib import Path
r=Path(__file__).resolve().parent
load=lambda p:json.loads(p.read_text())
def quant(a):
 a=sorted(a);return dict(min=a[0],median=statistics.median(a),p95=a[math.ceil(.95*len(a))-1],p99=a[math.ceil(.99*len(a))-1],max=a[-1])
d=load(r/'bench.json');assert d['completed'] and d['cleanup_completed'] and d['boot_before']==d['boot_after']==216
for seg in d['segments']:
 raw=(r/(seg['condition']+'-records.bin')).read_bytes();assert hashlib.sha256(raw).hexdigest()==seg['recorder']['sha256']
 assert len(raw)==seg['recorder']['records']*12
 assert hashlib.sha256((r/('delays-'+seg['condition']+'.sbp')).read_bytes()).hexdigest()==seg['package_sha256']
 g={n:[] for n in range(0x100,0x105)}
 for stamp,net,reserved,value in struct.iter_unpack('<IHHI',raw):
  assert not reserved
  if net in g:g[net].append(value)
  else:assert net==0x202
 for n,s in zip(g,seg['stats']):
  q=quant(g[n]);assert len(g[n])==s['samples']==1000
  for k,v in q.items():assert v==s['elapsed_'+k+'_us']
a=load(r/'absolute/result.json');assert a['completed'] and a['cleanup_completed'] and a['boot_before']==a['boot_after']==216
for seg in a['segments']:
 raw=(r/'absolute'/(seg['mode']+'-records.bin')).read_bytes();assert hashlib.sha256(raw).hexdigest()==seg['trace']['sha256']
 assert len(raw)==seg['trace']['bytes']
 assert hashlib.sha256((r/'absolute'/(seg['mode']+'.sbp')).read_bytes()).hexdigest()==seg['package_sha256']
 g={0x320:[],0x321:[],0x322:[]}
 for stamp,net,reserved,value in struct.iter_unpack('<IHHI',raw):
  assert not reserved
  if net in g:g[net].append((stamp,value if value<2**31 else value-2**32))
  else:assert net==0x202
 assert all(len(v)==1000 for v in g.values());assert [x[1] for x in g[0x322]]==list(range(1000,0,-1))
 pairs=[dict(index=i+1,before_us=b[1],after_us=a[1],after_publication_stamp=a[0]) for i,(b,a) in enumerate(zip(g[0x320],g[0x321]))]
 assert pairs==seg['pairs']
 assert quant([x['before_us'] for x in pairs])==seg['before_stats_us']
 assert quant([x['after_us'] for x in pairs])==seg['after_stats_us']
 assert [x for x in pairs if x['after_us']>1000]==seg['over1ms']
 assert sum(x['before_us']>=0 for x in pairs)==seg['already_late_before_call']
 assert sum(x['after_us']<0 for x in pairs)==seg['early_after_call']==0
c=load(r/'closure.json');assert c['completed'] and c['port_closed']
f=load(r/'restore-functional.json');assert f['completed'] and f['boot_before']==f['boot_after']==217
s=load(r/'restore-screen.json');assert s['completed'] and s['active_seconds']>=60 and s['boot_count_before']==s['boot_count_after']==217
print('Captured hashes, counts, quantiles, absolute pairs and recorded cleanup/restore agree. Timing qualification remains open.')
