"""Bound post-timestamp reader effects; never equate I_STALL_ALL with cache misses."""
import json
from pathlib import Path

root = Path(__file__).resolve().parent
raw = json.loads((root / 'probe/trace-result.json').read_text())['sbb_native_timer_report']
score = json.loads((root / 'mcu-score/result.json').read_text())
assert len(raw) == 416 and raw[:2] == [44, 1]
assert raw[2] == score['timing']['samples'] and raw[9] == score['timing']['sum_extra_us']
assert raw[3] == raw[4] == 0 and raw[5] == score['timing']['over_10us']
assert raw[7] == score['timing']['max_extra_us']
assert raw[10] == 240 and raw[23] == 1
assert raw[11:14] == [0x01ff0400, 0x00010000, 1]
assert raw[19] + raw[22] > 0
fields = ['extra', 'due', 'value', 'irqStamp', 'wallCycles', 'normalCycles',
          'instructionStalls', 'readerTailCyclesBound', 'flags', 'endpointCycles',
          'irqCycles', 'snapshotCycles']
rows = []
for index in range(32):
    p = dict(zip(fields, raw[32 + index * 12:44 + index * 12]))
    if not p['value']:
        continue
    assert p['flags'] == 0
    assert (p['value'] - p['due']) & 0xffffffff == p['extra']
    assert (p['endpointCycles'] - p['irqCycles']) & 0xffffffff == p['wallCycles']
    assert p['irqStamp'] == p['irqCycles']
    p['slot'] = index
    wall_upper = p['wallCycles'] / 240
    tail = p['readerTailCyclesBound'] / 240
    wall_lower = max(0, wall_upper - tail)
    normal_lower = max(0, (p['normalCycles'] - p['readerTailCyclesBound']) / 240)
    normal_upper = min(wall_upper, p['normalCycles'] / 240)
    stall_lower = max(0, (p['instructionStalls'] - p['readerTailCyclesBound']) / 240)
    stall_upper = min(normal_upper, p['instructionStalls'] / 240)
    masked_lower = max(0, wall_lower - normal_upper)
    masked_upper = max(0, wall_upper - normal_lower)
    other_lower = max(0, normal_lower - stall_upper)
    other_upper = max(0, normal_upper - stall_lower)
    before_due_upper = max(0, wall_upper - p['extra'] + 1)
    p['interval_bounds_us'] = dict(
        total=[wall_lower, wall_upper],
        level0_instruction_stalls=[stall_lower, stall_upper],
        above_level0_irq_or_critical=[masked_lower, masked_upper],
        other_level0=[other_lower, other_upper],
        post_timestamp_reader_bound=tail,
        time_available_before_deadline_upper=before_due_upper,
    )
    # Any class larger than the entire pre-deadline budget necessarily spills
    # after due. This does not guess the ordering of overlapping observations.
    p['unavoidable_after_due_lower_us'] = {
        'level0_instruction_stalls': max(0, stall_lower - before_due_upper),
        'above_level0_irq_or_critical': max(0, masked_lower - before_due_upper),
        'other_level0': max(0, other_lower - before_due_upper),
    }
    rows.append(p)
assert max(p['extra'] for p in rows) == score['timing']['max_extra_us']
result = dict(
    scope='Core1 level0 I_STALL_ALL vs above-level0 intervals on Flow+R50 diagnostic. '
          'Bounds remove all measured/bounded post-time_now effects. Not cache-miss-only, '
          'not exclusive VM CPU, not a proof of an individual interrupt or function.',
    header=dict(version=raw[0], frozen=raw[1], seen=raw[2], invalid=raw[3], early=raw[4],
                over10=raw[5], over20=raw[6], maximum=raw[7], repeated_clocks=raw[8],
                sum_extra=raw[9], cpu_mhz=raw[10], pm0_control=raw[11], pm1_control=raw[12],
                pm_enabled=raw[13], owner_context=raw[14], other_context_clocks=raw[15],
                initial_irq_stamp=raw[16], calibration=[raw[17:20], raw[20:23]],
                core=raw[23], reader_tail_bound_max_us=raw[25] / 240),
    timing=score['timing'], records=rows,
)
(root / 'stall-partition-summary.json').write_text(json.dumps(result, indent=2) + '\n')
print(result['header'])
for p in rows[:8]:
    print({k: p[k] for k in ('extra', 'interval_bounds_us', 'unavoidable_after_due_lower_us')})
