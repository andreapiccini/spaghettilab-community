import json
from pathlib import Path
import sys

root = Path(sys.argv[1])
raw = json.loads((root / 'probe/trace-result.json').read_text())
physical = json.loads((root / 'mcu-score/result.json').read_text())
words = raw['sbb_native_timer_report']
assert raw['completed'] and raw['core_halt_used'] is False and len(words) == 602
keys = ['version', 'frozen', 'seen', 'unmatched', 'invalid', 'early', 'over10', 'over40', 'over80', 'over100', 'all_tick_within40', 'late_tick_within40', 'late_tick_other', 'clock_span_over2', 'max_clock_span_cycles', 'late_tick_before_due', 'late_tick_after_due', 'late_tick_ambiguous']
header = dict(zip(keys, words[:18]))
assert header['version'] == 3 and header['frozen'] == 1
assert header['seen'] == physical['timing']['samples']
for a,b in [('early','early_count'),('over10','over_10us'),('over80','over_80us'),('over100','over_100us')]:
    assert header[a] == physical['timing'][b]
assert header['late_tick_within40'] + header['late_tick_other'] == header['over10']
labels = {0:'receive',1:'route/IRQ',2:'Registry',3:'debug',4:'Scheduler',6:'I/O',7:'Meter',8:'Generator',9:'Rows',10:'ProgramManager',11:'tail',12:'prefix',13:'deadline checkpoint'}
result = {'header':header, 'scope':'Version3: tick hook inside Core1 ISR before kernel work, not GPTimer IRQ; readyCycles is BEFORE clock, valueCycles AFTER clock. Tick relative value has clock bracket plus1us uncertainty. Inclusive intervals not exclusive ISR CPU cost.', 'peaks':[]}
for index in range(8):
    part = words[18+index*73:18+(index+1)*73]
    peak = dict(zip(['extra','due','value','value_cycles','tick_cycles','tick_phase','before_clock_cycles','count','flags'], part[:9]))
    assert peak['count'] <= 32
    cycle = peak['value_cycles']
    relative = lambda value: peak['extra'] - ((cycle-value)&0xffffffff)/240
    peak['clock_span_us'] = ((cycle-peak['before_clock_cycles'])&0xffffffff)/240
    peak['tick_relative_us'] = relative(peak['tick_cycles'])
    peak['tick_relative_uncertainty_us'] = peak['clock_span_us'] + 1
    marks = [part[9+2*i:11+2*i] for i in range(peak['count'])]
    phase = peak['tick_phase']
    begin = peak['tick_cycles']
    segments = []
    for next_phase, end in marks + [[0, cycle]]:
        start_rel,end_rel = relative(begin),relative(end)
        if peak['flags'] == 0:
            assert end_rel >= start_rel and end_rel <= peak['extra'] + .01
        segments.append({'phase':phase,'name':labels.get(phase,str(phase)),'start_us':start_rel,'end_us':end_rel,'wall_us':end_rel-start_rel})
        phase,begin = next_phase,end
    peak['segments'] = segments
    result['peaks'].append(peak)
assert result['peaks'][0]['extra'] == physical['timing']['max_extra_us']
(root / 'tick-summary.json').write_text(json.dumps(result,indent=2)+'\n')
print(header)
for p in result['peaks']:
    print('extra',p['extra'],'flags',p['flags'],'tick',round(p['tick_relative_us'],2),'bracket',round(p['clock_span_us'],3),'phase',labels.get(p['tick_phase'],p['tick_phase']),[(x['name'],round(x['wall_us'],2)) for x in p['segments']])
