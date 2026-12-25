from pathlib import Path
import json,hashlib
w=Path(__file__).resolve().parent;f=w/'cpu-diagnostic-counters/firmware';root='v1-single-board-consolidated-2026-12-25';r=w/root
def read(name):
 p=r/name
 return json.loads(p.read_text()) if p.is_file() else None
def label(v):
 if not v:return 'DA ESEGUIRE'
 if v.get('blocked'):return 'BLOCCATO'
 if not v.get('completed'):return 'FALLITO' if v.get('error') else ('CRITERIO NON SUPERATO' if v.get('cleanup_completed') else 'IN CORSO')
 if any(v.get(k) is False for k in ['criterion_passed','functional_pass','observed_pass']):return 'CRITERIO NON SUPERATO'
 return 'SUPERATO'
def link(name,variant=root):return f'[evidenza](evidence/2026-12-25-single-board/{variant}/{name})'
b=read('candidate-build.json');image=b['image'];rows=[('GATT sul candidato esatto','ble-retry/mac-locked.json'),('Scrittura impostazione con digitale armato e due radio','flash-write-load/result.json'),('Installazione e conferma SDK','candidate-install-1/result.json'),('Prime 3 catture digitali150k/1MHz','short/result.json'),('20 catture digitali consecutive','twenty/result.json'),('Capacità, frequenze e maschere:12casi','limits/result.json'),('Triggerlivello/preistoria:4casi','trigger-level/result.json'),('Rifiuto OTA:2casi','ota-negative/result.json'),('VM:17casi,128KiB','vm/result.json'),('Segnali/eventi:15casi','events-retry/result.json'),('Debug:11casi','debug-retry/result.json'),('Impostazioni:17casi','settings/result.json'),('Recorder16segnali/60s','recorder/result.json'),('TCP60s+ADC15k×3+digitale150k','tcp-retry/result.json'),('ADC2 con due radio e rifiutoDMA','adc2-both/result.json'),('Errore rete/Stop/recupero con ADC','radio-negative-retry/result.json'),('RAM/stack prima delbootpulito','memory-stack-retry/controller-result.json'),('OTA ordinaria per bootpulito','candidate-install-2/result.json'),('TCP dopo bootpulito','tcp-protected/result.json'),('ADC2 dopo bootpulito','adc2-protected/result.json'),('Ora combinata senzaJTAG','hour-retry/result.json'),('RAM/stack dopo Stop/Delete,radioREADY','after-hour/result.json'),('10resetnormali','warm-resets/result.json'),('Recuperoautomatico65sVM','healthy-recovery/result.json'),('UltimaOTAordinaria dopo tutte le sonde','candidate-install-3/result.json'),('GuardiafinaleUSB10s','final-guard/result.json')]
text=f'''# Singola Backbone: consolidamento USB/rete — campagna 25 dicembre 2026

Questo rapporto distingue prove eseguite, criteri non superati e prove che
richiedono intervento. Non chiude indistintamente i 106 ticket/256 criteri,
non autorizza una release e non garantisce tempi massimi per ogni applicazione.

## Profilo selezionato

Immagine `{image['sha256']}`, {image['bytes']} B, preset `v1-candidate`,
ESP-IDF5.5.4. CPU240MHz,flash80MHz,PSRAM80MHz. Nessuna sonda o self-test
aggiuntivo attivo; `ROW_RUNTIME_PENDING_HINT=ON`, `BUS_QUALITY_SCAN_INDEX=OFF`.
La selezione R19 ha sezioni eseguibili e dati identici al R17 confrontato
sulla scheda; identità di build distinta e nuove verifiche fisiche sotto.
{link('code-identity.json')}.

Una sola scheda di banco **BENCH-01**, senza U77/CH446, sola USB e rete;
nessun sensore, carico o strumento. I risultati digitali verificano flusso,
conteggi, maschere e riuso: ingressi statici non provano fedeltà dei fronti.

## Modifiche e decisioni

- Copie digitali a blocchi, FIFO diretta e percorso nativo, poi PSRAM80MHz:
  catture lunghe senza ridurre il flusso grezzo1MHz/16bit, gli8×4032B DMA,
  la FIFO8192campioni o la finestra massima262144campioni. Il DMA prende in
  prestito una coda disgiunta dell'arena esistente quando disponibile;
  i casi che non entrano devono essere rifiutati, senza tagliare il dato.
- Wi-Fi a priorità3, mantenendo sampler4,Safety5 e I2C/base4/boostcritico24.
  Migliora il caso DMA già armato durante l'associazione; i tentativi falliti
  restano sotto. Non è garanzia di disponibilità dell'access point.
- Una maschera atomica privata pubblicata sotto il mutex delle righe evita
  scansioni e lock senza lavori pendenti. Completamenti, guasti, recheck e
  recovery vengono sempre eseguiti; i percorsi attivi e tutte le verifiche
  fisiche, soglie, frequenze, timeout, capacità e notifiche sono preservati.
  Nessun aumento complessivo di RAM statica misurato (il nuovo word usa
  padding), stack massimo aggiuntivo16B; nessun nuovo task o buffer.
- L'ottimizzazione R18 sulla qualità dei segnali **non è selezionata**:
  media41.91µs contro40.23µs R17, quindi beneficio non dimostrato. Il ramo
  sperimentale resta OFF. Il profilo ha256topic,256iscrizioni e48subscriber;
  l'indice opzionale delle iscrizioni resta OFF, senza aggiungere1024B.
- Solo `ESP_ERR_OTA_VALIDATE_FAILED` è tradotto in `FW_INVALID_IMAGE`; gli
  altri errori conservano HAL_IO. Nessuna verifica immagine/chiave/rollback
  rimossa. L'iniezione di un errore fisico di scrittura non è stata fatta.

[Piani e tentativi, inclusi quelli respinti](../docs/architecture/EXPERIMENT_DIGITAL_CAPTURE_BLOCK_2026-12-25.md).
[Contratto OTA](../docs/architecture/OTA_INVALID_IMAGE_ERROR_MAPPING_2026-12-25.md).
Il consenso è la delega corrente dell'utente a risolvere autonomamente i
collaudi USB/rete, documentando le modifiche e preservando le funzioni;
non è un'approvazione permanente di future architetture o di una release.

## Prove sullo stesso R19

| Gruppo | Esito | Prova |
|---|---|---|
'''
for name,path in rows:text+=f'| {name} | {label(read(path))} | {link(path)} |\n'
text+='\n## Timer: media e code, senza compensare i fallimenti\n\n'
text+='| Finestra60s | Esito criterio | Attese | Extra medioµs | Maxµs | Oltre+1ms | Anticipi |\n|---|---|---:|---:|---:|---:|---:|\n';timers=[]
for name in ['timer','timer-retry','timer-protected','timer-repeat-4','timer-repeat-5']:
 v=read(name+'/result.json');z=v.get('timing') if v else None
 if z and v.get('completed'):
  timers.append({'path':name+'/result.json','criterion_passed':v['criterion_passed'],'timing':z});text+=f"| {link(name+'/result.json')} | {label(v)} | {z['samples']} | {z['mean_extra_us']:.3f} | {z['max_extra_us']} | {z['over_1000us']} | {z['early_count']} |\n"
 else:text+=f'| {name} | {label(v)} | — | — | — | — | — |\n'
if timers:
 count=sum(x['timing']['samples'] for x in timers);total=sum(x['timing']['sum_extra_us'] for x in timers);late=sum(x['timing']['over_1000us'] for x in timers);max_=max(x['timing']['max_extra_us'] for x in timers)
 text+=f'\nFinestre completate {len(timers)}/5: {count}attese, extra medio ponderato{total/count:.3f}µs, massimo{max_}µs, {late}casi oltre+1ms. Una finestra con un picco resta non superata: le altre non la compensano.\n'
text+='''
L'extra si aggiunge al tempo richiesto:1ms+40µs è circa1.04ms. Le attese
ripetute relative includono anche il lavoro tra le chiamate; un timer
cadenzato su scadenze assolute conserva la fase. Queste prove usano il
programma originale con un secondo programma di calcolo e due radio READY.
Non sono una garanzia per driver a microsecondi: per segnali precisi usare
le periferiche previste, non un ritardo VM come generatore di forma d'onda.

Storico da conservare: R15 ha5finestre/139875attese, media43.9095µs e un
picco20729µs; R17, con codice eseguibile uguale al R19, ha avuto1353µs su
29153attese. La causa del picco20.7ms non è provata. Le sonde hanno attribuito
un diverso ritardo1.6ms al mutex delle righe e mostrato che il nuovo hint
rimuove quel percorso inattivo; non dimostrano l'origine di ogni coda rara.
Il codice conferma un percorso da verificare: dopo i5s di prova il
ProgramManager ricevePM_TRIAL_OK e scrive digest,nome,slot tramite settings_write
sincrona/nvs_set_blob+nvs_commit. Claude ha confrontato due picchi storici che
iniziano entrambi intorno a5,004s: una cancellazione di paginaNVS è plausibile,
ma non misurata in coincidenza con quei picchi. Una diagnosi futura deve
registrare soltanto inizio/durata/chiave/esito, senza valori o segreti;
non rimuovere conferma o rollback per evitarla. Nessuna modifica inserita
nell'oraR19 per questa ipotesi. Il criterio sui picchi rimane esplicito,
non sono state allargate tolleranze.
La presentazione preventiva in Flow resta da concordare: frequenza/valore
osservati e condizioni, senza promettere assenza di errori o usare un generico
“tempi non verificati”.
'''
text+='\n## Riconnessioni e radio\n\n'
for name in ['overlap','overlap-repeat']:
 v=read(name+'/result.json')
 if v:
  successes=sum(bool(x.get('completed')) for x in v.get('cycles',[]));text+=f"- {link(name+'/result.json')}: **{label(v)}**, {successes}cicli completati su{len(v.get('cycles',[]))}iniziati; errore `{v.get('error','nessuno')}`. Nessun tentativo viene cancellato dal conteggio.\n"
 else:text+=f'- {name}: da eseguire.\n'
text+='''
Un `wifi_state ERROR` non è automaticamente un errore DMA o di memoria.
Nella variante diagnostica R16 è stato osservato anche il motivo SDK201
(access point non trovato), con inizializzazione valida e zero allocazioni
fallite. Non si può attribuire retroattivamente quel motivo a un tentativo
R19 senza la sonda. I tentativi di setup separati sono conservati nei JSONL;
non estendono il timeout del firmware. GATT dati sul profilo finale richiede
Mac sbloccato/abbinamento: non è attestato da BLE READY o dal solo trafficoTCP.
Lo storico GATT60s con3ADC15k su R1 rimane valido per quell'immagine.
'''
h=read('hour-retry/result.json');m=read('after-hour/result.json')
text+='\n## Ora combinata, RAM e watchdog\n\n'
if h and h.get('completed'):
 text+=f"R19: **SUPERATA**, {h['elapsed']:.3f}s,{h['captures']}acquisizioni ({h['analog_captures']}ADC15k/{h['digital_captures']}digitali150k), {h['sample_bytes']}B consegnati, massimo heap osservato{h['memory_percent_max']:.5f}%. Safety: `{h['safety_events']}`; boot/crash/archivio invariati secondo i controlli del risultato.\n"
else:text+='Ora R19: **'+label(h)+'**. Non usare l\'ora R15 come prova di questa nuova immagine.\n'
if m and m.get('completed'):
 z=m['memory'];text+=f"\nDopo Stop/Delete, con gli stessi driver radio ancora READY: interna ordinaria libera{z['ordinary_internal_free_bytes']}B, blocco massimo{z['ordinary_internal_largest_allocable_bytes']}B, minimo conservativo{z['ordinary_internal_minimum_free_sum_bytes']}B; PSRAM libera{z['psram_free_bytes']}B, blocco massimo{z['psram_largest_allocable_bytes']}B, minimo{z['psram_minimum_free_sum_bytes']}B. Minimi sommati per regione, non necessariamente simultanei; RTC distinta. Il margine con tutto acceso è stretto: nuove funzioni richiedono budget e misura, non basta che un'allocazione riesca.\n"
 text+=f"\nPower: `{m.get('power_retry_words')}`, failure pendenti{m.get('power_pending_failures')}, storia Safety{m.get('safety_history_count')}, ultimoerroreDMA{m.get('last_digital_dma_failure')}. {link('after-hour/result.json')}\n"
text+='''
Il primo R15 ha superato3602.101s/574acquisizioni e Power/Safety zero; resta
un riferimento distinto. OpenOCD disabilitaIWDT/TWDT quando ferma i core e
non li riattiva alresume: le vecchie ore precedute daJTAG conservano dati
funzionali, ma non provano indipendentemente WDT attivo. Le nuove finestre
seguono OTA ordinaria/confermaSDK, senzaJTAG nella finestra. RAM solo dopo
Stop/Delete; ultima OTA ordinaria dopo tutte le sonde prima della consegna.
'''
for variant,name,path in [('v1-bench-final-2026-12-25','Primo banco: console non osservata, watchdog non eseguito','trial/result.json'),('v1-bench-console-2026-12-25','Console corretta: primo script con valore atteso sbagliato','trial/result.json'),('v1-bench-console-2026-12-25','Watchdog e rollback, script corretto da definitions/errors.yaml','trial-verified/result.json'),('v1-bench-console-2026-12-25','Riavvio comandato e rollback','trial-restart/result.json')]:
 p=w/variant/path;v=json.loads(p.read_text()) if p.is_file() else None;text+=f"\n{name}: **{label(v)}**. {link(path,variant)}.\n"
text+='\nIl primo banco ha richiesto la reinizializzazione della sola USB del target: successivamente identificato esatto R19, SDK reset3/guardia0 e Standby. Nessun watchdog intenzionale era ancora stato eseguito. Il secondo banco usa stdin/stdout non bufferizzati; il fallimento originale resta distinto. La guardia SDK non è stata disarmata né confermata sul banco.\n'
text+='\n## Controlli del sorgente e della build\n\n'
text+='Regressioni host mirate: 12 gruppi della campagna precedente e 5 gruppi RowManager/bus/settings/manual rows/Scheduler sulla selezione RowHintON/BusQualityOFF superati. Superato anche il gruppo esistente del parser/console dopo la correzione diagnostica di buffering. Non sono misure di timing MCU. I differenziali del ring/trigger con UBSan sono superati; ASan non attestato. Controlli sul vero ELF R19: posizionamento ISR alert e sampler, cache e budget IRAM, stack aggiuntivo massimo16B; sezioni di codice/dati uguali al R17 confrontato.\n\n'
text+=link('result.json','v1-row-bus-host-checks-2026-12-25')+'; '+link('targeted-final.xml','v1-single-board-host-checks-2026-12-25')+'; '+link('linked-checks.json')+'; '+link('frame-budget.json')+'.\n'
text+='''
## Restanti limiti e ripresa

- Nessun tag/releaseV1. Restano i criteri temporali non superati e GATT sul
  profilo finale; un errore non viene cancellato perché la media è buona.
- Accuratezza ADC, fronti/trigger su segnale noto, PWM/RMT/IRQ e bus esterni
  richiedono sorgenti, strumenti o periferiche. Power/Safety sotto carico
  reale richiedono il banco; CAN/cluster altre schede, matrice una varianteU77.
- Coldboot e perdita di alimentazione controllata richiedono intervento;
  dieci reset normali non equivalgono a dieci interruzioni dell'alimentazione.
- PRG-01 e gli altri criteri originali non coperti restano aperti. Profili
  risorse, clock160/adattivo, MCP e riconnessione/manifesto Flow restano backlog.
- Build: `cmake --preset v1-candidate`, poi `cmake --build --preset v1-candidate`,
  con SDK5.5.4 e dipendenze documentati. Le preset storiche non riproducono il
  candidato; non usare cacheSDK mutabili come artefatti da caricare.
- Le copie pubbliche di banco sono anonimizzate: identità/percorsi/rete vanno
  configurati per il proprio banco. Originali e relativi hash restano locali;
  tempi, conteggi, hash firmware e fallimenti non vengono modificati.

[Manifesto evidenze](evidence/2026-12-25-single-board/MANIFEST.json).
Nessuna credenziale, chiave, cattura seriale grezza o immagine firmware nelle
evidenze. I controlli host sono regressioni funzionali, non prove di timing
MCU o di sicurezza elettrica. ASan non attestato; UBSan dei differenziali e
le regressioni mirate sono distinti dai collaudi fisici.
'''
(f/'tools/DIGITAL_CAPTURE_2026-12-25.md').write_text(text)
p=f/'tools/collaudo_funzioni_plan.json';v=json.loads(p.read_text());before=hashlib.sha256(json.dumps(v['coverage_106_tickets_256_criteria'],sort_keys=True).encode()).hexdigest();v['single_board_qualification_2026_12_25']={'report':'DIGITAL_CAPTURE_2026-12-25.md','final_image_sha256':image['sha256'],'profile':'v1-candidate','results':[{'group':n,'path':p,'status':label(read(p))} for n,p in rows],'timing_windows':timers,'gatt':'not_repeated_on_final_profile_requires_Mac_interaction','thresholds_unchanged':True,'original_coverage_unchanged':True,'no_release_or_tag':True};assert before==hashlib.sha256(json.dumps(v['coverage_106_tickets_256_criteria'],sort_keys=True).encode()).hexdigest();p.write_text(json.dumps(v,indent=2,ensure_ascii=False)+'\n');print({'report':root,'groups':len(rows),'completed_timing_windows':len(timers),'original_coverage_unchanged':True})
