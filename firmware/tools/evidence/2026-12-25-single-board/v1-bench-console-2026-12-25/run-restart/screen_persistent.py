import json,time,sys,hashlib,traceback,re,subprocess
from pathlib import Path
from flow_cli import Client
r=Path(__file__).resolve().parent.parent;w=r.parent;sys.path.insert(0,str(w/'v1-single-board-consolidated-2026-12-25'));from bench_common import *
assert json.loads((w/'v1-single-board-consolidated-2026-12-25/hour-retry/result.json').read_text())['completed']
assert json.loads((w/'v1-single-board-consolidated-2026-12-25/healthy-recovery/result.json').read_text())['completed']
assert json.loads((r/'candidate-build.json').read_text())['completed']
image=r/'sdk-board/backbone.bin';sha=hashlib.sha256(image.read_bytes()).hexdigest();assert sha==json.loads((r/'candidate-build.json').read_text())['image']['sha256']
out=r/'trial-restart';out.mkdir(exist_ok=False);d={'completed':False,'scope':'Existing USBbench unconfirmedSDKtrial; explicit bench restart and SDKrollback, reset causeCOMMAND; no watchdog starvation; no KV/retained/partition manipulation','image_sha256':sha,'image_bytes':image.stat().st_size,'readback_deferred':True,'events':[]};p=EXISTING_PORT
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
 live=EXISTING_CLIENT;d['status_before']=safe(live);assert not live.radio_control('status')['enabled'];d['boot_before']=int.from_bytes(live.read_setting(2),'little');d['crash_before']=int.from_bytes(live.read_setting(3),'little');d['archive_before']=archive(live);c=Observed(p,live.proto,notify=lambda m:None);d['ota']=c.firmware(image,'backbone',version='1.0.0');save();p.dtr=True;p.rts=True
 try:read_until(b'bench ready',5,'startup');d['readiness']='banner'
 except TimeoutError:
  p.write(b'hello\n');read_until(b'OK',2,'startup-hello');d['readiness']='explicit-readonly-hello'
 d['bench_ready']=True;p.write(b'restart\n');d['restart_requested']=True
 raw=bytearray();end=time.monotonic()+7
 while time.monotonic()<end:raw.extend(p.read(4096))
 (out/'private-restart.bin').write_bytes(raw);c=Client(p,live.proto,notify=lambda m:None);assert c.hello().unique_id==UID;d['post_status']=safe(c);d['post_radio']=c.radio_control('status');assert not d['post_radio']['enabled'];d['boot_after']=int.from_bytes(c.read_setting(2),'little');d['crash_after']=int.from_bytes(c.read_setting(3),'little');d['archive_after']=archive(c);assert d['boot_after']==d['boot_before']+1 and d['crash_after']==d['crash_before'] and d['archive_after']==d['archive_before']
 with (out/'private-probe.log').open('w') as stream:proc=subprocess.run([sys.executable,str(r/'run-restart/probe.py')],stdout=stream,stderr=subprocess.STDOUT,timeout=35)
 assert proc.returncode==0;d['rollback_proof']=json.loads((r/'run-restart/probe-result.json').read_text());assert d['rollback_proof']['completed'] and d['rollback_proof']['reset_reason_sdk']==3 and d['rollback_proof']['boot_guard_armed']==0;d['restart_and_rollback_pass']=True;d['completed']=True;d['cleanup_completed']=True;save();print({'bench_restart_rollback_pass':True,'SDK_reset_reason':3},flush=True)
except BaseException as e:d['error']=repr(e);d['traceback']=traceback.format_exc();save();raise
finally:
 if not d.get('cleanup_completed') and (d.get('ota') or d.get('bench_ready')):
  until=time.monotonic()+35
  while time.monotonic()<until:p.read(4096)
  try:
   recovered=Client(p,EXISTING_CLIENT.proto,notify=lambda m:None);assert recovered.hello().unique_id==UID;d['guard_recovery_status']=safe(recovered);d['guard_recovery_radio']=recovered.radio_control('status');assert not d['guard_recovery_radio']['enabled'];d['guard_recovery_completed']=True
  except BaseException as e:d['guard_recovery_error']=repr(e)
 save()
