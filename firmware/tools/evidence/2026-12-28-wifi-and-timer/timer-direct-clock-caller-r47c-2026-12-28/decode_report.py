from pathlib import Path
import json
r = Path(__file__).resolve().parent
raw = json.loads((r / 'probe/trace-result.json').read_text())
a = raw['sbb_native_timer_report']
assert len(a) == 660 and a[:2] == [31, 1]
fields = ['begin', 'end', 'low', 'high', 'polls', 'retries', 'sequence', 'scope', 'callerBegin', 'callerEnd', 'callerPc']
def signed(value):
    value &= 0xffffffff
    return value - 0x100000000 if value >= 0x80000000 else value

def decode(words, due):
    value = dict(zip(fields, words))
    value['scope_base'] = value['scope'] & 0x3fffffff
    value['direct_sdk'] = bool(value['scope'] & 0x80000000)
    value['metadata_invalid'] = bool(value['scope'] & 0x40000000)
    value['sdk_us'] = ((value['end'] - value['begin']) & 0xffffffff) / 240
    value['caller_us'] = ((value['callerEnd'] - value['callerBegin']) & 0xffffffff) / 240
    value['returned_us_mod32'] = (((value['high'] << 32) | value['low']) >> 4) & 0xffffffff
    value['relative_due_us'] = signed(value['returned_us_mod32'] - due)
    value['caller_chain_valid'] = bool(value['sequence'] and signed(value['begin'] - value['callerBegin']) >= 0 and signed(value['callerEnd'] - value['end']) >= 0)
    return value

records = []
for slot in range(4):
    words = a[28 + slot * 158:28 + (slot + 1) * 158]
    if not words[0]:
        continue
    peak = dict(zip(['extra', 'due', 'value', 'flags'], words[:4]))
    peak['slot'] = slot
    if slot < 2:
        peak['capture_class'] = 'global_top2'
        peak['second_block_kind'] = 'ack'
    else:
        peak['capture_class'] = 'direct_after_due_top2'
        peak['second_block_kind'] = 'selected_direct_sdk'
    peak['vm'] = decode(words[4:15], peak['due'])
    peak['ack'] = decode(words[15:26], peak['due'])
    peak['history'] = [decode(words[26 + i * 11:37 + i * 11], peak['due']) for i in range(12)]
    peak['history_complete'] = all(v['sequence'] == peak['vm']['sequence'] - i - 1 for i, v in enumerate(peak['history']))
    assert peak['vm']['returned_us_mod32'] == peak['value']
    previous = peak['vm']
    gaps = []
    sdkGaps = []
    for value in peak['history']:
        if previous['sequence'] and value['sequence']:
            sdkGaps.append({'from_sequence': value['sequence'], 'to_sequence': previous['sequence'], 'gap_us': signed(previous['begin'] - value['end']) / 240, 'from_relative_due_us': value['relative_due_us'], 'to_relative_due_us': previous['relative_due_us'], 'from_scope': value['scope'], 'to_scope': previous['scope']})
        if previous['caller_chain_valid'] and value['caller_chain_valid']:
            gap = signed(previous['callerBegin'] - value['callerEnd']) / 240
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

siteHeader = {'sites': [{'pc': hex(a[13+i]), 'count': a[[18,19,21,22][i]]} for i in range(4) if a[13+i]], 'overflow': a[24], 'hal_calls': a[25], 'completed_clock_calls': a[26], 'counter_reads': a[23], 'missing': a[17], 'metadata_races': a[27]}
(r/'direct-site-summary.json').write_text(json.dumps(siteHeader, indent=2)+'\n')
print(siteHeader)

for site in siteHeader['sites']:
    pc = (int(site['pc'],16) & 0x3fffffff) | 0x40000000
    site['addr2line'] = subprocess.check_output([xt+'addr2line','-f','-C','-e',str(r/'sdk-board/backbone.elf'),hex(pc-3)],text=True).strip()
siteHeader['counted_calls'] = siteHeader['hal_calls'] + sum(x['count'] for x in siteHeader['sites']) + siteHeader['overflow']
siteHeader['coverage_matches'] = siteHeader['counted_calls'] == siteHeader['completed_clock_calls'] == siteHeader['counter_reads']
(r/'direct-site-summary.json').write_text(json.dumps(siteHeader,indent=2)+'\n')
print('CALLSITE COVERAGE',siteHeader)
