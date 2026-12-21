import runpy
from pathlib import Path
r=Path(__file__).resolve().parent
runpy.run_path(str(r/'controller.py'),init_globals={'EXISTING_CLIENT':EXISTING_CLIENT})
