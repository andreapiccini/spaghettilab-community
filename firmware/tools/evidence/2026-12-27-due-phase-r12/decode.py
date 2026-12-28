import json
from pathlib import Path
r=Path(__file__).resolve().parent/'timer-due-phase-r12-2026-12-27'
d=json.loads((r/'probe/trace-result.json').read_text());a=d['sbb_native_timer_report'];assert len(a)==628 and a[:2]==[6,1]
head=['version','frozen','seen','missed','invalid','early','over10','over40','over80','over100','firstOffset','minOffsetDelta','maxOffsetDelta','maxCalSpanCycles','maxSampleAgeUs','offsetJumps','lastCounter','calSpanOver2','historyShort','lastValidOffset']
signed=lambda n: ((n+2**31)%2**32)-2**31
out={'scope':'Version6 Flash fixture polling, original VM clock. Cycle reconstruction is an estimate with bracket and 1us quantization uncertainty, not IRQ timestamp','header':dict(zip(head,a[:20])),'peaks':[]}
for k in ['minOffsetDelta','maxOffsetDelta']:out['header'][k]=signed(out['header'][k])
for i in range(8):
 p=a[20+i*76:20+(i+1)*76];peak=dict(zip(['extra','due','value','valueCycles','dueCycles','phaseAtDue','calBefore','calAfter','calTime','peerPcAtCollection','count','flags'],p[:12]));assert peak['count']<=32
 peak['calibration_span_us']=(peak['calAfter']-peak['calBefore'])%2**32/240
 peak['marks']=[{'phase':p[13+2*j],'relative_to_due_us_estimate':signed(p[12+2*j]-peak['dueCycles'])/240} for j in range(peak['count'])]
 out['peaks'].append(peak)
out['complete_sample_coverage']=out['header']['missed']==0 and out['header']['seen']==out['header']['lastCounter']
(r/'phase-summary.json').write_text(json.dumps(out,indent=2)+'\n')
print(out['header'])
for p in out['peaks']: print({k:p[k] for k in ['extra','phaseAtDue','calibration_span_us','flags','marks']})
