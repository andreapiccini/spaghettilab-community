from pathlib import Path
import json
r = Path(__file__).resolve().parent
a = json.loads((r / 'probe/trace-result.json').read_text())['sbb_native_timer_report']
assert len(a) == 666 and a[:2] == [36, 1]
head_fields = ['version', 'frozen', 'seen', 'missed', 'invalid', 'early', 'over10', 'over20', 'over40', 'over100', 'clockMatches', 'stageMatches', 'entryLate', 'executorLate', 'drainedLate', 'handoffLate', 'maxClockSpanCycles', 'maxEntryExecutorCycles', 'maxExecutorDrainCycles', 'maxDrainHandoffCycles', 'stageSequenceMismatch', 'stageOrderError', 'wideClockSpan', 'over80', 'firstValue', 'firstLateCount']
base_fields = ['extra', 'due', 'value', 'clockBefore', 'clockAfter', 'clockValue', 'peerPc', 'flags']
phase_names = {0: 'receive', 1: 'completion', 2: 'registry', 3: 'debug', 4: 'scheduler', 6: 'io_access', 7: 'meter_outer', 8: 'row_manager', 9: 'generator', 10: 'program_manager', 11: 'final', 12: 'heartbeat', 201: 'meter_capture', 202: 'meter_recorder', 203: 'meter_frequency', 204: 'meter_streams'}
stage_names = ['entry', 'executor', 'drained', 'handoff']
def signed(value):
    value &= 0xffffffff
    return value - 0x100000000 if value >= 0x80000000 else value

def bounds(p, cycles):
    return [p['extra'] + signed(cycles - p['clockAfter']) / 240, p['extra'] + 1 + signed(cycles - p['clockBefore']) / 240]

header = dict(zip(head_fields, a[:26]))
records = []
for slot in range(32):
    w = a[26 + slot * 20:46 + slot * 20]
    if w[2] == 0:
        continue
    p = dict(zip(base_fields, w[:8]))
    p['slot'] = slot
    p['class'] = 'first16_over10' if slot < 16 else 'highest16'
    p['waitSequence'] = w[16]
    p['phase'] = w[17]
    p['phase_name'] = phase_names.get(w[17], 'unknown')
    p['clock_span_us'] = ((p['clockAfter'] - p['clockBefore']) & 0xffffffff) / 240
    p['stages'] = {name: {'cycles': w[8+i], 'sequence': w[12+i], 'relative_due_bounds_us': bounds(p, w[8+i])} for i, name in enumerate(stage_names)}
    p['sequence_matches'] = p['waitSequence'] != 0 and all(w[12+i] == p['waitSequence'] for i in range(4))
    p['stage_gaps_us'] = {stage_names[i-1] + '_to_' + stage_names[i]: signed(w[8+i] - w[8+i-1]) / 240 for i in range(1,4)}
    p['handoff_to_vm_bounds_us'] = [signed(p['clockBefore'] - w[11]) / 240, signed(p['clockAfter'] - w[11]) / 240]
    p['last_observer_call'] = {'begin': w[18], 'end': w[19], 'span_us': signed(w[19] - w[18]) / 240, 'begin_relative_due_bounds_us': bounds(p, w[18]), 'end_relative_due_bounds_us': bounds(p, w[19])}
    records.append(p)
assert header['missed'] == 0
score = json.loads((r / 'mcu-score/result.json').read_text())
assert header['seen'] == score['timing']['samples'] and header['over10'] == score['timing']['over_10us']
assert max(p['extra'] for p in records) == score['timing']['max_extra_us']
summary = {'scope': 'Diagnostic stage/caller brackets onR50, current waitIDs, 1us quantization, original time_now provider. Service phases do not prove exclusive CPU cost; IRQ/cache can extend a stage. Bracketed NativePoll call includes its lookup/cold fetch; timings retained with metadataflags.', 'header': header, 'records': records}
(r / 'admission-summary.json').write_text(json.dumps(summary, indent=2) + '\n')
print(header)
for p in sorted(records, key=lambda x: x['extra'], reverse=True)[:12]:
    print({'slot':p['slot'],'extra':p['extra'],'flags':p['flags'],'phase':p['phase_name'],'stages_relative_due_us':{n:v['relative_due_bounds_us'] for n,v in p['stages'].items()},'gaps_us':p['stage_gaps_us'],'observer':p['last_observer_call']})
