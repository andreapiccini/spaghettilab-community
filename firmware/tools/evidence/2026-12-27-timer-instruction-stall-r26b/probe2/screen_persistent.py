from pathlib import Path
import hashlib
import json
import struct
import re
import time

r = Path(__file__).resolve().parent
c = EXISTING_CLIENT
out = r / 'trace-result.json'
assert not out.exists()
proof = json.loads((r.parent / 'candidate-install/result.json').read_text())
score = json.loads((r.parent / 'mcu-score/result.json').read_text())
assert proof['completed'] and proof['sdk_confirmation_observed']
assert score['completed'] and score['cleanup_completed']
assert c.status()['program_state'] == 0
assert not c.radio_control('status')['enabled']
assert all(x['mode'] == 0 and x['state'] == 0 and not x['last_error'] for x in c.read_rows())
assert c.read_setting(0x30) == bytes([2] * 32)
sourceHeader = r.parent.parent / 'cpu-diagnostic-counters/firmware/lib/generated/include/system_tables.h'
sourceId = int(re.search(r'LOG_SOURCE_SCHEDULER\s*=\s*(0x[0-9A-Fa-f]+|[0-9]+)', sourceHeader.read_text())[1], 0)
logPath = Path(SESSION_LOG_PATH)
offset = json.loads((r.parent / 'mcu-score/raw-log-offset.json').read_text())['offset']
v = {'completed': False, 'scope': 'Read complete frozen Flash phase and kernel and task selection version16 report through existing authenticated Flow log stream after Stop/Delete/radioOFF; no JTAG or core halt', 'debugger_connected': False, 'core_halt_used': False, 'report_epoch_filter': 'Log time_ms converted to microseconds; only frozen report emitted after MCU campaign end. No VM timing sample filtered', 'transport': 'existing_log_records', 'image_identity_method': 'Exact OTA image receipt plus SDK confirmation and Hello before physical window', 'image_sha256': proof['image_sha256']}
try:
    until = time.monotonic() + 15
    while True:
        raw = logPath.read_bytes()[offset:]
        assert len(raw) % 16 == 0
        words = {}
        duplicates = 0
        for stamp, code, source, level, index, value in struct.iter_unpack('<IHBBii', raw):
            if code != 0xCE71 or source != sourceId:
                continue
            stampUs = (stamp * 1000) & 0xffffffff
            endUs = score['throughput_mcu']['score_at_us_mod32']
            if ((stampUs - endUs) & 0xffffffff) >= 0x80000000:
                continue
            assert level & 3 == 2
            assert 0 <= index < 506
            value &= 0xffffffff
            if index in words:
                assert words[index] == value, 'Conflicting report word'
                duplicates += 1
            words[index] = value
        if len(words) == 506:
            data = [words[i] for i in range(506)]
            assert data[:2] == [16, 1]
            assert data[2] == score['timing']['samples']
            assert data[6] == score['timing']['over_10us']
            assert data[3] == 0, 'Fixture polls missed samples; attribution incomplete'
            assert data[23] == score['timing']['samples']
            assert data[15] == 0x1ff0460 and data[16] == 1, 'Wrong performance event or core'
            v.update({'sbb_native_timer_report': data, 'words': 506, 'identical_duplicates': duplicates, 'raw_window_bytes': len(raw), 'raw_window_sha256': hashlib.sha256(raw).hexdigest(), 'completed': True})
            break
        assert time.monotonic() < until, f'Incomplete frozen report: {len(words)}/506 words'
        c.keepalive()
        c.receive()
except BaseException as error:
    v['error'] = repr(error)
    raise
finally:
    out.write_text(json.dumps(v, indent=2) + '\n')
print({'frozen_report_read': True, 'transport': 'logs', 'words': 506, 'core_halts': 0}, flush=True)
