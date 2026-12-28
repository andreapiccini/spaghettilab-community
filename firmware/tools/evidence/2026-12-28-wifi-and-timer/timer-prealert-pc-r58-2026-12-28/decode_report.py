from pathlib import Path
import json
r = Path(__file__).resolve().parent
raw = json.loads((r / 'probe/trace-result.json').read_text())['sbb_native_timer_report']
assert len(raw) == 400 and raw[:2] == [39, 1]
head_fields = ['version', 'frozen', 'seen', 'missed', 'invalid', 'early', 'over10', 'over20', 'over40', 'over100', 'targetMatches', 'pcFlash', 'pcIram', 'pcOtherOrUnknown', 'firstValue', 'firstLateCount']
fields = ['extra', 'due', 'value', 'irqDue', 'irqPc', 'flags', 'phase', 'peerPc', 'registryBegin', 'registryEnd', 'pollBegin', 'pollEnd']
phase_names = {0: 'receive', 1: 'completion', 2: 'registry', 3: 'debug', 4: 'scheduler', 6: 'io_access', 7: 'meter_outer', 8: 'row_manager', 9: 'generator', 10: 'program_manager', 11: 'final', 12: 'heartbeat', 201: 'meter_capture', 202: 'meter_recorder', 203: 'meter_frequency', 204: 'meter_streams'}
header = dict(zip(head_fields, raw[:16]))
records = []
for slot in range(32):
    p = dict(zip(fields, raw[16+slot*12:28+slot*12]))
    if not p['value']:
        continue
    p['slot'] = slot
    p['class'] = 'first16_over10' if slot < 16 else 'highest16'
    p['phase_name'] = phase_names.get(p['phase'], 'unknown')
    p['elapsed_from_first_s'] = ((p['value']-header['firstValue']) & 0xffffffff)/1e6
    for name in ['registryBegin', 'registryEnd', 'pollBegin', 'pollEnd']:
        diff = (p[name]-p['due']) & 0xffffffff
        if diff >= 0x80000000:
            diff -= 0x100000000
        p[name+'_relative_due_us'] = diff
    p['registry_span_us'] = (p['registryEnd']-p['registryBegin']) & 0xffffffff
    p['poll_span_us'] = (p['pollEnd']-p['pollBegin']) & 0xffffffff
    records.append(p)
score = json.loads((r / 'mcu-score/result.json').read_text())
assert header['seen'] == score['timing']['samples'] and header['over10'] == score['timing']['over_10us'] and header['missed'] == 0
assert max(x['extra'] for x in records) == score['timing']['max_extra_us']
summary = {'scope': 'Saved frame PC at nominal prealert minus64us, nesting1only; otherwise0unknown. PC does not identify exclusive CPU cost or instruction executing at true deadline. Phase is later collector context. Original VMclock unchanged; all timings retained.', 'header':header, 'records':records}
(r/'prealert-pc-summary.json').write_text(json.dumps(summary,indent=2)+'\n')
print(header)
for p in sorted(records, key=lambda x:x['extra'], reverse=True)[:16]:
    print(p)
