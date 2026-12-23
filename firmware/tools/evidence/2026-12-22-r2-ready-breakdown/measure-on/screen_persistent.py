import json,runpy,struct,time,hashlib
from pathlib import Path
r=Path(__file__).resolve().parent;w=r.parent.parent;c=EXISTING_CLIENT
proof=json.loads((r.parent/'candidate-install-1/result.json').read_text());assert proof['completed'] and proof['sdk_confirmation_observed']
assert str(c.hello().unique_id)=='30962499065124'
assets=w/'v1-r2-sustained-delay-2026-12-22';asset=json.loads((assets/'asset-manifest.json').read_text())
rows=[];original_notify=c.notify

def collect(m):
 if m.WhichOneof('body')=='log':
  for stamp,code,source,lb,a,b in struct.iter_unpack('<IHBBii',m.log.records):
   if source==7 and (0xCE00<=code<=0xCE2F):rows.append(dict(timestamp_ms=stamp,code=code,a=a&0xffffffff,b=b&0xffffffff))
 original_notify(m)
c.notify=collect
try:
 m=runpy.run_path(str(r/'controller.py'));v=m['run'](c,assets/'sustained.sbp',r/'result.json',expected_uid='30962499065124',expected_package_sha256=asset['package_sha256'])
 if True:
  rows.clear()
  levels=bytearray(c.read_setting(0x30));levels[7]=1;c.set_log_levels(levels)
  until=time.monotonic()+2
  while time.monotonic()<until:c.keepalive();c.receive()
  (r/'causal-raw-report.json').write_text(json.dumps(rows,indent=2)+'\n')
  report={x['code']:x for x in rows};required=list(range(0xCE00,0xCE0B))+list(range(0xCE10,0xCE17))+[0xCE1E,0xCE1F,0xCE20,0xCE21,0xCE22,0xCE23];assert all(x in report for x in required),(sorted(report),required)
  # Each report is unique; never merge different windows.
  assert len(rows)==len(required)
  assert report[0xCE1E]['a']==0 and report[0xCE1F]['a']==3
  count=report[0xCE00]['a'];assert count==v['timing']['samples'];assert report[0xCE03]['a']==v['timing']['sum_extra_us'];assert report[0xCE0A]['a']==0
  matched=report[0xCE01]['a'];assert matched+report[0xCE01]['b']==count and report[0xCE02]['a']+report[0xCE02]['b']==matched and report[0xCE00]['b']==0
  sums=[report[0xCE05]['a'],report[0xCE05]['b'],report[0xCE06]['a'],report[0xCE06]['b']]
  phases=[n for code in range(0xCE10,0xCE17) for n in (report[code]['a'],report[code]['b'])];assert sum(phases)==v['timing']['sum_extra_us']
  d={'completed':True,'scope':'Same wait population: exact total sum equality with VM aggregates; correlated IRQ subset separate; receive API spanning IRQ is not proof of kernel-blocked state','rows':rows,'registry_excluded':False,'count':count,'invalid':report[0xCE00]['b'],'matched_irq':matched,'missing_irq':report[0xCE01]['b'],'total_mean_extra_us':v['timing']['mean_extra_us'],'stage_mean_us_correlated_subset':[x/matched for x in sums] if matched else None,'receive_span_count':report[0xCE02]['a'],'other_receive_count':report[0xCE02]['b'],'receive_split_means_us':[report[0xCE09]['a']/report[0xCE02]['a'],report[0xCE09]['b']/report[0xCE02]['a']] if report[0xCE02]['a'] else None,'phase_mean_us_all':[x/count for x in phases],'canceled':report[0xCE04]['b'],'phase_mismatches':report[0xCE0A]['a'],'rejected_irq':report[0xCE0A]['b']};ready_count=report[0xCE20]['a'];poll_count=report[0xCE20]['b'];assert 0<=poll_count<=ready_count<=matched
  ready_sums=[report[0xCE21]['a'],report[0xCE21]['b'],report[0xCE22]['a'],report[0xCE22]['b']];poll_sums=[report[0xCE23]['a'],report[0xCE23]['b']]
  if ready_count==matched:assert sum(ready_sums)==report[0xCE05]['b']
  if poll_count==ready_count:assert sum(poll_sums)==ready_sums[0]
  d.update(ready_parts_count=ready_count,poll_parts_count=poll_count,ready_parts_labels=['IRQ_to_checkpoint','drain_commands','admission_guards','wake_waits_to_READY'],ready_parts_mean_us=[x/ready_count for x in ready_sums] if ready_count else None,poll_parts_labels=['IRQ_to_VM_pending_poll','VM_poll_to_checkpoint'],poll_parts_mean_us=[x/poll_count for x in poll_sums] if poll_count else None)
  (r/'causal-report.json').write_text(json.dumps(d,indent=2)+'\n');print(d,flush=True)
finally:
 c.notify=original_notify;c.set_log_levels(bytes([2]*32))
