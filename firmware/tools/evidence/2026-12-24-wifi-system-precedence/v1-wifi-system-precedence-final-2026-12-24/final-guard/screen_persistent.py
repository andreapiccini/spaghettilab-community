import json,sys,hashlib,time,traceback
from pathlib import Path
r=Path(__file__).resolve().parent;sys.path.insert(0,str(r.parent));from bench_common import *
c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists();v={'completed':False,'scope':'Read-only final actual hour outcome/cleanup/identity/Safety metadata, never assume hour passed'}
try:
 v['hour']=json.loads((r.parent/'hour/result.json').read_text());v['metadata']=json.loads((r.parent/'after-hour/result.json').read_text());v['status']=c.status();v['rows']=c.read_rows();v['radio']=c.radio_control('status');v['boot']=int.from_bytes(c.read_setting(2),'little');v['crash']=int.from_bytes(c.read_setting(3),'little');v['archive']=archive(c);v['level_info32']=c.read_setting(0x30)==bytes([2]*32)
 v['scope_passed']=bool(v['hour'].get('completed') and v['hour'].get('cleanup_completed') and not v['hour'].get('error') and not v['hour'].get('cleanup_error') and v['metadata'].get('completed') and v['metadata'].get('pending_failures')==0 and v['metadata'].get('history_count')==0 and not any(v['metadata'].get('retry_words',[])) and not v['metadata'].get('urgent_expiries') and v['crash']==v['hour']['crash_before'] and v['archive']==v['hour']['archive_before'] and not v['radio']['enabled'] and v['status']['program_state']==0 and len(v['rows'])==16 and all(x['mode']==x['state']==0 and not x['last_error'] for x in v['rows']))
 v['completed']=True
except BaseException as e:v['error']=repr(e);v['traceback']=traceback.format_exc();raise
finally:out.write_text(json.dumps(v,indent=2)+'\n')
