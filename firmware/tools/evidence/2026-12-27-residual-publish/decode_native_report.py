import json
from pathlib import Path
import sys

labels = {201:"capture round",202:"recorder round",203:"frequency round",204:"stream processing",601:"I/O pulse round",602:"I/O pending notifications", 0: 'Runtime receive', 1: 'route/completions/IRQ', 2: 'Registry', 3: 'debug entry/idle', 4: 'scheduler ordinary', 6: 'I/O', 7: 'Meter', 8: 'Generator', 9: 'Rows', 10: 'ProgramManager', 11: 'tail', 12: 'prefix/heartbeat/refresh/wait', 13: 'deadline checkpoint', 301: 'debug Flow epoch', 302: 'debug Bus epoch', 303: 'debug VM epoch/lifecycle', 304: 'debug command receive', 305: 'debug reply', 306: 'watchpoint round', 307: 'debug notices'}
labels.update({401:'Scheduler command drain',402:'Scheduler refresh',403:'Scheduler admission',404:'Scheduler wake/urgent',405:'ordinary VM fragment',406:'turn accounting',407:'commands after fragment',408:'rearm and urgent checkpoint',410:'round accounting',501:'publish owner validation',502:'publish instance resolution',503:'publish request',504:'publish exit'})
labels.update({601:'publish validation',602:'publish value commit',603:'publish subscriber delivery',604:'publish quality propagation',605:'publish unlock entry',606:'publish after unlock',607:'publish local callbacks',608:'publish remote callbacks',609:'publish wake recipients',610:'prepared admission and lock',611:'prepared topic lookup',612:'prepared scan entry',615:'prepared full commit'})
labels.update({620+i:'prepared block '+str(i) for i in range(8)})
root = Path(sys.argv[1])
raw = json.loads((root / 'probe/trace-result.json').read_text())
physical = json.loads((root / 'mcu-score/result.json').read_text())
words = raw['sbb_native_timer_report']
assert raw['completed'] and (raw.get('core_halt_used') is False or raw.get('cores_resumed')) and len(words) == 594
header = dict(zip(['version', 'frozen', 'seen', 'unmatched', 'invalid', 'early', 'over10', 'over40', 'over80', 'over100'], words[:10]))
assert header['version'] == header['frozen'] == 1
assert header['seen'] == physical['timing']['samples']
for a,b in [('early','early_count'),('over10','over_10us'),('over80','over_80us'),('over100','over_100us')]:
    assert header[a] == physical['timing'][b]
result = {'header': header, 'scope': 'Same-event callback/phase/ready/clock; wall time includes interruptions, cache stalls and probe cost. Original placements retained. Does not reconstruct a historical normal-image event.', 'peaks': []}
for index in range(8):
    part = words[10+index*73:10+(index+1)*73]
    peak = dict(zip(['extra','due','value','value_cycles','irq_cycles','irq_phase','ready_cycles','count','flags'], part[:9]))
    assert peak['count'] <= 32
    value_cycles = peak['value_cycles']
    relative = lambda cycle: peak['extra'] - ((value_cycles-cycle)&0xffffffff)/240
    peak['irq_relative_us'] = relative(peak['irq_cycles'])
    peak['ready_relative_us'] = relative(peak['ready_cycles'])
    peak['ready_to_value_us'] = ((value_cycles-peak['ready_cycles'])&0xffffffff)/240
    marks = [part[9+2*i:11+2*i] for i in range(peak['count'])]
    phase = peak['irq_phase']
    begin = peak['irq_cycles']
    segments = []
    for next_phase, end in marks + [[0, value_cycles]]:
        start_rel = relative(begin)
        end_rel = relative(end)
        if peak['flags'] == 0:
            assert end_rel >= start_rel and end_rel <= peak['extra'] + .01
        segments.append({'phase': phase, 'name': labels.get(phase,str(phase)), 'start_us':start_rel,'end_us':end_rel,'wall_us':end_rel-start_rel,'after_due_us':max(0,end_rel-max(0,start_rel))})
        phase = next_phase
        begin = end
    peak['segments'] = segments
    peak['largest_late_segments'] = sorted(segments,key=lambda p:p['after_due_us'],reverse=True)[:3]
    result['peaks'].append(peak)
assert result['peaks'][0]['extra'] == physical['timing']['max_extra_us']
(root / 'native-summary.json').write_text(json.dumps(result,indent=2)+'\n')
print(header)
for peak in result['peaks']:
    print('extra',peak['extra'],'flags',peak['flags'],'callback',round(peak['irq_relative_us'],2),'ready->clock',round(peak['ready_to_value_us'],2),[(x['name'],round(x['after_due_us'],2)) for x in peak['largest_late_segments']])
