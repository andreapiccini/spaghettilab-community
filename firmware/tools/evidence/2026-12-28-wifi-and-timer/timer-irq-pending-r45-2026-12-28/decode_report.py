from pathlib import Path
import json
r = Path(__file__).resolve().parent
raw = json.loads((r / 'probe/trace-result.json').read_text())
a = raw['sbb_native_timer_report']
assert len(a) == 620 and a[:2] == [28, 1]
fields = ['begin', 'end', 'low', 'high', 'polls', 'retries', 'sequence', 'scope', 'callerBegin', 'callerEnd', 'callerPc', 'irqCycles']
def signed(value):
    value &= 0xffffffff
    return value - 0x100000000 if value >= 0x80000000 else value

def decode(words, due):
    value = dict(zip(fields, words))
    value['scope_base'] = value['scope'] & 0x3fffffff
    value['pending_after_counter'] = bool(value['scope'] & 0x80000000)
    value['irq_snapshot_raced'] = bool(value['scope'] & 0x40000000)
    value['sdk_us'] = ((value['end'] - value['begin']) & 0xffffffff) / 240
    value['caller_us'] = ((value['callerEnd'] - value['callerBegin']) & 0xffffffff) / 240
    value['returned_us_mod32'] = (((value['high'] << 32) | value['low']) >> 4) & 0xffffffff
    value['relative_due_us'] = signed(value['returned_us_mod32'] - due)
    if value['irqCycles']:
        value['irq_relative_due_lower_us'] = value['relative_due_us'] + signed(value['irqCycles'] - value['end']) / 240
        value['irq_relative_due_upper_us'] = value['relative_due_us'] + 1 + signed(value['irqCycles'] - value['begin']) / 240

    value['caller_chain_valid'] = bool(value['sequence'] and signed(value['begin'] - value['callerBegin']) >= 0 and signed(value['callerEnd'] - value['end']) >= 0)
    return value

records = []
for slot in range(4):
    words = a[28 + slot * 148:28 + (slot + 1) * 148]
    peak = dict(zip(['extra', 'due', 'value', 'flags'], words[:4]))
    peak['slot'] = slot
    peak['vm'] = decode(words[4:16], peak['due'])
    peak['ack'] = decode(words[16:28], peak['due'])
    peak['history'] = [decode(words[28 + i * 12:40 + i * 12], peak['due']) for i in range(10)]
    peak['history_complete'] = all(v['sequence'] == peak['vm']['sequence'] - i - 1 for i, v in enumerate(peak['history']))
    assert peak['vm']['returned_us_mod32'] == peak['value']
    previous = peak['vm']
    gaps = []
    sdkGaps = []
    for value in peak['history']:
        if previous['sequence'] and value['sequence']:
            sdkGaps.append({'from_sequence': value['sequence'], 'to_sequence': previous['sequence'], 'gap_us': ((previous['begin'] - value['end']) & 0xffffffff) / 240, 'from_relative_due_us': value['relative_due_us'], 'to_relative_due_us': previous['relative_due_us'], 'from_scope': value['scope'], 'to_scope': previous['scope']})
        if previous['caller_chain_valid'] and value['caller_chain_valid']:
            gap = ((previous['callerBegin'] - value['callerEnd']) & 0xffffffff) / 240
            gaps.append({'from_sequence': value['sequence'], 'to_sequence': previous['sequence'], 'gap_us': gap, 'from_relative_due_us': value['relative_due_us'], 'to_relative_due_us': previous['relative_due_us'], 'from_scope': value['scope'], 'to_scope': previous['scope']})
        previous = value
    peak['gaps'] = gaps
    peak['sdk_body_gaps'] = sdkGaps
    records.append(peak)
summary = {'header': {'seen': a[2], 'missed': a[3], 'vm_missing': a[4], 'over10': a[6], 'over20': a[20], 'reads': a[23]}, 'records': records}
(r / 'clock-history-summary.json').write_text(json.dumps(summary, indent=2) + '\n')
print(summary['header'])
for value in sorted(records, key=lambda x: x['extra'], reverse=True):
    print({'extra': value['extra'], 'flags': value['flags'], 'history_complete': value['history_complete'], 'largest_gaps': sorted(value['gaps'], key=lambda x: x['gap_us'], reverse=True)[:3], 'longest_caller_us': max(v['caller_us'] for v in [value['vm']] + value['history'] if v['caller_chain_valid']), 'largest_sdk_body_gaps': sorted(value['sdk_body_gaps'], key=lambda x: x['gap_us'], reverse=True)[:2]})

import subprocess
xt = '/Users/andreapiccini/.espressif/tools/xtensa-esp-elf/esp-14.2.0_20260121/xtensa-esp-elf/bin/xtensa-esp32s3-elf-'
sites = {}
for peak in records:
    for value in [peak['vm'], peak['ack']] + peak['history']:
        rawPc = value['callerPc']
        if rawPc:
            pc = (rawPc & 0x3fffffff) | 0x40000000
            sites[hex(rawPc)] = {'normalized_return_pc': hex(pc), 'call_instruction_candidate': hex(pc - 3), 'addr2line': subprocess.check_output([xt + 'addr2line', '-f', '-C', '-e', str(r / 'sdk-board/backbone.elf'), hex(pc - 3)], text=True).strip()}
(r / 'caller-sites.json').write_text(json.dumps(sites, indent=2) + '\n')
for key, value in sites.items():
    print(key, value)
