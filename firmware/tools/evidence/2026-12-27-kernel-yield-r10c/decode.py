import json
from pathlib import Path
import sys

root = Path(sys.argv[1])
raw = json.loads((root / 'probe/trace-result.json').read_text())
physical = json.loads((root / 'mcu-score/result.json').read_text())
words = raw['sbb_native_timer_report']
assert raw['completed'] and raw['core_halt_used'] is False and len(words) == 625
keys = ['version', 'frozen', 'seen', 'unmatched', 'invalid', 'early', 'over10', 'over40', 'over80', 'over100', 'all_tick_within40', 'late_tick_within40', 'late_tick_other', 'clock_span_over2', 'max_clock_span_cycles', 'late_tick_before_due', 'late_tick_after_due', 'late_tick_ambiguous', 'max_kernel_span_cycles', 'persist_start', 'persist_end', 'persist_sequence', 'runtime_priority', 'timer_priority', 'timer_affinity']
header = dict(zip(keys, words[:25]))
assert header['version'] == 5 and header['frozen'] == 1
assert header['seen'] == physical['timing']['samples']
for a,b in [('early','early_count'),('over10','over_10us'),('over80','over_80us'),('over100','over_100us')]:
    assert header[a] == physical['timing'][b]
assert header['late_tick_within40'] + header['late_tick_other'] == header['over10']
labels = {0:'receive',1:'route/IRQ',2:'Registry',3:'debug',4:'Scheduler',6:'I/O',7:'Meter',8:'Generator',9:'Rows',10:'ProgramManager',11:'tail',12:'prefix',13:'deadline checkpoint'}
result = {'header':header, 'scope':'Version5: original Core1 kernel routine begin/end, not GPTimer IRQ or whole ISR; readyCycles is BEFORE clock, valueCycles AFTER clock. Tick relative value has clock bracket plus1us uncertainty. Inclusive intervals not exclusive ISR CPU cost.', 'peaks':[]}
for index in range(8):
    part = words[25+index*75:25+(index+1)*75]
    peak = dict(zip(['extra','due','value','value_cycles','tick_cycles','tick_phase','before_clock_cycles','count','flags','kernel_end_cycles','kernel_yield'], part[:11]))
    assert peak['count'] <= 32
    cycle = peak['value_cycles']
    relative = lambda value: peak['extra'] - ((cycle-value)&0xffffffff)/240
    peak['clock_span_us'] = ((cycle-peak['before_clock_cycles'])&0xffffffff)/240
    peak['tick_relative_us'] = relative(peak['tick_cycles'])
    peak['tick_relative_uncertainty_us'] = peak['clock_span_us'] + 1
    marks = [part[11+2*i:13+2*i] for i in range(peak['count'])]
    phase = peak['tick_phase']
    begin = peak['tick_cycles']
    segments = []
    for next_phase, end in marks + [[0, cycle]]:
        start_rel,end_rel = relative(begin),relative(end)
        if peak['flags'] == 0:
            assert end_rel >= start_rel and end_rel <= peak['extra'] + .01
        segments.append({'phase':phase,'name':labels.get(phase,str(phase)),'start_us':start_rel,'end_us':end_rel,'wall_us':end_rel-start_rel})
        phase,begin = next_phase,end
    peak['kernel_span_us'] = ((peak['kernel_end_cycles']-peak['tick_cycles'])&0xffffffff)/240
    peak['kernel_end_relative_us'] = relative(peak['kernel_end_cycles'])
    peak['kernel_to_clock_us'] = ((peak['before_clock_cycles']-peak['kernel_end_cycles'])&0xffffffff)/240
    signed = lambda value: (value + 0x80000000) % 0x100000000 - 0x80000000
    peak['persist_start_relative_us'] = signed(header['persist_start']-peak['due'])
    peak['persist_end_relative_us'] = signed(header['persist_end']-peak['due'])
    peak['persist_overlap'] = header['persist_sequence'] not in (0,0xffffffff) and max(0,peak['persist_start_relative_us']) <= min(peak['extra'],peak['persist_end_relative_us'])
    peak['segments'] = segments
    result['peaks'].append(peak)
assert result['peaks'][0]['extra'] == physical['timing']['max_extra_us']
(root / 'kernel-summary.json').write_text(json.dumps(result,indent=2)+'\n')
print(header)
print('persist duration us', (header['persist_end']-header['persist_start'])&0xffffffff)
for p in result['peaks']:
    print('extra',p['extra'],'flags',p['flags'],'tick',round(p['tick_relative_us'],2),'bracket',round(p['clock_span_us'],3),'kernel_us',round(p['kernel_span_us'],3),'yield',p['kernel_yield'],'after_kernel',round(p['kernel_to_clock_us'],3),'persist_overlap',p['persist_overlap'],'persist_window',[p['persist_start_relative_us'],p['persist_end_relative_us']],'phase',labels.get(p['tick_phase'],p['tick_phase']),[(x['name'],round(x['wall_us'],2)) for x in p['segments']])
