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
v=json.loads((r/'vm07/result.json').read_text());raw=(r/'vm07/counter-records.bin').read_bytes();assert hashlib.sha256(raw).hexdigest()==v['trace']['sha256']
phase=v['independent_phase_us_mod32'];anchor=v['window_anchor_us'];u32=lambda x:x&0xffffffff;signed=lambda x:(x+0x80000000)%0x100000000-0x80000000
rows=[]
for stamp,net,reserved,value in struct.iter_unpack('<IHHI',raw):
 assert net==0x100 and not reserved
 due=u32(phase+(value-1)*100000);offset=signed(due-u32(anchor))
 if 0<=offset<60000000:rows.append(dict(value=value,timestamp_us_mod32=stamp,expected_us_mod32=due,lateness_us=signed(stamp-due)))
assert rows==v['window_records'] and len(rows)==600 and v['criterion_passed'] and v['cleanup_completed']
assert all(b['value']==a['value']+1 for a,b in zip(rows,rows[1:])) and max(abs(x['lateness_us']) for x in rows)==v['maximum_absolute_error_us']==968
for label in ['multi','multi-trace']:
 d=json.loads((r/label/'result.json').read_text());raw=(r/label/'records.bin').read_bytes();assert hashlib.sha256(raw).hexdigest()==d['trace']['sha256'];g={}
 for stamp,net,reserved,value in struct.iter_unpack('<IHHI',raw):
  assert not reserved;g.setdefault(net,[]).append((stamp,value))
 for base,ms,count,group in zip([0x410,0x420,0x430],[1,10,100],[1000,200,50],d['groups']):
  a=[signed(x[1]) for x in g[base]];assert len(a)==count and [x[1] for x in g[base+1]]==list(range(count,0,-1));a.sort();q=dict(min=a[0],median=statistics.median(a),p95=a[math.ceil(.95*count)-1],p99=a[math.ceil(.99*count)-1],max=a[-1]);assert q==group['extra_us'];assert sum(x>1000 for x in a)==group['over1ms'] and sum(x<0 for x in a)==group['early']==0
  if label=='multi-trace':
   assert len(g[base+2])==count
   for i,pair in enumerate(group['pairs']):assert pair==dict(index=i+1,extra_us=signed(g[base][i][1]),after_us=g[base+2][i][1],before_us=(g[base+2][i][1]-ms*1000-signed(g[base][i][1]))&0xffffffff)
 assert d['completed'] and d['cleanup_completed'] and not d['timing_passed'] # Preserve the physical failure.
print('VM07600pass and concurrent multi-wait failures replay exactly; no broader acceptance implied.')
