import runpy
from pathlib import Path
runpy.run_path(str(Path(__file__).with_name('controller.py')),init_globals={'EXISTING_CLIENT':EXISTING_CLIENT})
