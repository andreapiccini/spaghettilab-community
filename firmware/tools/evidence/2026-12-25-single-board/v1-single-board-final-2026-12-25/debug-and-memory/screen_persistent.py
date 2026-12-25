from pathlib import Path
import runpy,json
r=Path(__file__).resolve().parent.parent
for name in ['debug-retry','memory-stack-retry']:
 runpy.run_path(str(r/name/'screen_persistent.py'),init_globals={key:globals()[key] for key in ['EXISTING_CLIENT','EXISTING_PORT','KEEP_PORT_OPEN','PERSISTENT_BENCH'] if key in globals()})
 proof=r/name/('controller-result.json' if name=='memory-stack-retry' else 'result.json');assert json.loads(proof.read_text())['completed']
