# Singola Backbone: consolidamento USB/rete — campagna 25 dicembre 2026

Questo rapporto distingue prove eseguite, criteri non superati e prove che
richiedono intervento. Non chiude indistintamente i 106 ticket/256 criteri,
non autorizza una release e non garantisce tempi massimi per ogni applicazione.

## Profilo selezionato

Immagine `e76c50f72159f46d9405937fd9ae696d8acf37d4fb2f2594dd61d2d2b9f88501`, 1439264 B, preset `v1-candidate`,
ESP-IDF5.5.4. CPU240MHz,flash80MHz,PSRAM80MHz. Nessuna sonda o self-test
aggiuntivo attivo; `ROW_RUNTIME_PENDING_HINT=ON`, `BUS_QUALITY_SCAN_INDEX=OFF`.
La selezione R19 ha sezioni eseguibili e dati identici al R17 confrontato
sulla scheda; identità di build distinta e nuove verifiche fisiche sotto.
[evidenza](evidence/2026-12-25-single-board/v1-single-board-consolidated-2026-12-25/code-identity.json).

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
| GATT sul candidato esatto | BLOCCATO | [evidenza](evidence/2026-12-25-single-board/v1-single-board-consolidated-2026-12-25/ble-retry/mac-locked.json) |
| Scrittura impostazione con digitale armato e due radio | SUPERATO | [evidenza](evidence/2026-12-25-single-board/v1-single-board-consolidated-2026-12-25/flash-write-load/result.json) |
| Installazione e conferma SDK | SUPERATO | [evidenza](evidence/2026-12-25-single-board/v1-single-board-consolidated-2026-12-25/candidate-install-1/result.json) |
| Prime 3 catture digitali150k/1MHz | SUPERATO | [evidenza](evidence/2026-12-25-single-board/v1-single-board-consolidated-2026-12-25/short/result.json) |
| 20 catture digitali consecutive | SUPERATO | [evidenza](evidence/2026-12-25-single-board/v1-single-board-consolidated-2026-12-25/twenty/result.json) |
| Capacità, frequenze e maschere:12casi | SUPERATO | [evidenza](evidence/2026-12-25-single-board/v1-single-board-consolidated-2026-12-25/limits/result.json) |
| Triggerlivello/preistoria:4casi | SUPERATO | [evidenza](evidence/2026-12-25-single-board/v1-single-board-consolidated-2026-12-25/trigger-level/result.json) |
| Rifiuto OTA:2casi | SUPERATO | [evidenza](evidence/2026-12-25-single-board/v1-single-board-consolidated-2026-12-25/ota-negative/result.json) |
| VM:17casi,128KiB | SUPERATO | [evidenza](evidence/2026-12-25-single-board/v1-single-board-consolidated-2026-12-25/vm/result.json) |
| Segnali/eventi:15casi | SUPERATO | [evidenza](evidence/2026-12-25-single-board/v1-single-board-consolidated-2026-12-25/events-retry/result.json) |
| Debug:11casi | SUPERATO | [evidenza](evidence/2026-12-25-single-board/v1-single-board-consolidated-2026-12-25/debug-retry/result.json) |
| Impostazioni:17casi | SUPERATO | [evidenza](evidence/2026-12-25-single-board/v1-single-board-consolidated-2026-12-25/settings/result.json) |
| Recorder16segnali/60s | SUPERATO | [evidenza](evidence/2026-12-25-single-board/v1-single-board-consolidated-2026-12-25/recorder/result.json) |
| TCP60s+ADC15k×3+digitale150k | SUPERATO | [evidenza](evidence/2026-12-25-single-board/v1-single-board-consolidated-2026-12-25/tcp-retry/result.json) |
| ADC2 con due radio e rifiutoDMA | SUPERATO | [evidenza](evidence/2026-12-25-single-board/v1-single-board-consolidated-2026-12-25/adc2-both/result.json) |
| Errore rete/Stop/recupero con ADC | SUPERATO | [evidenza](evidence/2026-12-25-single-board/v1-single-board-consolidated-2026-12-25/radio-negative-retry/result.json) |
| RAM/stack prima delbootpulito | SUPERATO | [evidenza](evidence/2026-12-25-single-board/v1-single-board-consolidated-2026-12-25/memory-stack-retry/controller-result.json) |
| OTA ordinaria per bootpulito | SUPERATO | [evidenza](evidence/2026-12-25-single-board/v1-single-board-consolidated-2026-12-25/candidate-install-2/result.json) |
| TCP dopo bootpulito | SUPERATO | [evidenza](evidence/2026-12-25-single-board/v1-single-board-consolidated-2026-12-25/tcp-protected/result.json) |
| ADC2 dopo bootpulito | SUPERATO | [evidenza](evidence/2026-12-25-single-board/v1-single-board-consolidated-2026-12-25/adc2-protected/result.json) |
| Ora combinata senzaJTAG | SUPERATO | [evidenza](evidence/2026-12-25-single-board/v1-single-board-consolidated-2026-12-25/hour-retry/result.json) |
| RAM/stack dopo Stop/Delete,radioREADY | SUPERATO | [evidenza](evidence/2026-12-25-single-board/v1-single-board-consolidated-2026-12-25/after-hour/result.json) |
| 10resetnormali | SUPERATO | [evidenza](evidence/2026-12-25-single-board/v1-single-board-consolidated-2026-12-25/warm-resets/result.json) |
| Recuperoautomatico65sVM | SUPERATO | [evidenza](evidence/2026-12-25-single-board/v1-single-board-consolidated-2026-12-25/healthy-recovery/result.json) |
| UltimaOTAordinaria dopo tutte le sonde | SUPERATO | [evidenza](evidence/2026-12-25-single-board/v1-single-board-consolidated-2026-12-25/candidate-install-3/result.json) |
| GuardiafinaleUSB10s | SUPERATO | [evidenza](evidence/2026-12-25-single-board/v1-single-board-consolidated-2026-12-25/final-guard/result.json) |

## Timer: media e code, senza compensare i fallimenti

| Finestra60s | Esito criterio | Attese | Extra medioµs | Maxµs | Oltre+1ms | Anticipi |
|---|---|---:|---:|---:|---:|---:|
| [evidenza](evidence/2026-12-25-single-board/v1-single-board-consolidated-2026-12-25/timer/result.json) | CRITERIO NON SUPERATO | 29158 | 40.387 | 1540 | 2 | 0 |
| [evidenza](evidence/2026-12-25-single-board/v1-single-board-consolidated-2026-12-25/timer-retry/result.json) | CRITERIO NON SUPERATO | 29163 | 40.494 | 1061 | 1 | 0 |
| [evidenza](evidence/2026-12-25-single-board/v1-single-board-consolidated-2026-12-25/timer-protected/result.json) | SUPERATO | 29178 | 39.980 | 485 | 0 | 0 |
| [evidenza](evidence/2026-12-25-single-board/v1-single-board-consolidated-2026-12-25/timer-repeat-4/result.json) | SUPERATO | 29152 | 40.830 | 940 | 0 | 0 |
| [evidenza](evidence/2026-12-25-single-board/v1-single-board-consolidated-2026-12-25/timer-repeat-5/result.json) | CRITERIO NON SUPERATO | 29171 | 40.417 | 1464 | 1 | 0 |

Finestre completate 5/5: 145822attese, extra medio ponderato40.421µs, massimo1540µs, 4casi oltre+1ms. Una finestra con un picco resta non superata: le altre non la compensano.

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

## Riconnessioni e radio

- [evidenza](evidence/2026-12-25-single-board/v1-single-board-consolidated-2026-12-25/overlap/result.json): **FALLITO**, 2cicli completati su3iniziati; errore `RuntimeError('wifi_state ERROR')`. Nessun tentativo viene cancellato dal conteggio.
- [evidenza](evidence/2026-12-25-single-board/v1-single-board-consolidated-2026-12-25/overlap-repeat/result.json): **SUPERATO**, 10cicli completati su10iniziati; errore `nessuno`. Nessun tentativo viene cancellato dal conteggio.

Un `wifi_state ERROR` non è automaticamente un errore DMA o di memoria.
Nella variante diagnostica R16 è stato osservato anche il motivo SDK201
(access point non trovato), con inizializzazione valida e zero allocazioni
fallite. Non si può attribuire retroattivamente quel motivo a un tentativo
R19 senza la sonda. I tentativi di setup separati sono conservati nei JSONL;
non estendono il timeout del firmware. GATT dati sul profilo finale richiede
Mac sbloccato/abbinamento: non è attestato da BLE READY o dal solo trafficoTCP.
Lo storico GATT60s con3ADC15k su R1 rimane valido per quell'immagine.

## Ora combinata, RAM e watchdog

R19: **SUPERATA**, 3601.919s,574acquisizioni (287ADC15k/287digitali150k), 94710000B consegnati, massimo heap osservato93.97106%. Safety: `[]`; boot/crash/archivio invariati secondo i controlli del risultato.

Dopo Stop/Delete, con gli stessi driver radio ancora READY: interna ordinaria libera16427B, blocco massimo10752B, minimo conservativo9675B; PSRAM libera126724B, blocco massimo124928B, minimo116732B. Minimi sommati per regione, non necessariamente simultanei; RTC distinta. Il margine con tutto acceso è stretto: nuove funzioni richiedono budget e misura, non basta che un'allocazione riesca.

Power: `[0, 0, 0, 0, 0, 0, 0, 0]`, failure pendenti0, storia Safety0, ultimoerroreDMA0. [evidenza](evidence/2026-12-25-single-board/v1-single-board-consolidated-2026-12-25/after-hour/result.json)

Il primo R15 ha superato3602.101s/574acquisizioni e Power/Safety zero; resta
un riferimento distinto. OpenOCD disabilitaIWDT/TWDT quando ferma i core e
non li riattiva alresume: le vecchie ore precedute daJTAG conservano dati
funzionali, ma non provano indipendentemente WDT attivo. Le nuove finestre
seguono OTA ordinaria/confermaSDK, senzaJTAG nella finestra. RAM solo dopo
Stop/Delete; ultima OTA ordinaria dopo tutte le sonde prima della consegna.

Primo banco: console non osservata, watchdog non eseguito: **FALLITO**. [evidenza](evidence/2026-12-25-single-board/v1-bench-final-2026-12-25/trial/result.json).

Console corretta: primo script con valore atteso sbagliato: **FALLITO**. [evidenza](evidence/2026-12-25-single-board/v1-bench-console-2026-12-25/trial/result.json).

Watchdog e rollback, script corretto da definitions/errors.yaml: **SUPERATO**. [evidenza](evidence/2026-12-25-single-board/v1-bench-console-2026-12-25/trial-verified/result.json).

Riavvio comandato e rollback: **SUPERATO**. [evidenza](evidence/2026-12-25-single-board/v1-bench-console-2026-12-25/trial-restart/result.json).

Il primo banco ha richiesto la reinizializzazione della sola USB del target: successivamente identificato esatto R19, SDK reset3/guardia0 e Standby. Nessun watchdog intenzionale era ancora stato eseguito. Il secondo banco usa stdin/stdout non bufferizzati; il fallimento originale resta distinto. La guardia SDK non è stata disarmata né confermata sul banco.

## Controlli del sorgente e della build

Regressioni host mirate: 12 gruppi della campagna precedente e 5 gruppi RowManager/bus/settings/manual rows/Scheduler sulla selezione RowHintON/BusQualityOFF superati. Superato anche il gruppo esistente del parser/console dopo la correzione diagnostica di buffering. Non sono misure di timing MCU. I differenziali del ring/trigger con UBSan sono superati; ASan non attestato. Controlli sul vero ELF R19: posizionamento ISR alert e sampler, cache e budget IRAM, stack aggiuntivo massimo16B; sezioni di codice/dati uguali al R17 confrontato.

[evidenza](evidence/2026-12-25-single-board/v1-row-bus-host-checks-2026-12-25/result.json); [evidenza](evidence/2026-12-25-single-board/v1-single-board-host-checks-2026-12-25/targeted-final.xml); [evidenza](evidence/2026-12-25-single-board/v1-single-board-consolidated-2026-12-25/linked-checks.json); [evidenza](evidence/2026-12-25-single-board/v1-single-board-consolidated-2026-12-25/frame-budget.json).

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
