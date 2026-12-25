from pathlib import Path
import runpy,json
r=Path(__file__).resolve().parent.parent
for name in ['overlap','trigger-level']:
 runpy.run_path(str(r/name/'screen_persistent.py'),init_globals={key:globals()[key] for key in ['EXISTING_CLIENT','EXISTING_PORT','KEEP_PORT_OPEN','PERSISTENT_BENCH'] if key in globals()})
 assert json.loads((r/name/'result.json').read_text())['completed']
