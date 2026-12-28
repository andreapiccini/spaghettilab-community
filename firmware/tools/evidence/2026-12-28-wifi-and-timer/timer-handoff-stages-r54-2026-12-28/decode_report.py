from pathlib import Path
import json
r = Path(__file__).resolve().parent
a = json.loads((r / 'probe/trace-result.json').read_text())['sbb_native_timer_report']
assert len(a) == 538 and a[:2] == [35, 1]
head_fields = ['version', 'frozen', 'seen', 'missed', 'invalid', 'early', 'over10', 'over20', 'over40', 'over100', 'clockMatches', 'stageMatches', 'handoffDefinitelyLate', 'ackDefinitelyOver2', 'ackWakeOver2', 'wakeVmOver2', 'maxClockSpanCycles', 'maxAckWakeCycles', 'maxWakeVmCycles', 'over80', 'stageSequenceMismatch', 'stageOrderError', 'wideClockSpan', 'reserved', 'firstValue', 'firstLateCount']
fields = ['extra', 'due', 'value', 'clockBefore', 'clockAfter', 'clockValue', 'peerPc', 'flags', 'handoffCycles', 'ackCycles', 'wakeCycles', 'handoffSequence', 'ackSequence', 'wakeSequence', 'waitSequence', 'phase']
phase_names = {0: 'receive', 1: 'completion', 2: 'registry', 3: 'debug', 4: 'scheduler', 6: 'io_access', 7: 'meter_outer', 8: 'row_manager', 9: 'generator', 10: 'program_manager', 11: 'final', 12: 'heartbeat', 201: 'meter_capture', 202: 'meter_recorder', 203: 'meter_frequency', 204: 'meter_streams'}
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
    p['phase_name'] = phase_names.get(p['phase'], 'unknown')
    p['clock_span_us'] = ((p['clockAfter'] - p['clockBefore']) & 0xffffffff) / 240
    p['sequence_matches'] = p['waitSequence'] != 0 and all(p[x] == p['waitSequence'] for x in ['handoffSequence', 'ackSequence', 'wakeSequence'])
    for key in ['handoffCycles', 'ackCycles', 'wakeCycles']:
        p[key + '_relative_due_bounds_us'] = [p['extra'] + signed(p[key] - p['clockAfter']) / 240, p['extra'] + 1 + signed(p[key] - p['clockBefore']) / 240]
    p['ack_to_wake_us'] = signed(p['wakeCycles'] - p['ackCycles']) / 240
    p['wake_to_vm_read_bounds_us'] = [signed(p['clockBefore'] - p['wakeCycles']) / 240, signed(p['clockAfter'] - p['wakeCycles']) / 240]
    records.append(p)
assert header['missed'] == 0
score = json.loads((r / 'mcu-score/result.json').read_text())
assert header['seen'] == score['timing']['samples'] and header['over10'] == score['timing']['over_10us']
assert max(p['extra'] for p in records) == score['timing']['max_extra_us']
summary = {'scope': 'Diagnostic stage brackets on R50, current wait IDs, 1us quantization, original time_now provider. Service phase names do not prove exclusive CPU cost; IRQ/cache can extend a stage. Timings with metadata flags retained.', 'header': header, 'records': records}
(r / 'handoff-summary.json').write_text(json.dumps(summary, indent=2) + '\n')
print(header)
for p in sorted(records, key=lambda x: x['extra'], reverse=True)[:12]:
    print({k: p[k] for k in ['slot', 'extra', 'flags', 'phase_name', 'sequence_matches', 'handoffCycles_relative_due_bounds_us', 'ackCycles_relative_due_bounds_us', 'ack_to_wake_us', 'wake_to_vm_read_bounds_us']})
