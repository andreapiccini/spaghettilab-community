from pathlib import Path
import hashlib
import json
import struct
import time

r = Path(__file__).resolve().parent
w = r.parent.parent
c = EXISTING_CLIENT
proof = json.loads((r.parent / 'candidate-install/result.json').read_text())
assert proof['completed'] and proof['sdk_confirmation_observed']
assert str(c.hello().unique_id) == '30962499065124'
assert c.status()['program_state'] == 0
assert not c.radio_control('status')['enabled']
assert all(x['mode'] == 0 and x['state'] == 0 and not x['last_error'] for x in c.read_rows())
assert c.read_setting(0x30) == bytes([2] * 32)
log = Path(SESSION_LOG_PATH)
offset = log.stat().st_size
v = {'completed': False, 'scope': 'Physical short Start/Stop calibration; independent full60s campaign follows without filtering', 'image_sha256': proof['image_sha256']}
try:
    c.load(w / 'timer-phase-mcu-score-2026-12-27/phase_score.sbp')
    c.request('start', timeout=12)
    untilStarted = time.monotonic() + 0.1
    while time.monotonic() < untilStarted:
        c.keepalive()
        c.receive()
    c.request('stop', timeout=12)
    c.request('delete', confirm=True, timeout=12)
    until = time.monotonic() + 15
    while True:
        raw = log.read_bytes()[offset:]
        assert len(raw) % 16 == 0
        words = {}
        collecting = False
        for stamp, code, source, level, index, value in struct.iter_unpack('<IHBBii', raw):
            if code == 0xCE71 and source == 20:
                if index == 0 and value == 16:
                    collecting = True
                    words = {}
                if not collecting:
                    continue
                assert 0 <= index < 506
                value &= 0xffffffff
                if index in words:
                    assert words[index] == value
                words[index] = value
        if len(words) == 506:
            data = [words[i] for i in range(506)]
            v['words'] = data
            assert data[:2] == [16, 1]
            assert data[15] == 0x1ff0460 and data[16] == 1
            v['first_wall_stall_cycles'] = data[17:20]
            v['repeat_wall_stall_cycles'] = data[20:23]
            v['raw_sha256'] = hashlib.sha256(raw).hexdigest()
            assert data[18] > 0 and data[19] > 0 and data[22] > 0, 'No positive hardware-counter calibration'
            v['completed'] = True
            break
        assert time.monotonic() < until, f'Calibration report incomplete {len(words)}/506'
        c.keepalive()
        c.receive()
finally:
    (r / 'result.json').write_text(json.dumps(v, indent=2) + '\n')
print({'calibration': 'PASS', 'first': data[17:20], 'repeat': data[20:23]}, flush=True)
