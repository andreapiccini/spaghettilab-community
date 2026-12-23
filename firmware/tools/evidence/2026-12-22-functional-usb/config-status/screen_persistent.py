import json,hashlib,traceback
from pathlib import Path
r=Path(__file__).resolve().parent;c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists();v={'completed':False,'scope':'Physical settings validation and read-only inventory/radio availability; no credentials, pairing, provisioning or radio activation','cases':[]}
def save():out.write_text(json.dumps(v,indent=2)+'\n')
def archive():
 a=c.black_box();raw=a.pop('data');a['data_sha256']=hashlib.sha256(raw).hexdigest();return a
def done(name,**data):v['cases'].append({'name':name,'passed':True,**data});save();print({'case_passed':name},flush=True)
def expect(name,fn,code):
 try:fn()
 except RuntimeError as e:
  assert f'0x{code:04x}' in str(e),str(e);done(name,error=str(e))
 else:raise AssertionError(name+' unexpectedly accepted')
try:
 assert str(c.hello().unique_id)=='30962499065124';assert c.status()['program_state']==0;v['boot_before']=int.from_bytes(c.read_setting(2),'little');assert v['boot_before']==399;v['archive_before']=archive();original=c.read_setting(0x30);assert original==bytes([2]*32)
 c.write_setting(0x30,original);assert c.read_setting(0x30)==original;done('Valid existing log configuration roundtrip')
 expect('Wrong settings length refused',lambda:c.write_setting(0x30,original[:-1]),0x0d02)
 bad=bytearray(original);bad[-1]=255;expect('Out-of-range log level refused',lambda:c.write_setting(0x30,bytes(bad)),0x0d02);assert c.read_setting(0x30)==original;done('Rejected settings leave previous configuration unchanged')
 value=c.read_setting(0x51);expect('System-only setting refuses Flow writer with unchanged value',lambda:c.write_setting(0x51,value),0x0d01);assert c.read_setting(0x51)==value
 expect('Unknown setting refused',lambda:c.read_setting(0xffff),0x0d01)
 roster=c.boards(timeout=5);v['roster']=roster;done('Reachable inventory snapshot contains local board',count=len(roster['boards']))
 response=c.request('radio_control',expected='radio_control',action=0);assert response.board==30962499065124 and not response.pairing_code and not response.ssid and not response.password;v['radio_availability']={'enabled':response.enabled,'paired':response.paired,'wifi_state':response.wifi_state,'ble_state':response.ble_state,'error':response.error};assert not response.enabled and response.wifi_state==0 and response.ble_state==0
 done('Radio status reports disabled transports without exposing credentials',status=v['radio_availability']);v['radio_hardware_qualification']='BLOCKED: protected radio storage/provisioning unavailable' if response.error else 'NOT EXECUTED: only read-only status, no radio transport test'
 v['completed']=True;save()
except BaseException as e:v['error']=repr(e);v['traceback']=traceback.format_exc();save();raise
finally:
 try:
  if c.read_setting(0x30)!=bytes([2]*32):c.set_log_levels(bytes([2]*32))
  rows=c.read_rows();s=c.status();assert s['program_state']==0 and s['board_mode']==1 and not s['running'];assert all(x['mode']==0 and x['state']==0 and not x['last_error'] for x in rows);assert int.from_bytes(c.read_setting(2),'little')==v['boot_before'];assert int.from_bytes(c.read_setting(3),'little')==0;v['archive_after']=archive();assert v['archive_after']==v['archive_before'];v['cleanup_completed']=True;print({'config_status_cases':len(v['cases']),'completed':v['completed'],'cleanup':True},flush=True)
 except BaseException as e:v['cleanup_error']=repr(e);raise
 finally:save()
