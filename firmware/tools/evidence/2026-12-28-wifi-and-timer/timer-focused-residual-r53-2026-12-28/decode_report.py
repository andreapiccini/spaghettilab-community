from pathlib import Path
import json
r = Path(__file__).resolve().parent
a = json.loads((r / 'probe/trace-result.json').read_text())['sbb_native_timer_report']
assert len(a) == 538 and a[:2] == [34, 1]
head_fields = ['version', 'frozen', 'seen', 'missed', 'invalid', 'early', 'over10', 'over40', 'over80', 'over100', 'clockMatches', 'guaranteedOverlap', 'lateGuaranteedOverlap', 'clockSpanOver2', 'maxClockSpanCycles', 'nearTick', 'lateNearTick', 'late20Guaranteed', 'late20Near', 'maxTickSpanCycles', 'late20', 'tornCopies', 'source', 'registrations', 'firstValue', 'firstLateCount']
fields = ['extra', 'due', 'value', 'clockBefore', 'clockAfter', 'clockValue', 'peerPc', 'flags', 'tickBegin', 'tickEnd', 'tickSequence', 'tickSpan', 'dueCyclesMidpointLegacy', 'overlapClass', 'nearTick', 'reserved']
def signed(value):
    value &= 0xffffffff
    return value - 0x100000000 if value >= 0x80000000 else value
header = dict(zip(head_fields, a[:26]))
records = []
for slot in range(32):
    p = dict(zip(fields, a[26 + slot * 16:42 + slot * 16]))
    if p['value'] == 0:
        continue
    p['slot'] = slot
    p['class'] = 'first16_over10' if slot < 16 else 'highest16'
    p['clock_span_us'] = ((p['clockAfter'] - p['clockBefore']) & 0xffffffff) / 240
    p['tick_span_us'] = p['tickSpan'] / 240
    p['clock_matches'] = p['clockValue'] == p['value']
    for key in ['tickBegin', 'tickEnd']:
        p[key + '_relative_due_bounds_us'] = [p['extra'] + signed(p[key] - p['clockAfter']) / 240, p['extra'] + 1 + signed(p[key] - p['clockBefore']) / 240]
    p['tick_end_to_clock_before_us'] = signed(p['clockBefore'] - p['tickEnd']) / 240
    records.append(p)
assert header['registrations'] == 1 and header['missed'] == 0
score = json.loads((r / 'mcu-score/result.json').read_text())
assert header['seen'] == score['timing']['samples'] and header['over10'] == score['timing']['over_10us']
assert max(p['extra'] for p in records) == score['timing']['max_extra_us']
summary = {'scope': 'Diagnostic only, original full SysTick C handler called once. CCOUNT brackets and1us clock quantization; no exclusive CPU or assembly-return attribution. Timings include invalid metadata samples. Classification2 guaranteed,1 possible,0 no observed overlap.', 'header': header, 'records': records}
(r / 'correlation-summary.json').write_text(json.dumps(summary, indent=2) + '\n')
print(header)
for p in sorted(records, key=lambda x: x['extra'], reverse=True)[:12]:
    print({k: p[k] for k in ['slot', 'extra', 'flags', 'overlapClass', 'nearTick', 'clock_span_us', 'tick_span_us', 'tickBegin_relative_due_bounds_us', 'tickEnd_relative_due_bounds_us', 'tick_end_to_clock_before_us']})
