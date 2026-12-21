"""Offline replay of captured MCU data, not a simulator or live board test."""
import json,struct,statistics,math,hashlib
from pathlib import Path
r=Path(__file__).resolve().parent
for label in ('reference','candidate-a','candidate-b'):
 d=json.loads((r/(label+'.json')).read_text());assert d['completed'] and d['cleanup_completed'] and d['boot_before']==d['boot_after']
 for seg in d['segments']:
  raw=(r/(label+'-'+seg['condition']+'-records.bin')).read_bytes();assert hashlib.sha256(raw).hexdigest()==seg['recorder']['sha256']
  groups={n:[] for n in range(0x100,0x105)}
  for stamp,net,reserved,value in struct.iter_unpack('<IHHI',raw):
   assert not reserved
   if net in groups:groups[net].append(value)
   else:assert net==0x202
  for n,s in zip(range(0x100,0x105),seg['stats']):
   a=sorted(groups[n]);assert len(a)==s['samples']==1000
   assert (a[0],statistics.median(a),a[-1])==(s['elapsed_min_us'],s['elapsed_median_us'],s['elapsed_max_us'])
   assert a[math.ceil(.95*len(a))-1]==s['elapsed_p95_us'] and a[math.ceil(.99*len(a))-1]==s['elapsed_p99_us']
print('Captured record hashes/counts/quantiles match all3images and both conditions; no physical acceptance inferred.')
