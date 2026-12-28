from pathlib import Path
import json
r = Path(__file__).resolve().parent
raw = json.loads((r / 'probe/trace-result.json').read_text())
a = raw['sbb_native_timer_report']
assert len(a) == 412 and a[:2] == [22, 1]
head = a[:28]
fields = ['begin','end','low','high','polls','retries','sequence','scope','callerBegin','callerEnd']
def signed(n):
    n &= 0xffffffff
    return n-0x100000000 if n >= 0x80000000 else n
records=[]
for i in range(16):
    x=a[28+24*i:28+24*(i+1)]
    if not x[0]:
        continue
    p=dict(zip(['extra','due','value','flags'],x[:4]));p['slot']=i
    for n,o in [('vm',4),('ack',14)]:
        e=dict(zip(fields,x[o:o+10]));e['duration_us']=((e['end']-e['begin'])&0xffffffff)/240;e['caller_us']=((e['callerEnd']-e['callerBegin'])&0xffffffff)/240;e['returned_us_mod32']=((((e['high']<<32)|e['low'])//16)&0xffffffff);e['returned_minus_due_us']=signed(e['returned_us_mod32']-p['due']);e['chain_valid']=e['sequence']>0 and signed(e['begin']-e['callerBegin'])>=0 and signed(e['callerEnd']-e['end'])>=0
        p[n]=e
    if p['vm']['sequence']:
        assert p['vm']['returned_us_mod32']==p['value']
    records.append(p)
header={'seen':head[2],'missed':head[3],'missing':head[4],'over10':head[6],'over20':head[20],'vm_matched':head[10],'late_vm_retries':head[11],'late_ack_retries':head[12],'counter_reads':head[23]}
(r/'caller-summary.json').write_text(json.dumps({'header':header,'records':records},indent=2)+'\n');print(header)
for p in sorted([p for p in records if p['slot']>=8],key=lambda p:p['extra'],reverse=True):
    print({'extra':p['extra'],'flags':p['flags'],'vm':{k:p['vm'][k] for k in ['duration_us','caller_us','retries','chain_valid']},'ack':{k:p['ack'][k] for k in ['duration_us','caller_us','retries','chain_valid','returned_minus_due_us']}})
