import json
from pathlib import Path
r = Path(__file__).resolve().parent
c = EXISTING_CLIENT
hello = c.hello()
assert hello.unique_id == 30962499065124
v = {'uid': str(hello.unique_id), 'status': c.status(), 'boot': int.from_bytes(c.read_setting(2), 'little'), 'crash': int.from_bytes(c.read_setting(3), 'little'), 'radio': c.radio_control('status')}
try:
    box = c.black_box()
    raw = box.pop('data')
    box['data_hex'] = raw.hex()
    v['black_box'] = box
except RuntimeError as err:
    v['black_box_error'] = str(err)
(r / 'result.json').write_text(json.dumps(v, indent=2) + '\n')
print({k:v[k] for k in ['uid','status','boot','crash']}, flush=True)
print({k:x for k,x in v.get('black_box',{}).items() if k != 'data_hex'}, flush=True)
