"""Export only reviewed nonsecret result files; preserve existing campaign evidence."""
import json,hashlib,shutil
from pathlib import Path
root=Path(__file__).resolve().parent
repo=root.parent/'cpu-diagnostic-counters/firmware'
dest=repo/'tools/evidence/2026-12-24-usb-network-qualification'
dest.mkdir(parents=True,exist_ok=True)
names=['recorder-short-armed','recorder-hour-armed','recorder-hour-cable-retry','vm','events','events-retry','debug','settings','radio-cycles','normal-recovery','recorder-rollover','metadata','persistence','after-recorder','continue-after-events','continue-independent']
files={}
def export(source,relative):
 target=dest/relative;target.parent.mkdir(parents=True,exist_ok=True)
 shutil.copyfile(source,target)
 files[relative]={'bytes':target.stat().st_size,'sha256':hashlib.sha256(target.read_bytes()).hexdigest()}
for name in names:
 for leaf in ['result.json','screen_persistent.py']:
  source=root/name/leaf
  if source.exists():export(source,name+'/'+leaf)
for leaf in ['campaign-plan.json','cable-interruption.json','initial-screen-diagnosis.json','fixture-review.json','bench_common.py','build_vm_assets.py','write_report.py']:
 source=root/leaf
 if source.exists():export(source,leaf)
for source in (root/'vm/assets').glob('*.sbp'):export(source,'vm/assets/'+source.name)
export(root/'vm/assets/manifest.json','vm/assets/manifest.json')
for name in ['events','events-retry']:
 for leaf in ['events.sbs','events.sbp']:export(root/name/leaf,name+'/'+leaf)
for leaf in ['probe.py','screen_persistent.py','result.json','controller-result.json']:
 source=root/'fault-readonly'/leaf
 if source.exists():export(source,'fault-readonly/'+leaf)
for leaf in ['recover.sbs','recover.sbp']:export(root/'normal-recovery'/leaf,'normal-recovery/'+leaf)
export(root/'persistence/reset.py','persistence/reset.py')
for name in ['power','heap']:
 for leaf in ['probe.py','result.json']:
  source=root/'metadata'/name/leaf
  if source.exists():export(source,'metadata/'+name+'/'+leaf)
for folder in ['saved-program','after-delete']:
 source=root/'persistence'/folder/'result.json'
 if source.exists():export(source,'persistence/'+folder+'/result.json')
for leaf in ['signals.sbs','signals.sbp','parameters.json']:export(root/'recorder-hour-cable-retry'/leaf,'recorder-hour-cable-retry/'+leaf)
for leaf in ['signals.sbs','signals.sbp','parameters.json']:export(root/'recorder-rollover'/leaf,'recorder-rollover/'+leaf)
summary=(root/'campaign-summary.md').read_text()
manifest={'scope':'Curated results and fixture sources; no credentials, original board name, raw logs or full recorder trace exported. Full trace remains local and its hash is in result.json.','files':files}
(dest/'manifest.json').write_text(json.dumps(manifest,indent=2)+'\n')
suffix='''

## Interpretazione e copertura

Le prove di questa campagna usano la scheda fisica, non il simulatore. Il carico
recorder è distinto dalla precedente ora combinata VM/radio/catture già passata.
Le interruzioni del cavo e l'errore iniziale di armamento del banco sono conservati
come evidenze separate: non attestano un guasto del recorder e non sono una qualifica.

VM: aritmetica, flusso di controllo, buffer, trap isolate, verificatore e confine
del pacchetto da128KiB. Il conflitto PRG-01/70KB rimane aperto. Segnali: pubblicazioni
generate dalla VM, filtri, qualità GOOD/STALE e riuso; nessuna accuratezza elettrica
o raggiungibilità cluster dedotta. Debug: capacità e riuso degli slot; non prova
il costo di tutti i watchpoint attivati sotto il massimo carico.

RAM/stack e frammentazione con dati dettagliati, persistenza dopo riavvio/power-loss,
percorsi OTA/reset/watchdog e perdita reale del collegamento radio restano da
qualificare se non attestati da una distinta prova. Non confondere un campo
percentuale di occupazione memoria con i byte o il massimo blocco libero.

Evidenze curate: [manifest](evidence/2026-12-24-usb-network-qualification/manifest.json).
Le sottocartelle contengono risultati e fixture; i percorsi originali nei sorgenti
sono quelli del banco locale e non costituiscono un runner portabile autonomo.
I file privati e i log integrali non vengono esportati. Nessun push automatico,
tag, release o promozione del profilo firmware è eseguito da questo rapporto.

Per il banco esterno e le restanti campagne vedere
[collaudi singola scheda ancora aperti](SINGLE_BOARD_REMAINING_2026-12-24.md).
'''
(repo/'tools/USB_NETWORK_QUALIFICATION_2026-12-24.md').write_text(summary+suffix)
planfile=repo/'tools/collaudo_funzioni_plan.json'
plan=json.loads(planfile.read_text())
groups=[]
for name in ['recorder-hour-cable-retry','vm','events','events-retry','debug','settings','radio-cycles','normal-recovery','recorder-rollover','metadata','persistence']:
 source=root/name/'result.json'
 if not source.exists():groups.append({'group':name,'status':'NOT_RUN'});continue
 result=json.loads(source.read_text())
 passed=result.get('completed') and result.get('cleanup_completed') and not result.get('error') and not result.get('cleanup_error')
 groups.append({'group':name,'status':'PASSED' if passed else 'FAILED_OR_INCOMPLETE','cleanup_confirmed':bool(result.get('cleanup_completed') and not result.get('cleanup_error')),'cases_passed':sum(bool(case.get('passed')) for case in result.get('cases',[])),'result':'tools/evidence/2026-12-24-usb-network-qualification/'+name+'/result.json'})
plan['usb_network_qualification_2026_12_24']={'report':'tools/USB_NETWORK_QUALIFICATION_2026-12-24.md','image_sha256':json.loads((root/'campaign-plan.json').read_text())['expected_image_sha256'],'groups':groups,'all_functions_physically_qualified':False,'original_criteria_not_auto_closed':True}
planfile.write_text(json.dumps(plan,ensure_ascii=False,indent=2)+'\n')
print('Qualification report and curated evidence saved; no commit/push performed',flush=True)
