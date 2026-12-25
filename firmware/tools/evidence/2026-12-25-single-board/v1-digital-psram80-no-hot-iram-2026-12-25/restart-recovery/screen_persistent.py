import json,time,sys,traceback,struct
from pathlib import Path
r=Path(__file__).resolve().parent;sys.path.insert(0,str(r.parent));from bench_common import *
c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists();v={'completed':False,'scope':'Bounded recovery and ten radio stop/start cycles with ADC, exact errors preserved, no reset or parameter changes','cycles':[],'faults':[],'logs':[]};loaded=False;old=c.notify
save=lambda:out.write_text(json.dumps(v,indent=2)+'\n')
def observe(m):
 old(m)
 if m.WhichOneof('body')=='fault':v['faults'].append({'code':m.fault.code,'rows':m.fault.rows})
 if m.WhichOneof('body')=='log' and len(m.log.records)%16==0:
  for x in struct.iter_unpack('<IHBBii',m.log.records):v['logs'].append(list(x))
try:
 safe(c);v['boot_before']=int.from_bytes(c.read_setting(2),'little');v['archive_before']=archive(c);v['initial_radio']=c.radio_control('status');c.notify=observe;c.radio_control('stop');pump(c,1);assert not c.radio_control('status')['enabled'];loaded=True;setup_capture(c)
 for i in range(10):
  row={'index':i+1};v['cycles'].append(row);save();c.radio_control('stop');pump(c,1);row['stopped']=c.radio_control('status');assert row['stopped']['wifi_state']==row['stopped']['ble_state']==0;row['ready']=start_both(c,row);row['capture']=capture(c);assert not v['faults'];row['completed']=True;save();print({'radio_cycle_pass':i+1},flush=True)
 v['completed']=True
except BaseException as e:v['error']=repr(e);v['traceback']=traceback.format_exc();raise
finally:
 try:
  c.radio_control('stop');pump(c,1)
  if loaded:clear_program(c)
  v['final_status']=safe(c);v['radio_final']=c.radio_control('status');v['boot_after']=int.from_bytes(c.read_setting(2),'little');v['archive_after']=archive(c);assert v['boot_after']==v['boot_before'] and v['archive_after']==v['archive_before'];v['cleanup_completed']=True
 finally:c.notify=old;save()
