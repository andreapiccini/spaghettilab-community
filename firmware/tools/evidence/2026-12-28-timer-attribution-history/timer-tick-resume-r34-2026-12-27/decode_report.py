from pathlib import Path
import json
r = Path(__file__).resolve().parent
raw = json.loads((r / 'probe/trace-result.json').read_text())
a = raw['sbb_native_timer_report']
assert len(a) == 604 and a[:2] == [19, 1]
names = ['version', 'frozen', 'seen', 'missed', 'invalid', 'early', 'over10', 'over40', 'over80', 'over100', 'clockMatches', 'allOverlap', 'lateOverlap', 'clockSpanOver2', 'maxClockSpan', 'allNear', 'lateNear', 'late20Overlap', 'late20Near', 'maxTickSpan', 'late20', 'tornCopies', 'source', 'registrations', 'firstValue', 'firstLateCount', 'lateInvalid', 'late20Invalid']
header = dict(zip(names, a[:28]))
fields = ['extra', 'due', 'value', 'clockBefore', 'clockAfter', 'clockValue', 'peerPc', 'flags', 'tickBegin', 'tickEnd', 'tickSequence', 'tickSpan', 'dueCycles', 'overlaps', 'nearTick', 'tickPc', 'readyDue', 'readyCycles']
def signed(v):
    v &= 0xffffffff
    return v - (1 << 32) if v >= 1 << 31 else v
records = []
for i in range(32):
    p = dict(zip(fields, a[28 + i * 18:28 + (i + 1) * 18]))
    p['selection'] = 'first16over10' if i < 16 else 'top16'
    p['slot'] = i
    if not p['extra']:
        continue
    for n in ['tickBegin', 'tickEnd', 'clockBefore', 'clockAfter', 'readyCycles']:
        p[n + '_minus_due_us'] = signed(p[n] - p['dueCycles']) / 240
    p['tick_handler_us'] = p['tickSpan'] / 240
    p['clock_bracket_us'] = ((p['clockAfter'] - p['clockBefore']) & 0xffffffff) / 240
    records.append(p)
result = {'scope': 'Full tick callback interval only, excludes vector prologue/epilogue and task restore; proximity alone is not causation', 'header': header, 'records': records}
(r / 'full-tick-summary.json').write_text(json.dumps(result, indent=2) + '\n')
print(header)
for p in sorted([p for p in records if p['slot'] >= 16], key=lambda p:p['extra'], reverse=True)[:6]:
    print({k:p[k] for k in ['extra', 'flags', 'tick_handler_us', 'tickBegin_minus_due_us', 'tickEnd_minus_due_us', 'clock_bracket_us']})
