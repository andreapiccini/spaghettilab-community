import json
from pathlib import Path
r = Path(__file__).resolve().parent
c = EXISTING_CLIENT
hello = c.hello()
assert hello.unique_id == 30962499065124
status = c.status()
rows = c.read_rows()
boot = int.from_bytes(c.read_setting(2), 'little')
assert status['program_state'] == 0 and not status['running']
assert len(rows) == 16 and all(x['mode'] == 0 and x['state'] == 0 and x['last_error'] == 0 for x in rows)
v = {'completed': True, 'uid': str(hello.unique_id), 'boot': boot, 'status': status, 'rows': rows, 'radio': c.radio_control('status'), 'scope': 'Read-only existing exclusive USB session; no reset, flash, Start or output change'}
(r / 'result.json').write_text(json.dumps(v, indent=2) + '\n')
print({'preflight': True, 'boot': boot, 'uid': str(hello.unique_id)}, flush=True)
