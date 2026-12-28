import json
from pathlib import Path
r = Path(__file__).resolve().parent
c = EXISTING_CLIENT
levels = c.read_setting(0x30)
assert levels[:31] == bytes([2] * 31) and levels[31] in (2, 3)
assert c.status()['program_state'] == 0
c.request('set_log_levels', levels=bytes([2] * 32))
after = c.read_setting(0x30)
assert after == bytes([2] * 32)
(r / 'result.json').write_text(json.dumps({'completed': True, 'before': list(levels), 'after': list(after), 'scope': 'Restore exact original bench INFO levels after failed screen left source31 atWARN; no counters/archive/outputs changed'}, indent=2) + '\n')
print({'original_info_levels_restored': True}, flush=True)
