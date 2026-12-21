import json,struct,hashlib,statistics,math
from pathlib import Path
r=Path(__file__).resolve().parent;d=json.loads((r/'bench.json').read_text());assert d['completed'] and d['cleanup_completed'] and d['boot_before']==d['boot_after']
signed=lambda x:(x+0x80000000)%0x100000000-0x80000000
for s in d['segments']:
 raw=(r/(s['mode']+'-records.bin')).read_bytes();assert hashlib.sha256(raw).hexdigest()==s['trace']['sha256']
 g={0x320:[],0x321:[],0x322:[],0x323:[]};work=[]
 for stamp,net,reserved,value in struct.iter_unpack('<IHHI',raw):
  assert not reserved
  if net in g:g[net].append((stamp,value))
  else:assert net==0x202;work.append((stamp,value))
 assert all(len(v)==1000 for v in g.values());assert [x[1] for x in g[0x322]]==list(range(1000,0,-1))
 pairs=[dict(index=i+1,before_us=signed(b[1]),after_us=signed(a[1]),after_time=t[1],deadline_us=(t[1]-signed(a[1]))&0xffffffff,publication_stamp=a[0]) for i,(b,a,t) in enumerate(zip(g[0x320],g[0x321],g[0x323]))]
 for field in ['before','after']:
  a=sorted(x[field+'_us'] for x in pairs);q=dict(min=a[0],median=statistics.median(a),p95=a[math.ceil(.95*len(a))-1],p99=a[math.ceil(.99*len(a))-1],max=a[-1]);assert q==s[field+'_stats_us']
 assert pairs==s['pairs'];assert [x for x in pairs if x['after_us']>1000]==s['over1ms']
 assert sum(x['after_us']<0 for x in pairs)==s['early_after_call']==0
 rate=(work[-1][1]-work[0][1])*1e6/((work[-1][0]-work[0][0])&0xffffffff);assert rate==s['iterations_per_second']
print('Captured1000pairs/segment, sequence, hashes, lateness and throughput agree; this is offline evidence replay only.')
