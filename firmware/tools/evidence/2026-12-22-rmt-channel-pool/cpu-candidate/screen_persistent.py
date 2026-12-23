import json,time,struct,hashlib
from pathlib import Path
from cpu_profile_decode import Decoder
r=Path(__file__).resolve().parent;root=r.parent;c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists();old_notify=c.notify;raw=bytearray();core_header=False;loaded=False;decoder=Decoder();decoder.required_owners={2}
v={'completed':False,'scope':'Physical approximately60s matched CPU screening:16s cold Idle, RX warmup,2s settle,32s post-RX Idle; per-core observer ON without task table; not user1kHz load or production CPU','safety_trips':[],'phase_results':{}}
def save():out.write_text(json.dumps(v,indent=2)+'\n')
def wait(seconds):
 until=time.monotonic()+seconds
 while time.monotonic()<until:c.keepalive();c.receive()
def safe():
 s=c.status();rows=c.read_rows();assert s['program_state']==0 and s['board_mode']==1 and not s['running'],s;assert len(rows)==16 and all(x['mode']==0 and x['state']==0 and not x['last_error'] for x in rows),rows;return s
def archive():
 a=c.black_box();data=a.pop('data');a['data_sha256']=hashlib.sha256(data).hexdigest();return a
def observe(m):
 global core_header
 old_notify(m)
 if m.WhichOneof('body')!='log':return
 if m.log.lost:decoder.lost(m.log.lost)
 for at in range(0,len(m.log.records),16):
  row=bytes(m.log.records[at:at+16]);stamp,code,source,lb,a,b=struct.unpack('<IHBBii',row)
  if code==0xf005:decoder.lost(max(1,a));continue
  if source==4 and code==0xf008 and lb>>2==v['boot_before']%64:v['safety_trips'].append({'time_ms':stamp,'code':a,'ma':b})
  if source!=16:continue
  if code==0xf070:core_header=(a&3)==2
  if core_header and code in [0xf070,0xf075,0xf076,0xf077]:raw.extend(row);decoder.feed(row)
def phase(name,seconds):
 item={'start_us':int(c.request('ping',expected='pong').time_us),'host_start':time.monotonic()};v[name]=item;save();print({'CPU_phase':name,'seconds':seconds},flush=True);wait(seconds);item['end_us']=int(c.request('ping',expected='pong').time_us);item['host_elapsed_s']=time.monotonic()-item['host_start'];save()
try:
 identity=json.loads((root.parent/'v1-pulse-usb-identity-recovered-2026-12-22/result.json').read_text());build=json.loads((root/'candidate-build.json').read_text());assert identity['completed'] and identity['cores_resumed'] and identity['image']==root.name and identity['boot_metadata']['boot_guard']==0 and identity['boot_metadata']['pulse_worker']==0 and build['completed'];v['recovery_identity']=identity;v['sdk_confirmation_observed']=False;assert str(c.hello().unique_id)=='30962499065124';v['initial_status']=safe();v['boot_before']=int.from_bytes(c.read_setting(2),'little');assert v['boot_before']==394;v['archive_before']=archive();v['image_sha256']='ac055b56f157617a53a0606c12f7e5d5e7a64dca81f98f20a88dcb270f4ba4f0';assert c.read_setting(0x30)==bytes([2]*32);assert int.from_bytes(c.read_setting(3),'little')==0;c.notify=observe
 phase('cold',16)
 p=r/'rx-fixture.sbp';v['package_sha256']=hashlib.sha256(p.read_bytes()).hexdigest();assert v['package_sha256']=='0e05a17084183a7d395a3a28174dda91fe16767f3c6589b62a126f5ae6cf54fb';v['warmup_start_us']=int(c.request('ping',expected='pong').time_us);c.load(p);loaded=True;c.request('start',timeout=12);wait(3.5);snap=c.read_variables(0);v['warmup_snapshot']={k:x for k,x in snap.items() if k!='globals'};assert snap['state']==5 and not snap['error_code'] and snap['locals'][0]==0;assert all(snap['locals'][i] in [0,0x0502] and 0<=snap['locals'][i+1]<=256 for i in [1,3,5]),snap;c.request('stop',timeout=12);c.request('delete',confirm=True,timeout=12);loaded=False;v['after_warmup_status']=safe();v['warmup_end_us']=int(c.request('ping',expected='pong').time_us);assert not v['safety_trips'];wait(2)
 phase('after_rx',32);wait(.2);c.notify=old_notify;report=decoder.finish();(r/'cpu-records.bin').write_bytes(raw);(r/'decoded.json').write_text(json.dumps(report,indent=2)+'\n');v['decoder_issues']=report['issues'];assert all(x['reason']=='truncated final window' for x in report['issues']),report['issues'];assert not v['safety_trips']
 for name,minspan,minwindows in [('cold',10000000,4),('after_rx',20000000,8)]:
  section=v[name];duration=section['end_us']-section['start_us'];windows=[]
  for item in report['windows']:
   assert item['owner']==2
   end=((item['time_ms']-(section['start_us']//1000)+0x80000000)%0x100000000-0x80000000)*1000-section['start_us']%1000
   if end-item['elapsed_us']>=0 and end<=duration:windows.append(item)
  span=sum(x['elapsed_us'] for x in windows);assert span>=minspan and len(windows)>=minwindows,(name,span,len(windows));assert all(b['sequence']==((a['sequence']+1)&0x0fffffff) for a,b in zip(windows,windows[1:]));idle=[sum(x['idle_us'][core] for x in windows) for core in [0,1]];v['phase_results'][name]={'coverage_us':span,'coverage_fraction':span/duration,'busy_percent':[100*(span-x)/span for x in idle],'busy_min_percent':[min(x['busy_percent'][core] for x in windows) for core in [0,1]],'busy_max_percent':[max(x['busy_percent'][core] for x in windows) for core in [0,1]],'windows':windows}
 v['completed']=True;save();print({'CPU_results':{k:x['busy_percent'] for k,x in v['phase_results'].items()}},flush=True)
except BaseException as e:v['error']=repr(e);save();raise
finally:
 try:
  c.notify=old_notify
  if loaded:c.request('stop',timeout=12);c.request('delete',confirm=True,timeout=12)
  v['final_status']=safe();v['boot_after']=int.from_bytes(c.read_setting(2),'little');assert v['boot_after']==v['boot_before'];v['archive_after']=archive();assert v['archive_after']==v['archive_before'];assert c.read_setting(0x30)==bytes([2]*32) and int.from_bytes(c.read_setting(3),'little')==0;v['cleanup_completed']=True
 except BaseException as e:v['cleanup_error']=repr(e);raise
 finally:save()
