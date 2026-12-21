import json,re,sys
from pathlib import Path
r=Path(__file__).resolve().parent;name=sys.argv[1];p=r/('stack-'+name)/'result.json';d=json.loads(p.read_text());t=d['resume_trace'];s=d['syscall_trace'];assert s['version']==1
assert s['irq_us']==t['worst.irq_us'] and s['deadline_us']==t['worst.deadline_us']
signed=lambda x:(x+0x80000000)%0x100000000-0x80000000
v={'scope':'IRQ context only, separate diagnostic ON; does NOT identify all intervening work or prove causality of entire delay','valid':bool(s['flags']&1),'inside_syscall':bool(s['flags']&2),'pt0_wait_marked_armed':bool(t['worst.flags']&2),'irq_minus_due_us':signed(t['worst.irq_us']-t['worst.deadline_us']),'ready_minus_due_us':signed(t['worst.ready_us']-t['worst.deadline_us']),'vm_minus_due_us':signed(t['worst.resume_us']-t['worst.deadline_us']),'ready_to_vm_us':signed(t['worst.resume_us']-t['worst.ready_us']),'phase':t['worst.phase'],'irq_phase':t['worst.irq_phase'],'valid_resume_records':t['count'],'invalid_resume_records':t['invalid'],'invalid_irq_publications_lifetime':s['invalid_irq_samples'],'image_sha256':d['image_sha256']}
if v['valid'] and v['inside_syscall']:
 meta=s['context_meta'];v['protothread']=(meta>>16)-1;v['service_id']=meta&65535;v['vm_pc']=s['vm_pc'];assert 0<=v['protothread']<4
 services={int(a,0):b for a,b in re.findall(r'id: (0x[0-9A-Fa-f]+|[0-9]+), name: (\w+)',(r.parent/'cpu-diagnostic-counters/firmware/definitions/services.yaml').read_text())};v['service_name']=services[v['service_id']]
 map_={int(a):int(b) for a,b in (line.split() for line in (r/'diagnostic-trace/program-map.txt').read_text().splitlines())};line=map_[v['vm_pc']];text=(r/'diagnostic-trace/multi.sbs').read_text().splitlines()[line-1].strip();assert text=='SYSCALL '+v['service_name'];v['source_line']=line;v['instruction']=text
elif v['valid']:
 assert s['context_meta']==0 and s['vm_pc']==0;v['finding']='outside a syscall at sampled IRQ; later syscall or scheduler work NOT excluded'
else:v['finding']='incoherent or missing IRQ publication: no attribution'
(r/('analysis-'+name+'.json')).write_text(json.dumps(v,indent=2)+'\n');print(v)
