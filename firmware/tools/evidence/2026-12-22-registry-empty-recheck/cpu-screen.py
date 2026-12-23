import json,time,struct,hashlib
from pathlib import Path
from cpu_profile_decode import Decoder
from runtime_phase_decode import decode as phase_decode, CODES as PHASE_CODES
r=Path(__file__).resolve().parent;root=r.parent;w=root.parent;c=EXISTING_CLIENT
out=r/'result.json';assert not out.exists();loaded=False;original=None;old_notify=c.notify;decoder=Decoder();decoder.required_owners={2};core_header=False;raw=bytearray();phase_raw=bytearray();phase_lost=0
v={'completed':False,'scope':'Physical60s steady CPU by RTOS idle counters per core; identical periodic1kHz user workload and existing observer, task table observer omitted; plus existing sampled Runtime phase costs; no latency or uninstrumented-production CPU claim','cpu_windows':[]}
def save():out.write_text(json.dumps(v,indent=2)+'\n')
def wait(seconds):
 until=time.monotonic()+seconds
 while time.monotonic()<until:c.keepalive();c.receive()
def safe():
 s=c.status();rows=c.read_rows();assert s['program_state']==0 and s['board_mode']==1 and not s['running'],s
 assert len(rows)==16 and all(x['mode']==0 and x['state']==0 and not x['last_error'] for x in rows)
 return s
def archive():
 a=c.black_box();data=a.pop('data');a['data_sha256']=hashlib.sha256(data).hexdigest();return a
def observe(m):
 global core_header,phase_lost
 old_notify(m)
 if m.WhichOneof('body')!='log':return
 if m.log.lost:decoder.lost(m.log.lost);phase_lost+=m.log.lost
 data=bytes(m.log.records);assert len(data)%16==0
 for at in range(0,len(data),16):
  record=data[at:at+16];stamp,code,source,level,a,b=struct.unpack('<IHBBii',record)
  if code==0xf005:decoder.lost(max(1,a));continue
  if source==9 and code in PHASE_CODES:phase_raw.extend(record)
  if source!=16:continue
  if code==0xf070:core_header=(a&3)==2
  if core_header and code in (0xf070,0xf075,0xf076,0xf077):raw.extend(record);decoder.feed(record)
try:
 proof=json.loads((root/'candidate-install-1/result.json').read_text());build=json.loads((root/'candidate-build.json').read_text());assert proof['completed'] and proof['sdk_confirmation_observed'] and build['completed'];v['image_sha256']=proof['image_sha256']
 assert str(c.hello().unique_id)=='30962499065124';v['initial_status']=safe();v['boot_before']=int.from_bytes(c.read_setting(2),'little');assert v['boot_before']==proof['boot_count_before_upload']+1
 v['archive_before']=archive();v['crash_counter_before']=int.from_bytes(c.read_setting(3),'little');original=c.read_setting(0x30);assert original==bytes([2]*32)
 levels=bytearray(original)
 for source in (4,5,7,9,16):levels[source]=1
 c.set_log_levels(levels);wait(.5)
 p=w/'v1-r2-cpu-lead-comparison-2026-12-22/periodic.sbp';v['package_sha256']=hashlib.sha256(p.read_bytes()).hexdigest();assert v['package_sha256']=='09dd8527d2a2de4c63ce3cfca65df7eab574fa1e4cefaeace5a23b2bf914353d'
 c.load(p);loaded=True;c.request('start',timeout=12);v['running_status']=c.status();assert v['running_status']['program_state']==4;wait(2)
 c.notify=observe;v['window_start_us']=int(c.request('ping',expected='pong').time_us);levels[16]=2;levels[9]=2;c.set_log_levels(levels);started=time.monotonic();save();print('CPU per-core60s window started',flush=True);wait(60)
 v['window_end_us']=int(c.request('ping',expected='pong').time_us);v['host_elapsed_s']=time.monotonic()-started;levels[16]=1;levels[9]=1;c.set_log_levels(levels);wait(.3);c.notify=old_notify
 (r/'phase-records.bin').write_bytes(phase_raw)
 phases=phase_decode(phase_raw,anchor_us=v['window_start_us'],end_us=v['window_end_us'],expected_boot=v['boot_before'])
 (r/'phases-decoded.json').write_text(json.dumps(phases,indent=2)+'\n')
 v['phase_issues']=phases['issues'];v['phase_log_lost']=phase_lost;assert not phases['issues'] and not phase_lost,(phases['issues'],phase_lost)
 windows=phases['windows'];assert len(windows)>=20,len(windows)
 phase_span=sum(x['elapsed_us'] for x in windows);assert phase_span>=54000000,phase_span
 samples=sum(x['samples'] for x in windows);rounds=sum(x['rounds'] for x in windows)
 v['phase_summary']={'coverage_us':phase_span,'samples':samples,'rounds':rounds,'rounds_per_second':rounds*1e6/phase_span,'phases':[{'name':windows[0]['phases'][i]['name'],'mean_wall_us':sum(x['phases'][i]['sampled_wall_us'] for x in windows)/samples} for i in range(12)],'scope':'Sampled elapsed including ISR and lock waits, not pure CPU; includes existing checkpoint work in the preceding phase'}
 report=decoder.finish();(r/'cpu-records.bin').write_bytes(raw);(r/'decoded.json').write_text(json.dumps(report,indent=2)+'\n')
 v['decoder_issues']=report['issues'];assert all(x['reason']=='truncated final window' for x in report['issues']),report['issues']
 duration=v['window_end_us']-v['window_start_us'];assert 59000000<=duration<=65000000
 for item in report['windows']:
  assert item['owner']==2
  end=((item['time_ms']-(v['window_start_us']//1000)+0x80000000)%0x100000000-0x80000000)*1000-v['window_start_us']%1000
  if end-item['elapsed_us']>=0 and end<=duration:v['cpu_windows'].append(item)
 span=sum(x['elapsed_us'] for x in v['cpu_windows']);assert span>=56000000 and len(v['cpu_windows'])>=20,(len(v['cpu_windows']),span)
 assert all(b['sequence']==((a['sequence']+1)&0x0fffffff) for a,b in zip(v['cpu_windows'],v['cpu_windows'][1:]))
 idle=[sum(x['idle_us'][core] for x in v['cpu_windows']) for core in (0,1)]
 v['coverage_us']=span;v['coverage_fraction']=span/duration;v['idle_us']=idle;v['busy_percent']=[100*(span-x)/span for x in idle];v['busy_min_percent']=[min(x['busy_percent'][core] for x in v['cpu_windows']) for core in (0,1)];v['busy_max_percent']=[max(x['busy_percent'][core] for x in v['cpu_windows']) for core in (0,1)]
 ack=c.debug_control('pause',0);c.wait_stopped(0,after=ack.position,timeout=5,reason=2);snap=c.read_variables(0);assert snap['locals'][0]>=50000 and not snap['error_code'];v['progress_snapshot']={k:x for k,x in snap.items() if k!='globals'}
 v['coverage_scope']='Only complete observer windows (nominal2s) inside MCU fence; millisecond log timestamps; boundary windows excluded, no interpolation; not cycle-accurate, ISR time may be charged to interrupted task';v['completed']=True;save();print({'CPU_busy_percent':v['busy_percent'],'valid_seconds':span/1000000,'increments':snap['locals'][0]},flush=True)
except BaseException as e:v['error']=repr(e);save();raise
finally:
 try:
  c.notify=old_notify
  if loaded:
   if c.status()['program_state']==4:c.request('stop',timeout=12)
   c.request('delete',confirm=True,timeout=12)
  if original is not None:c.set_log_levels(original)
  wait(.3);v['final_status']=safe();v['boot_after']=int.from_bytes(c.read_setting(2),'little');assert v['boot_after']==v['boot_before'];v['archive_after']=archive();assert v['archive_after']==v['archive_before'];assert c.read_setting(0x30)==bytes([2]*32)
  v['crash_counter_after']=int.from_bytes(c.read_setting(3),'little');assert v['crash_counter_after']==v['crash_counter_before']==0;v['cleanup_completed']=True
 except BaseException as e:v['cleanup_error']=repr(e);raise
 finally:save()
