# Restore a normal protected boot after the post-window read-only debugger probe.
# This is not a qualification PASS; retain the hour outcome independently.
import sys,time,json,hashlib,subprocess,runpy,traceback
from pathlib import Path
r=Path(__file__).resolve().parent.parent;w=r.parent;old=w/'core0-single-2026-12-19';src=w/'cpu-diagnostic-counters/firmware';sys.path[:0]=[str(src/'tools'),str(w/'power-10hz-checks/sim-qualified/flow-python'),'/Users/andreapiccini/.espressif/python_env/idf5.5_py3.15_env/lib/python3.15/site-packages']
import serial,flow_pb2
from flow_cli import Client
from google.protobuf.json_format import MessageToDict
recovery = json.loads((w/'timer-admission-stages-r55-2026-12-28/failure-readonly/result.json').read_text())
assert recovery['boot']==809 and recovery['status']['program_state']==0 and not recovery['status']['running'] and not recovery['radio']['enabled']

assert json.loads((r/'candidate-build.json').read_text())['completed'];assert json.loads((r/'led-cache-audit.json').read_text())['completed'];image=r/'sdk-board/backbone.bin';sha=hashlib.sha256(image.read_bytes()).hexdigest();assert sha==json.loads((r/'candidate-build.json').read_text())['image']['sha256']
assert set(json.loads((r/'candidate-build.json').read_text())['sdkconfig_delta']) == {'CONFIG_FREERTOS_TIMER_TASK_NO_AFFINITY','CONFIG_FREERTOS_TIMER_TASK_AFFINITY_CPU0','CONFIG_FREERTOS_TIMER_SERVICE_TASK_CORE_AFFINITY'}
assert json.loads((r/'exact-budget.json').read_text())['passed']
out=r/'candidate-install-retry';out.mkdir(exist_ok=False);d={'completed':False,'scope':'R48 selected task observation, original stack guard unchanged','image_sha256':sha,'image_bytes':image.stat().st_size,'readback_deferred':True,'events':[]};p=None

def save():(out/'result.json').write_text(json.dumps(d,indent=2)+'\n')
def archive(c):
 try:
  b=c.black_box();v=b.pop('data');b['data_sha256']=hashlib.sha256(v).hexdigest();return b
 except RuntimeError as e:
  if 'error 0x0f09' not in str(e):raise
  return {'empty':True,'error':'HAL_EMPTY 0x0F09'}
def safe(c):
 s=c.status();v=c.read_rows();assert s['program_state']==0 and s['board_mode']==1 and not s['running'];assert len(v)==16 and all(x['mode']==0 and x['state']==0 and x['net']==0 and x['last_error']==0 for x in v);return s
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
try:
 assert globals().get('EXISTING_PORT') is not None and globals().get('EXISTING_CLIENT') is not None
 p=EXISTING_PORT;originalReadTimeout=p.timeout;p.timeout=0.002;live=EXISTING_CLIENT;pre=bytearray();hello=live.hello();assert str(hello.unique_id)=='30962499065124';assert live.read_setting(0x30)==bytes([2]*32);d['persistent_connection']=True;d['preflight_warmup']='2s active keepalive/drain after cold identity/Standby/output checks; no passive gap'
 until=time.monotonic()+2
 while time.monotonic()<until:live.keepalive();live.receive()
 (out/'private-before.bin').write_bytes(pre);c=Observed(p,flow_pb2,notify=lambda m:d['events'].append(MessageToDict(m,preserving_proto_field_name=True)));d['info_before']=MessageToDict(c.hello(),preserving_proto_field_name=True);assert d['info_before']['unique_id']=='30962499065124';assert c.optional_features=={'known':True,'matrix_connections':False,'buffered_reference':False};d['can_phase_source_level']=c.read_setting(0x0030)[12];assert d['can_phase_source_level']>=2,'CAN INFO disabled';assert c.read_setting(0x0030)==bytes([2]*32),'Original levels required for optimized RX and Runtime observer';d['status_before']=safe(c);d['archive_before']=archive(c);d['boot_count_before_upload']=int.from_bytes(c.read_setting(0x0002),'little')
 t=time.monotonic();d['ota']=c.firmware(image,'backbone',version='1.0.0');d['transfer_seconds']=time.monotonic()-t;save()
 pre=bytearray();until=time.monotonic()+4
 while time.monotonic()<until:pre.extend(p.read(4096))
 (out/'private-after.bin').write_bytes(pre);d['startup_watchdog_lines']=[x.decode('ascii','backslashreplace') for x in pre.splitlines() if b'task_wdt' in x];assert b'Task watchdog got triggered' not in pre and b'Guru Meditation' not in pre;assert all('task not found' in x for x in d['startup_watchdog_lines'])
 d['events_before_postboot_hello']=d['events'];d['events']=[];c=Observed(p,flow_pb2,notify=lambda m:d['events'].append(MessageToDict(m,preserving_proto_field_name=True)));d['info_after']=MessageToDict(c.hello(),preserving_proto_field_name=True);assert d['info_after']['unique_id']=='30962499065124';d['startup_status']=safe(c)
 until=time.monotonic()+3
 while time.monotonic()<until and not any(not x.get('request_id') and x.get('result',{}).get('ok') is True for x in d['events']):c.keepalive();c.receive()
 d['sdk_confirmation_observed']=any(not x.get('request_id') and x.get('result',{}).get('ok') is True for x in d['events']);assert d['sdk_confirmation_observed'];d['completed']=True;save();print({'stage':'install-confirmed','transfer_seconds':d['transfer_seconds']},flush=True)
 d['installation_only']=True;save();print('Normal candidate uploaded and SDK boot confirmed',flush=True)
except BaseException as e:d['error']=repr(e);d['traceback']=traceback.format_exc();save();raise
finally:
 if p is not None and p.is_open and "originalReadTimeout" in globals():p.timeout=originalReadTimeout
 if p is not None and not globals().get('KEEP_PORT_OPEN'):p.close()
 save()
