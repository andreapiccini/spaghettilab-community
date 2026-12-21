import runpy,json
from pathlib import Path
r=Path(__file__).resolve().parent
try:runpy.run_path(str(r/'controller.py'),init_globals={'EXISTING_CLIENT':EXISTING_CLIENT})
except BaseException as e:
 proof=json.loads((r/'result.json').read_text())
 if not proof.get('cleanup_completed'):raise
 print({'vm07_failed_after_cleanup':repr(e),'connection_kept':True},flush=True)
