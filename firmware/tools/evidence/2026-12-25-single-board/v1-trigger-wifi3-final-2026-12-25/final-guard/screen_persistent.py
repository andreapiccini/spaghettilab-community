from pathlib import Path
import json,sys,time,traceback
r=Path(__file__).resolve().parent;sys.path.insert(0,str(r.parent));from bench_common import *
proof=json.loads((r.parent/'candidate-install-3/result.json').read_text());assert proof['completed'] and proof['sdk_confirmation_observed'] and proof['image_sha256']=='3b5aefebb147ecbf5540c0afb0512383aab5c24a0d77ad381702b3ced36ce7d1'
c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists();v={'completed':False,'scope':'USB-only delivery guard after last ordinaryOTA/SDKconfirmation; no JTAG after clean boot, VM stopped, radiosOFF, sixteen isolated rows','image_sha256':proof['image_sha256']}
def save():out.write_text(json.dumps(v,indent=2)+'\n')
try:
 assert c.hello().unique_id==1;v['boot']=int.from_bytes(c.read_setting(2),'little');v['crash_before']=int.from_bytes(c.read_setting(3),'little');v['archive_before']=archive(c);v['before']=safe(c);assert not c.radio_control('status')['enabled'];start=time.monotonic()
 while time.monotonic()-start<10:pump(c,1);safe(c)
 v['seconds']=time.monotonic()-start;v['after']=safe(c);v['radio']=c.radio_control('status');v['boot_after']=int.from_bytes(c.read_setting(2),'little');v['crash_after']=int.from_bytes(c.read_setting(3),'little');v['archive_after']=archive(c);assert v['boot_after']==v['boot'] and v['crash_after']==v['crash_before'] and v['archive_after']==v['archive_before'] and not v['radio']['enabled'];v['completed']=True
except BaseException as e:v['error']=repr(e);v['traceback']=traceback.format_exc();raise
finally:save()
