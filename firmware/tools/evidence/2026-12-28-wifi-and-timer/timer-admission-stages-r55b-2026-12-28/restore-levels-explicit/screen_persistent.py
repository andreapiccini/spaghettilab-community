import json
from pathlib import Path
r = Path(__file__).resolve().parent
c = EXISTING_CLIENT
v = {'completed': False, 'scope': 'Restore known original all-INFO bench level vector after board reboot; preserve before values and archive/counters'}
try:
    levels = c.read_setting(0x30)
    v['before'] = list(levels)
    v['status'] = c.status()
    v['boot'] = int.from_bytes(c.read_setting(2), 'little')
    assert len(levels) == 32 and all(x <= 3 for x in levels)
    assert v['status']['program_state'] == 0 and not v['status']['running']
    c.request('set_log_levels', levels=bytes([2] * 32))
    v['after'] = list(c.read_setting(0x30))
    assert v['after'] == [2] * 32
    v['completed'] = True
finally:
    (r / 'result.json').write_text(json.dumps(v, indent=2) + '\n')
print({'levels_restored': v['completed'], 'before':v['before'],'after':v['after']}, flush=True)
