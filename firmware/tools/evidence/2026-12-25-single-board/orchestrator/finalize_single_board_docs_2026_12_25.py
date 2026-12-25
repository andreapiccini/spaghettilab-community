"""Finalize only after physical delivery guard; preserve failures and original grid."""
from pathlib import Path
import json,datetime,subprocess,hashlib
w=Path(__file__).resolve().parent;f=w/'cpu-diagnostic-counters/firmware';root='v1-single-board-consolidated-2026-12-25';r=w/root
def read(name):return json.loads((r/name).read_text())
g=read('final-guard/result.json');assert g['completed'];h=read('hour-retry/result.json');assert h['completed'];m=read('after-hour/result.json');assert m['completed'];memory=m['memory']
b=json.loads((w/'v1-bench-console-2026-12-25/trial-verified/result.json').read_text());restart=json.loads((w/'v1-bench-console-2026-12-25/trial-restart/result.json').read_text());assert b['watchdog_and_rollback_pass'] and restart['completed'];assert read('warm-resets/result.json')['completed'] and read('healthy-recovery/result.json')['completed']
windows=[{'path':name+'/result.json',**read(name+'/result.json')} for name in ['timer','timer-retry','timer-protected','timer-repeat-4','timer-repeat-5']];assert all(x['completed'] for x in windows)
a={'samples':sum(x['timing']['samples'] for x in windows),'sum_extra_us':sum(x['timing']['sum_extra_us'] for x in windows),'max_extra_us':max(x['timing']['max_extra_us'] for x in windows),'early_count':sum(x['timing']['early_count'] for x in windows),'over_1000us':sum(x['timing']['over_1000us'] for x in windows),'all_window_criteria_passed':all(x['criterion_passed'] for x in windows)};a['mean_extra_us']=a['sum_extra_us']/a['samples']
associations=[]
for name in ['overlap','overlap-repeat']:
 v=read(name+'/result.json');associations.append({'path':name+'/result.json','completed':v['completed'],'successes':sum(bool(x.get('completed')) for x in v.get('cycles',[])),'attempts':len(v.get('cycles',[])),'error':v.get('error'),'cleanup_completed':v.get('cleanup_completed'),'faults':v.get('faults')})
subprocess.run(['python3',str(w/'write_final_campaign_report_2026_12_25.py')],check=True)
image=g['image_sha256'];passed=sum(x['successes'] for x in associations);attempts=sum(x['attempts'] for x in associations)
text=f'''# Ripresa firmware — 25 dicembre 2026

Leggere questo stato prima dei vecchi NEXT e delle cronologie. Il [rapporto completo](DIGITAL_CAPTURE_2026-12-25.md) contiene esiti, tentativi falliti e riferimenti alle evidenze.

## Consegna

- Branch `firmware/cpu-diagnostic-counters`; nessun tag, release o modifica a main.
- Immagine `{image}`, preset `v1-candidate`, ESP-IDF 5.5.4.
- CPU 240 MHz, flash 80 MHz, PSRAM 80 MHz; progetto Performance, SDK Debug con protezioni conservate.
- Wi-Fi priorità 3, sampler 4, Safety 5; I2C base 4 con boost critico 24. Nessuna frequenza, capacità o soglia ridotta.
- Hint privato Runtime righe ON; esperimento indice qualità bus OFF perché non ha migliorato la media. Tutte le sonde/self-test aggiuntivi OFF.
- Ultima OTA ordinaria e conferma SDK dopo tutte le sonde JTAG. Guardia USB {g['seconds']:.1f} s superata, nessun JTAG successivo.
- Ultimo boot {g['boot_after']}, contatore crash {g['crash_after']}, VM ferma, programma rimosso, radio spente e 16 righe isolate.
- Banco BENCH-01: sola USB/rete, senza U77/CH446, sensori, carichi o strumenti. Credenziali e identità reali non pubblicate.

Il registro del proprietario USB conserva anche i fallimenti storici: il suo `requires_attention` non viene cancellato per rendere verde la consegna. Per lo stato finale usare la guardia finale e il riepilogo di questa immagine, mantenendo aperti i criteri indicati sotto.

## Risultati principali

L'ora sull'immagine consegnata è **superata**: {h['elapsed']:.3f} s, {h['captures']} acquisizioni ({h['analog_captures']} ADC da 15.000 campioni e {h['digital_captures']} digitali da 150.000), {h['sample_bytes']} B consegnati, VM 10/20 ms e due radio READY. Dati via USB; nessun JTAG nella finestra. Massimo heap osservato {h['memory_percent_max']:.5f}%; nessun evento Safety o nuovo reset/crash nel carico provato.

Superati anche VM (17 casi), eventi/segnali (15), debug (11), impostazioni (17), recorder 16 segnali/60 s, catture digitali lunghe e limiti/maschere/trigger, TCP con due radio e ADC, ADC2 oneshot e rifiuto DMA previsto, OTA negativa. Il rapporto distingue ogni esito e gli errori di preparazione dei test.

Le cinque finestre timer da 60 s contano {a['samples']} attese: **extra medio {a['mean_extra_us']:.3f} microsecondi**, massimo {a['max_extra_us']} microsecondi, {a['over_1000us']} casi oltre +1 ms, {a['early_count']} anticipi. Tutti i criteri delle finestre superati: **{'SÌ' if a['all_window_criteria_passed'] else 'NO'}**. La media buona non cancella le code: il requisito stretto resta aperto se anche una finestra fallisce. L'extra si aggiunge al ritardo richiesto. Il vecchio picco R15 da 20,729 ms resta storico e senza causa dimostrata; non attribuirlo automaticamente al lock righe.

Associazioni Wi-Fi con DMA già armato: {passed} riuscite su {attempts} tentativi iniziati, con gli errori di rete conservati. **Non dichiarare 20/20** o connessione sempre garantita. Una inizializzazione valida e zero errori di allocazione non provano che ogni errore di rete abbia la stessa causa; il motivo SDK 201 è stato misurato su R16, non retroattivamente su tutti i casi.

Watchdog intenzionale e rollback SDK: **{'superati' if b['watchdog_and_rollback_pass'] else 'non superati'}**; clock/timer banco: **{'superati' if b['completed'] else 'non superati'}**. Dieci reset normali, recupero automatico del contatore dopo intervallo sano e riavvio comandato/rollback verificati. Non sono prove di interruzione dell'alimentazione.

## RAM e protezioni

Dopo l'ora e Stop/Delete, con gli stessi driver radio ancora READY:

| Memoria | Libera | Blocco massimo | Minimo conservativo |
|---|---:|---:|---:|
| Interna ordinaria | {memory['ordinary_internal_free_bytes']} B | {memory['ordinary_internal_largest_allocable_bytes']} B | {memory['ordinary_internal_minimum_free_sum_bytes']} B |
| PSRAM | {memory['psram_free_bytes']} B | {memory['psram_largest_allocable_bytes']} B | {memory['psram_minimum_free_sum_bytes']} B |

I minimi per regione non sono necessariamente simultanei; RTC distinta. Il margine con tutto acceso è stretto: non è RAM garantita alle future applicazioni. Nuove funzioni richiedono un budget e misure nel carico interessato. I prefissi liberi degli stack sono limiti inferiori osservati, non una garanzia per ogni percorso.

OpenOCD disabilita IWDT/TWDT quando ferma i core e non li riattiva al resume. Le vecchie ore precedute da JTAG conservano dati funzionali ma non provano indipendentemente WDT attivo. Questa ora segue OTA/boot SDK pulito; la sonda RAM è successiva. Dopo tutte le sonde/reset è stata eseguita l'ultima OTA ordinaria: **nessun JTAG dopo la guardia finale**. Nessun controllo, autenticazione, rollback o soglia è stato allargato/rimosso.

## Cosa resta aperto

- Picchi temporali indicati sopra e differenza tra media, frequenza dei picchi e garanzia massima. Presentazione preventiva in Flow ancora da concordare.
- GATT dati sull'esatto candidato: serve Mac sbloccato e, se richiesta, conferma di abbinamento. BLE READY e TCP non attestano un nuovo trasferimento GATT. La prova GATT precedente resta legata alla sua immagine.
- Accuratezza ADC, fronti/trigger su segnale noto, PWM/RMT/IRQ e bus esterni: servono strumenti o periferiche. Ingressi statici provano conteggi/flusso, non fedeltà elettrica a 1 MHz.
- Power/Safety sotto carico reale; CAN/cluster con altre schede, matrice su variante U77/CH446, cold boot e perdita di alimentazione controllata.
- PRG-01 e gli altri criteri originari non coperti. **Non tutti i 106 ticket/256 criteri sono chiusi e non è una release V1 qualificata integralmente.**
- Profili risorse, riconnessione/manifesto Flow e MCP restano backlog separati. Clock 160 MHz/adattivo richiedono confronti dedicati.

## Riprendere da questo o un altro PC

1. Leggere AGENTS.md, CONTRIBUTING.md, architettura e ticket coinvolti. Clonare/fetchare questo branch; non assumere il contenuto di main.
2. Installare SDK 5.5.4 e dipendenze documentate. In firmware: `cmake --preset v1-candidate`, poi `cmake --build --preset v1-candidate`. Le preset storiche e le cache SDK locali non riproducono automaticamente questo profilo.
3. Verificare identità, immagine, stato e collegamenti. Un solo proprietario USB; ignorare l'ESP32/camera estraneo. Le copie pubbliche dei test usano identità, percorsi e rete segnaposto: adattarli al banco senza pubblicare segreti.
4. Nuove prove esplorative: una modifica e circa 60 s fisici; consolidamento dopo un beneficio misurato. Conservare errori e rifiuti previsti, senza allargare le soglie.
5. La delega autonoma temporanea termina con consegna/sospensione: non autorizza permanentemente nuove modifiche architetturali o hardware.

[Manifesto evidenze](evidence/2026-12-25-single-board/MANIFEST.json): copie anonimizzate con hash originali e pubblici. Tempi, conteggi, hash firmware e fallimenti preservati; nessuna chiave, credenziale, immagine firmware o cattura seriale grezza. Le verifiche host sono regressioni funzionali, non prove di timing MCU.
'''
(f/'tools/RESUME_2026-12-25.md').write_text(text)
prefix='> **Checkpoint 25 dicembre:** [stato e ripresa](../../tools/RESUME_2026-12-25.md), [prove](../../tools/DIGITAL_CAPTURE_2026-12-25.md). Profilo `v1-candidate`, Wi-Fi priorità 3, PSRAM 80 MHz e hint Runtime righe. Prevale sui NEXT storici; leggere i criteri temporali e di riconnessione ancora aperti. Nessun tag/release e nessuna chiusura indistinta dei criteri originali.\n\n'
for name in ['docs/architecture/README.md','docs/architecture/IMPLEMENTATION_NOTES.md','docs/backlog/STATUS.md','docs/backlog/RADIO_SIMULTANEOUS_DATA.md','docs/backlog/OTA_INVALID_IMAGE_DIAGNOSTICS.md']:
 p=f/name;s=p.read_text();p.write_text(s if prefix in s else prefix+s)
for name in ['tools/SINGLE_BOARD_REMAINING_2026-12-24.md','tools/RESUME_2026-12-24.md','tools/WIFI_SYSTEM_PRECEDENCE_2026-12-24.md']:
 p=f/name;s=p.read_text();pre='> Stato successivo: [ripresa 25 dicembre](RESUME_2026-12-25.md). Le misure sotto restano storiche; leggere il limite JTAG/watchdog e la nuova campagna prima di riutilizzarle.\n\n';p.write_text(s if pre in s else pre+s)
p=f/'CONTRIBUTING.md';s=p.read_text().replace('(tools/RESUME_2026-12-20.md)','(tools/RESUME_2026-12-25.md)');pre='> Profilo e ripresa correnti: [campagna 25 dicembre](tools/RESUME_2026-12-25.md). Ricostruire il candidato con la preset esplicita `v1-candidate`; le preset baseline restano confronti storici.\n\n';p.write_text(s if pre in s else pre+s)
p=f/'tools/collaudo_funzioni_plan.json';v=json.loads(p.read_text());before=hashlib.sha256(json.dumps(v['coverage_106_tickets_256_criteria'],sort_keys=True).encode()).hexdigest();v['last_updated']='2026-12-25';v['single_board_qualification_2026_12_25']['resume']='RESUME_2026-12-25.md';assert before==hashlib.sha256(json.dumps(v['coverage_106_tickets_256_criteria'],sort_keys=True).encode()).hexdigest();p.write_text(json.dumps(v,indent=2,ensure_ascii=False)+'\n')
v={'delivery_guard_completed':True,'recorded_at':datetime.datetime.now(datetime.timezone.utc).isoformat(),'image_sha256':image,'profile':'v1-candidate','hour_completed':h['completed'],'hour_seconds':h['elapsed'],'captures':h['captures'],'timer_aggregate':a,'timer_windows':[{'path':x['path'],'criterion_passed':x['criterion_passed'],'timing':x['timing']} for x in windows],'armed_associations':associations,'memory':memory,'watchdog_and_rollback_pass':b['watchdog_and_rollback_pass'],'bench_clock_timer_pass':b['completed'],'final_guard':g,'no_release_or_tag':True,'not_all_106_256_closed':True};(r/'final-summary.json').write_text(json.dumps(v,indent=2)+'\n');print({'docs_finalized':True,'boot':g['boot_after'],'image':image,'timing_criterion':a['all_window_criteria_passed']})
# Current ticket overlays preserve the original criteria and historical failures.
p=f/'docs/backlog/OTA_INVALID_IMAGE_DIAGNOSTICS.md';s=p.read_text();note='''## Esito 25 dicembre — contratto FW-NEG-01 verificato

Il singolo chiarimento è implementato e verificato sul R19: solo `ESP_ERR_OTA_VALIDATE_FAILED` diventa `FW_INVALID_IMAGE` (0x0e01); altri errori restano HAL_IO. Due negativi fisici (contenuto invalido con trasporto valido e hardware errato) e successiva OTA ordinaria/conferma SDK superati. Il vecchio fallimento rimane sotto come evidenza originale. Non chiude tutti i criteri FW-01/FW-02: errore fisico di scrittura e perdita di alimentazione non iniettati. [Prove](../../tools/DIGITAL_CAPTURE_2026-12-25.md).

''';marker='# FW-NEG-01';assert marker in s
if '## Esito 25 dicembre — contratto FW-NEG-01 verificato' not in s:s=s.replace(marker,note+marker,1)
p.write_text(s)
p=f/'docs/backlog/RADIO_SIMULTANEOUS_DATA.md';s=p.read_text();note='''## Esito MEAS-RAD-DMA del 25 dicembre

La variante selezionata usa il prestito disgiunto dell'arena esistente, copie a blocchi e PSRAM 80 MHz; non richiede un nuovo pool interno. Catture immediate/limiti/trigger e ora combinata sul R19 superati, senza ridurre buffer o frequenze. Preservare il limite di ammissione e il rifiuto esplicito quando arena + DMA non entrano; non promettere la finestra massima in ogni combinazione radio. Segnale elettrico noto ancora da provare. Le associazioni Wi-Fi già armate hanno anche un errore di rete conservato: non è una qualifica 20/20. [Stato, numeri e criteri aperti](../../tools/RESUME_2026-12-25.md).

Questo esito riguarda la coesistenza dei driver con **un controllore Flow**, richiesta dall'utente. Non implementa due sessioni simultanee, non modifica autenticazione/autorità e non chiude RAD-CONC-01.

'''
if '## Esito MEAS-RAD-DMA del 25 dicembre' not in s:s=note+s
p.write_text(s)
remaining='''# Collaudi residui — 25 dicembre 2026

Questo è il punto di partenza corrente, insieme a [stato consegnato](RESUME_2026-12-25.md) e [rapporto per gruppo](DIGITAL_CAPTURE_2026-12-25.md). Le liste del 24 dicembre sono storiche. Nessun conteggio di 49/52 righe equivale automaticamente al residuo di oggi.

| Area | Stato e passo successivo | Occorrente |
|---|---|---|
| USB/rete automatici della campagna | VM, eventi, debug, settings, recorder, TCP/ADC, digitale lungo/limiti/trigger, negativi radio/OTA, ora e recovery eseguiti: vedere ogni risultato, non dedurre l'intero requisito da un caso | Nessun nuovo ciclo sano da ripetere senza ragione; riconfermare identità/profilo al prossimo banco |
| Timer | Media bassa; picchi conservati e criterio stretto non universalmente passato. Attribuire i picchi prima di un altro cambiamento, confronto fisico 60 s | Solo scheda USB/rete; decisione architetturale prima di nuovo codice fuori delega conclusa |
| Connessione Wi-Fi già in acquisizione | Casi riusciti e WiFiERROR conservati; non 20/20. Motivo 201 misurato su R16, non dimostrato per ogni errore | Rete disponibile e diagnosi mirata, senza prolungare timeout o ridurre acquisizioni |
| GATT sul candidato esatto | BLE READY non basta. Storico GATT su precedente immagine resta valido solo per quella | Mac sbloccato e possibile conferma di abbinamento dell'utente |
| ISA/debug/persistenza/eventi: criteri non coperti dai casi eseguiti | 17 VM, 11 debug, 17 settings, 15 segnali non provano ogni combinazione. Conservare PRG-01/70KB aperto; wrap ordinale 2^32 eventi diverso dal rollover timestamp già provato | Definire casi mirati dal criterio originale; niente mutazione privata dei contatori spacciata per esecuzione reale |
| ADC e digitale | Ingressi statici: flusso/conteggi/riuso provati; accuratezza, ordine bit e fronti non attestati | Generatore/sorgenti note, oscilloscopio o analizzatore; loopback cablato |
| PWM/RMT/IRQ, 1-Wire e bus esterni | Percorsi elettrici e temporali reali non qualificati dal solo USB | Periferiche, sensori e strumenti; verificare pinout prima dei collegamenti |
| Power/Safety/righe e I2C guasto | Nessun trip nel carico provato; non equivale a sovracorrente/guasto fisico o WCET universale | Alimentazione limitata, carichi controllati, multimetro/oscilloscopio e fixture I2C |
| Cold boot, power loss, flash interrotta | Reset normali, watchdog e rollback non sono perdita di alimentazione | Intervento utente o alimentazione controllabile; preservare dati/archivi |
| LED | Progresso OTA già confermato dall'utente senza lampi; altri colori/corrente da verificare | Osservazione visiva e misura di corrente |
| CAN/cluster/OTA remota | Separati dalla scheda singola; conservare problema alimentazione/hot-plug già segnalato | Seconda/terza scheda, collegamenti/terminazioni e alimentazione corretti |
| Matrice/DAC-opamp | Variante senza U77 correttamente esclusa; non prova la variante con matrice | Scheda CH446Q/U77 |

Non creare tag V1 dalla sola campagna. Le prove host/SDK/CI, il software sul dispositivo e i fenomeni elettrici hanno evidenze diverse. Restano separati nel backlog profili risorse, clock 160 MHz/adattivo, MCP e riconnessione/manifesto Flow. Nessuna autorizzazione permanente deriva dalla sessione autonoma conclusa.
'''
(f/'tools/SINGLE_BOARD_REMAINING_2026-12-25.md').write_text(remaining)
