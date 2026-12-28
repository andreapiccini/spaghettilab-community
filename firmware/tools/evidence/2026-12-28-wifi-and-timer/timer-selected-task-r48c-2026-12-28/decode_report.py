from pathlib import Path
import json
r = Path(__file__).resolve().parent
a = json.loads((r / 'probe/trace-result.json').read_text())['sbb_native_timer_report']
assert len(a) == 612 and a[:2] == [33, 1]
fields = ['begin', 'end', 'low', 'high', 'polls', 'retries', 'sequence', 'scope', 'callerBegin', 'callerEnd', 'callerPc']
def signed(value):
    value &= 0xffffffff
    return value - 0x100000000 if value >= 0x80000000 else value

def clock(words, due):
    v = dict(zip(fields, words))
    v['us'] = (((v['high'] << 32) | v['low']) >> 4) & 0xffffffff
    v['relative_due_us'] = signed(v['us'] - due)
    v['sdk_body_us'] = ((v['end'] - v['begin']) & 0xffffffff) / 240
    return v

identities = {a[13]: 'Runtime', a[14]: 'tiT/TCPIP', a[15]: 'Tmr Svc', a[16]: 'ipc1'}
identities.pop(0, None)
records = []
for slot in range(4):
    w = a[28 + slot * 146:28 + (slot + 1) * 146]
    if not w[0]:
        continue
    p = dict(zip(['extra', 'due', 'value', 'flags'], w[:4]))
    p['slot'] = slot
    p['vm'] = clock(w[4:15], p['due'])
    p['ack'] = clock(w[15:26], p['due'])
    p['history'] = [clock(w[26 + i * 11:37 + i * 11], p['due']) for i in range(10)]
    p['history_complete'] = all(x['sequence'] == p['vm']['sequence'] - i - 1 for i, x in enumerate(p['history']))
    p['selection_count_in_window'] = p['flags'] >> 8
    p['metadata_invalid'] = bool(p['flags'] & 2)
    p['selections'] = []
    for i in range(2):
        s = dict(zip(['begin', 'end', 'task', 'previous', 'sequence'], w[136 + i * 5:141 + i * 5]))
        if not s['sequence']:
            continue
        s['selected_name'] = identities.get(s['task'], 'unknown')
        s['previous_name'] = identities.get(s['previous'], 'unknown')
        s['same_task'] = s['task'] == s['previous']
        s['elapsed_us'] = ((s['end'] - s['begin']) & 0xffffffff) / 240
        for key in ['begin', 'end']:
            s[key + '_relative_due_bounds_us'] = [p['extra'] + signed(s[key] - p['vm']['end']) / 240, p['extra'] + 1 + signed(s[key] - p['vm']['begin']) / 240]
        p['selections'].append(s)
    records.append(p)
summary = {'scope': 'Diagnostic observer changes timing; durations are elapsed bounds, not exclusive CPU attribution', 'identities': {hex(k): v for k, v in identities.items()}, 'header': {'samples': a[2], 'missed': a[3], 'vm_missing': a[4], 'over10': a[6], 'counter_reads': a[23], 'hal_calls': a[25], 'hal_completions': a[26], 'completion_missing': a[17], 'metadata_races': a[27], 'task_switch_records': a[18]}, 'records': records}
assert a[25] == a[26] and a[17] == a[27] == 0
(r / 'selected-task-summary.json').write_text(json.dumps(summary, indent=2) + '\n')
print(summary['header'])
for p in records:
    print({k: p[k] for k in ['slot', 'extra', 'history_complete', 'metadata_invalid', 'selection_count_in_window', 'selections']})
