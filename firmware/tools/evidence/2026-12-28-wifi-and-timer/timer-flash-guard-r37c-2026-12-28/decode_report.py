from pathlib import Path
import json
r=Path(__file__).resolve().parent
a=json.loads((r/'probe/trace-result.json').read_text())['sbb_native_timer_report']
assert len(a)==540 and a[:2]==[24,1]
def signed(n):
 n &=0xffffffff
 return n-0x100000000 if n>=0x80000000 else n
fields=['begin','end','sequence','core']
raw=[]
for i in range(16):
 e=dict(zip(fields,a[476+4*i:476+4*(i+1)]))
 if e['sequence']:
  e['duration_us']=(e['end']-e['begin'])&0xffffffff
  raw.append(e)
records=[]
for i in range(16):
 x=a[28+28*i:28+28*(i+1)]
 if not x[0]:continue
 p=dict(zip(['extra','due','value','flags'],x[:4]));p['slot']=i;p['flash']=dict(zip(fields,x[24:28]));p['flash_overlap']=bool(p['flash']['sequence'] and signed(p['flash']['end']-p['due'])>=0 and signed(p['value']-p['flash']['begin'])>=0);p['raw_overlaps']=[e for e in raw if signed(e['end']-p['due'])>=0 and signed(p['value']-e['begin'])>=0];records.append(p)
h={'seen':a[2],'missed':a[3],'missing':a[4],'over10':a[6],'over20':a[20],'guard_intervals':a[13],'late_guard_overlap':a[14],'all_guard_overlap':a[15]}
(r/'flash-guard-summary.json').write_text(json.dumps({'header':h,'records':records,'final_intervals':raw},indent=2)+'\n');print(h);print('intervals',raw)
for p in sorted([p for p in records if p['slot']>=8],key=lambda p:p['extra'],reverse=True):print(p)
