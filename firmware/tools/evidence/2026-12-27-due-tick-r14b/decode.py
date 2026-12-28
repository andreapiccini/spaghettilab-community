import json
from pathlib import Path
r=Path(__file__).resolve().parent/'timer-due-tick-r14b-2026-12-27';d=json.loads((r/'probe/trace-result.json').read_text());a=d['sbb_native_timer_report'];assert len(a)==664 and a[:2]==[8,1]
head=['version','frozen','seen','missed','invalid','early','over10','over40','over80','over100','firstOffset','minOffsetDelta','maxOffsetDelta','maxCalSpanCycles','maxSampleAgeUs','offsetJumps','lastCounter','calSpanOver2','historyShort','lastValidOffset','maxKernelSpan','allTickWithin40','lateTickWithin40','tickCopyChanged']
signed=lambda n: ((n+2**31)%2**32)-2**31
out={'scope':'Version8 original VM clock; calibration helper in IRAM. Phase and tick timing use post-sample calibration, bracket+1us uncertainty. Kernel interval is original routine only, not whole interrupt. Post-kernel is inclusive elapsed time, not exclusive context-switch CPU time. Peer PC at collection. No startup filtering.','header':dict(zip(head,a[:24])),'peaks':[]}
for k in ['minOffsetDelta','maxOffsetDelta']:out['header'][k]=signed(out['header'][k])
for i in range(8):
 p=a[24+i*80:24+(i+1)*80];peak=dict(zip(['extra','due','value','valueCycles','dueCycles','phaseAtDue','calBefore','calAfter','calTime','peerPcAtCollection','count','flags','tickBegin','tickEnd','tickYield','tickSequence'],p[:16]));assert peak['count']<=32
 peak['calibration_span_us']=(peak['calAfter']-peak['calBefore'])%2**32/240
 peak['kernel_span_us']=(peak['tickEnd']-peak['tickBegin'])%2**32/240
 peak['kernel_begin_vs_due_us_estimate']=signed(peak['tickBegin']-peak['dueCycles'])/240
 peak['after_kernel_to_sample_us_estimate']=signed(peak['valueCycles']-peak['tickEnd'])/240
 peak['marks']=[{'phase':p[17+2*j],'relative_to_due_us_estimate':signed(p[16+2*j]-peak['dueCycles'])/240} for j in range(peak['count'])]
 out['peaks'].append(peak)
out['complete_sample_coverage']=out['header']['missed']==0 and out['header']['seen']==out['header']['lastCounter']
(r/'phase-tick-summary.json').write_text(json.dumps(out,indent=2)+'\n');print(out['header'])
for p in out['peaks']: print({k:p[k] for k in ['extra','phaseAtDue','calibration_span_us','flags','kernel_begin_vs_due_us_estimate','kernel_span_us','tickYield','after_kernel_to_sample_us_estimate','marks']})
