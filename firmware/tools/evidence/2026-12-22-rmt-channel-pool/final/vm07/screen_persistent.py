import json,runpy
from pathlib import Path
r=Path(__file__).resolve().parent
assert json.loads((r.parent/'sustained/result.json').read_text())['completed']
runpy.run_path(str(r/'controller.py'),init_globals={'EXISTING_CLIENT':EXISTING_CLIENT})
