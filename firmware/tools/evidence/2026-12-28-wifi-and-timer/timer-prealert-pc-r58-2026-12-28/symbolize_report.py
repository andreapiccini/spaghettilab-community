from pathlib import Path
import json
import subprocess
r = Path(__file__).resolve().parent
summary = json.loads((r / 'prealert-pc-summary.json').read_text())
xt = '/Users/andreapiccini/.espressif/tools/xtensa-esp-elf/esp-14.2.0_20260121/xtensa-esp-elf/bin/xtensa-esp32s3-elf-'
elf = r / 'sdk-board/backbone.elf'
pcs = sorted({p['irqPc'] for p in summary['records'] if p['irqPc']})
resolved = {}
for pc in pcs:
    lines = subprocess.check_output([xt+'addr2line', '-e', str(elf), '-f', '-C', hex(pc)], text=True).splitlines()
    resolved[str(pc)] = {'address': hex(pc), 'function': lines[0], 'source': lines[1]}
for p in summary['records']:
    p['interrupted'] = resolved.get(str(p['irqPc']), {'address': '0x0', 'function': 'unknown', 'source': 'nesting not1'})
summary['symbolization_scope'] = 'Exact physical candidate ELF; interrupted instruction at early IRQ, no exclusive duration claim.'
(r/'symbolized-peaks.json').write_text(json.dumps(summary, indent=2)+'\n')
for p in sorted(summary['records'], key=lambda x:x['extra'], reverse=True)[:16]:
    print({k:p[k] for k in ['extra', 'flags', 'phase_name', 'interrupted', 'registryBegin_relative_due_us', 'registryEnd_relative_due_us', 'pollBegin_relative_due_us', 'pollEnd_relative_due_us']})
