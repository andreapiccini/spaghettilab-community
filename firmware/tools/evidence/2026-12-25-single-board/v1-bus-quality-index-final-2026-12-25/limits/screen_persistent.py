import json as _guard_json
from pathlib import Path as _GuardPath
_guard_proof=_guard_json.loads((_GuardPath(__file__).resolve().parents[1]/'candidate-install-1/result.json').read_text())
assert _guard_proof['completed'] and _guard_proof['sdk_confirmation_observed'] and _guard_proof['image_sha256']=='5078be519ea0ef27d58a687708870ba9f1170537bc2beab5bcfba42fc48cbfc3'
import json,time,sys,hashlib,struct,traceback
from pathlib import Path
r=Path(__file__).resolve().parent;sys.path.insert(0,str(r.parent));from bench_common import *
c=EXISTING_CLIENT;out=r/'result.json';assert not out.exists();prior=json.loads((r.parent/'twenty/result.json').read_text());assert prior['functional_pass'] and prior['cleanup_completed']
v={'completed':False,'scope':'Same firmware, input-only16rows; largest admitted native captures and unchanged decimation rates, exact counts/byte lengths/mask; not electrical accuracy or external trigger qualification','cases':[],'faults':[]};loaded=False;old=c.notify
save=lambda:out.write_text(json.dumps(v,indent=2)+'\n')
def observe(m):
 old(m)
 if m.WhichOneof('body')=='fault':v['faults'].append({'code':m.fault.code,'rows':m.fault.rows});save()
def trial(name,mask,rate,duration,timeout=60):
 row={'name':name,'mask':mask,'rate_hz':rate,'duration_ms':duration,'completed':False};v['cases'].append(row);save();start=time.monotonic();a=c.capture(mask,False,rate,duration,pre_percent=0,timeout=timeout);data=a.pop('data');expected=rate*duration//1000;assert a['samples']==expected and len(data)==expected*2;assert all(not(x[0]&~mask) for x in struct.iter_unpack('<H',data));row.update(completed=True,capture={**a,'bytes':len(data),'sha256':hashlib.sha256(data).hexdigest()},host_seconds=time.monotonic()-start);assert not v['faults'];save();print({'digital_limit_pass':name,'samples':expected,'rate':rate},flush=True)
try:
 safe(c);assert not c.radio_control('status')['enabled'];v['boot_before']=int.from_bytes(c.read_setting(2),'little');v['crash_before']=int.from_bytes(c.read_setting(3),'little');v['archive_before']=archive(c);c.notify=observe;loaded=True;c.load(r/'inputs16.sbp');c.request('start',timeout=15);pump(c,1);snap=c.read_variables(0);assert snap['state']==5 and not snap['error_code'] and all(x==0 for x in snap['locals'][:16]);rows=c.read_rows();assert all(x['mode']==3 and not x['last_error'] for x in rows)
 trial('native262000-radioOFF',65535,1000000,262)
 trial('nominal262144-radioOFF',65535,4096,64000,timeout=120)
 v['both_ready']=start_both(c,{})
 for i in range(3):trial('native245000-both-'+str(i+1),65535,1000000,245)
 trial('maximum-loaned245984-both',65535,32000,7687)
 trial('100kHz-long150000-both',65535,100000,1500)
 trial('10kHz-long15000-both',65535,10000,1500)
 try:
  admission=c.capture(4,False,245985,1000,pre_percent=0,timeout=30)
 except RuntimeError as e:
  assert '0x0d03' in str(e),repr(e);v['cases'].append({'name':'above-loaned-budget-explicit-refusal','completed':True,'samples_requested':245985,'error':str(e)});save()
 else:
  raw=admission.pop('data');assert admission['samples']==245985 and len(raw)==491970;v['cases'].append({'name':'above-loaned-budget-admitted-complete-fallback','completed':True,'samples_requested':245985,'bytes':len(raw)});save()
 trial('small-capture-after-resource-refusal',4,1000000,15)
 trial('selected-even-rows-native',0x5555,1000000,150)
 trial('selected-odd-rows-native',0xaaaa,1000000,150)
 v['completed']=True
except BaseException as e:v['error']=repr(e);v['traceback']=traceback.format_exc();raise
finally:
 try:
  c.radio_control('stop');pump(c,.5)
  if loaded:clear_program(c)
  v['final_status']=safe(c);v['boot_after']=int.from_bytes(c.read_setting(2),'little');v['crash_after']=int.from_bytes(c.read_setting(3),'little');v['archive_after']=archive(c);assert v['boot_after']==v['boot_before'] and v['crash_after']==v['crash_before'] and v['archive_after']==v['archive_before'];v['cleanup_completed']=True
 except BaseException as e:v['cleanup_error']=repr(e);raise
 finally:c.notify=old;save()
