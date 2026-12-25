import json,time,sys,hashlib,traceback,re,subprocess
from pathlib import Path
from flow_cli import Client
r=Path(__file__).resolve().parent.parent;w=r.parent;sys.path.insert(0,str(w/'v1-single-board-consolidated-2026-12-25'));from bench_common import *
assert json.loads((w/'v1-single-board-consolidated-2026-12-25/hour-retry/result.json').read_text())['completed']
assert json.loads((w/'v1-single-board-consolidated-2026-12-25/recorder/result.json').read_text())['completed']
assert json.loads((r/'candidate-build.json').read_text())['completed']
image=r/'sdk-board/backbone.bin';sha=hashlib.sha256(image.read_bytes()).hexdigest();assert sha==json.loads((r/'candidate-build.json').read_text())['image']['sha256']
out=r/'trial-verified';out.mkdir(exist_ok=False);d={'completed':False,'scope':'Existing USBbench unconfirmedSDKtrial; time/timer10s then intentional1sWDT and SDKrollback; no KV/retained/partition manipulation','image_sha256':sha,'image_bytes':image.stat().st_size,'readback_deferred':True,'events':[]};p=EXISTING_PORT
save=lambda:(out/'result.json').write_text(json.dumps(d,indent=2)+'\n')
class Observed(Client):
 def send(self,body,**fields):
  x=super().send(body,**fields)
  if body=='firmware_end':
   self.end_logical=self._last_request;self.end_retry_at=time.monotonic()+1;self.end_retries=0;d['firmware_end_request_id']=x;d['firmware_end_retries']=[];d['firmware_end_retry_policy']='at most2 exact logical duplicates1s apart within original30s deadline; no new id, body or upload'
  if body=='firmware_chunk':
   d['last_chunk_sent']=fields['index']
   if fields['index']%512==0:save();print({'stage':'upload','chunk':fields['index']},flush=True)
  return x
 def receive(self):
  if getattr(self,'end_logical',None) is not None and self.end_retries<2 and time.monotonic()>=self.end_retry_at:
   assert self.end_logical.request_id==d['firmware_end_request_id'] and self.end_logical.WhichOneof('body')=='firmware_end'
   self._write_message(self.end_logical);self.end_retries+=1;self.end_retry_at=time.monotonic()+1;d['firmware_end_retries'].append({'attempt':self.end_retries,'same_request_id':self.end_logical.request_id});save()
  return super().receive()
 def request(self,body,*args,**fields):
  t=time.monotonic()
  try:return super().request(body,*args,**fields)
  finally:
   if body in ('firmware_begin','firmware_end'):d[body+'_seconds']=time.monotonic()-t
   if body=='firmware_end':self.end_logical=None

def read_until(marker,seconds,label):
 data=bytearray();end=time.monotonic()+seconds
 while time.monotonic()<end:
  data.extend(p.read(4096))
  if len(data)>262144:raise RuntimeError('Bounded console buffer exceeded')
  if marker in data:
   (out/('private-'+label+'.bin')).write_bytes(data);return bytes(data)
 (out/('private-'+label+'.bin')).write_bytes(data);raise TimeoutError(label)
try:
 live=EXISTING_CLIENT;d['status_before']=safe(live);assert not live.radio_control('status')['enabled'];d['boot_before']=int.from_bytes(live.read_setting(2),'little');d['crash_before']=int.from_bytes(live.read_setting(3),'little');a=live.black_box();raw=a.pop('data');(out/'private-before-archive.bin').write_bytes(raw);a['data_sha256']=hashlib.sha256(raw).hexdigest();d['archive_before']=a;c=Observed(p,live.proto,notify=lambda m:None)
 start=time.monotonic();d['ota']=c.firmware(image,'backbone',version='1.0.0');d['transfer_seconds']=time.monotonic()-start;save();p.dtr=True;p.rts=True
 try:read_until(b'bench ready',5,'startup');d['readiness']='banner'
 except TimeoutError:
  p.write(b'hello\n');read_until(b'OK',2,'startup-hello');d['readiness']='explicit-readonly-hello'
 d['bench_ready']=True;trial_started=time.monotonic()
 p.write(b'help\n');raw=read_until(b'OK',2,'help');assert b'hello -' in raw and b'wdt_starve' in raw;d['help_pass']=True
 p.write(b'hello\n');read_until(b'OK',2,'hello');d['hello_pass']=True
 p.write(b'pippo\n');read_until(b'ERR unknown',2,'unknown');d['unknown_pass']=True
 p.write(b'he\x00llo\n');read_until(b'ERR 0x0F05',2,'invalid-nul');d['nul_refused']=True
 p.write(b'time\n');raw=read_until(b'OK',3,'time');m=re.search(rb'(\d+) (\d+) diff (\d+)',raw);assert m, 'Missing time response';d['clock']={'first_us':int(m[1]),'second_us':int(m[2]),'difference_us':int(m[3])};assert d['clock']['second_us']-d['clock']['first_us']==d['clock']['difference_us'];d['clock_plusminus1000us_pass']=abs(int(m[3])-1000000)<=1000
 p.write(b'timer 10\n');raw=read_until(b'OK',12,'timer');m=re.search(rb'(\d+) ticks',raw);assert m;d['timer_ticks']=int(m[1]);d['timer_10000_plusminus1_pass']=9999<=d['timer_ticks']<=10001
 p.write(b'reason\n');raw=read_until(b'OK',2,'reason');m=re.search(rb'(POWER_ON|WATCHDOG|CRASH|COMMAND|BROWNOUT)',raw);assert m;d['bench_reset_reason']=m[1].decode();assert d['bench_reset_reason']=='COMMAND';assert time.monotonic()-trial_started<22
 p.write(b'wdt_starve\n');d['intentional_watchdog_requested']=True;raw=read_until(b'starving the watchdog',2,'starve');d['watchdog_starved']=True
 raw=bytearray();end=time.monotonic()+7
 while time.monotonic()<end:raw.extend(p.read(4096))
 (out/'private-watchdog.bin').write_bytes(raw);d['sdk_watchdog_output_seen']=b'Task watchdog got triggered' in raw or b'Task watchdog' in raw
 c=Client(p,live.proto,notify=lambda m:None);assert c.hello().unique_id==UID;d['post_status']=safe(c);d['post_radio']=c.radio_control('status');assert not d['post_radio']['enabled'];d['boot_after']=int.from_bytes(c.read_setting(2),'little');d['crash_after']=int.from_bytes(c.read_setting(3),'little');a=c.black_box();raw=a.pop('data');(out/'private-after-archive.bin').write_bytes(raw);a['data_sha256']=hashlib.sha256(raw).hexdigest();d['archive_after']=a;d['expected_application_boot_increments']=1;d['bench_does_not_run_settings_boot_counter']=True;assert d['boot_after']==d['boot_before']+1
 with (out/'private-probe.log').open('w') as stream:proc=subprocess.run([sys.executable,str(r/'run/probe.py')],stdout=stream,stderr=subprocess.STDOUT,timeout=35)
 assert proc.returncode==0;d['rollback_proof']=json.loads((r/'run/probe-result.json').read_text());assert d['rollback_proof']['completed'] and d['rollback_proof']['reset_reason_sdk']==6 and d['rollback_proof']['boot_guard_armed']==0;d['watchdog_and_rollback_pass']=True;d['completed']=d['timer_10000_plusminus1_pass'] and d['clock_plusminus1000us_pass'];d['cleanup_completed']=True;save();print({'bench_WDT_rollback':True,'ticks':d['timer_ticks'],'clock_us':d['clock']['difference_us']},flush=True)
except BaseException as e:d['error']=repr(e);d['traceback']=traceback.format_exc();save();raise
finally:
 if not d.get('cleanup_completed') and (d.get('ota') or d.get('bench_ready')):
  # The unconfirmed trial must get its unchanged30s guard before owner recovery.
  until=time.monotonic()+35
  while time.monotonic()<until:p.read(4096)
  try:
   recovered=Client(p,EXISTING_CLIENT.proto,notify=lambda m:None);assert recovered.hello().unique_id==UID;d['guard_recovery_status']=safe(recovered);d['guard_recovery_radio']=recovered.radio_control('status');assert not d['guard_recovery_radio']['enabled'];d['guard_recovery_completed']=True
  except BaseException as e:d['guard_recovery_error']=repr(e)
 save()
