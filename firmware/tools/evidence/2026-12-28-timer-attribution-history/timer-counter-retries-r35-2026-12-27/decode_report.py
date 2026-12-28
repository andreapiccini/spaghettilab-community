from pathlib import Path
import json
r = Path(__file__).resolve().parent
raw = json.loads((r / 'probe/trace-result.json').read_text())
a = raw['sbb_native_timer_report']
assert len(a) == 668 and a[:2] == [20, 1]
head = a[:28]
fields = ['begin', 'end', 'low', 'high', 'polls', 'retries', 'sequence', 'scope']
def signed(n):
    n &= 0xffffffff
    return n - 0x100000000 if n >= 0x80000000 else n
records = []
for i in range(32):
    x = a[28 + 20 * i:28 + 20 * (i + 1)]
    if not x[0]:
        continue
    p = dict(zip(['extra', 'due', 'value', 'flags'], x[:4]))
    p['selection'] = 'first16over10' if i < 16 else 'top16'
    p['slot'] = i
    for n, offset in [('vm', 4), ('ack', 12)]:
        e = dict(zip(fields, x[offset:offset+8]))
        e['duration_us'] = ((e['end'] - e['begin']) & 0xffffffff) / 240
        e['returned_us_mod32'] = (((e['high'] << 32) | e['low']) // 16) & 0xffffffff
        e['returned_minus_due_us'] = signed(e['returned_us_mod32'] - p['due'])
        p[n] = e
    if p['vm']['sequence']:
        assert p['vm']['returned_us_mod32'] == p['value']
    records.append(p)
header = {'seen': head[2], 'missed': head[3], 'vm_read_missing': head[4], 'early': head[5], 'over10': head[6], 'over20': head[20], 'vm_matched': head[10], 'late_vm_consistency_retries': head[11], 'late_ack_consistency_retries': head[12], 'runtime_clock_reads': head[23], 'first_late_records': head[25]}
result = {'scope': 'SDK counter LO-HI-LO and validity polling preserved; temporary R30c layout, not normal performance', 'header': header, 'records': records}
(r / 'counter-summary.json').write_text(json.dumps(result, indent=2)+'\n')
print(header)
for p in sorted([p for p in records if p['slot'] >= 16], key=lambda p:p['extra'], reverse=True)[:12]:
    print({'extra':p['extra'],'flags':p['flags'],'vm':{k:p['vm'][k] for k in ['duration_us','polls','retries','sequence','scope']},'ack':{k:p['ack'][k] for k in ['duration_us','polls','retries','sequence','scope','returned_minus_due_us']}})
