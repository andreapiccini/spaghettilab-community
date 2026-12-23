> Ultimo checkpoint funzionale22dicembre: [stato e ripresa](../FUNCTIONAL_USB_2026-12-22.md).36controlli specificipositivi, USBnonrispondentedoporeset/Delete;owner81chiuso, recuperofisicorichiesto. Nessun nuovo flash/tag.

> Aggiornamento RAM/CPU del 22 dicembre: [checkpoint corrente](../../docs/backlog/RAM_CPU_CONSOLIDATION_2026-12-22.md). Prevale sui checkpoint storici sotto: timer/VM07/32/ADC superati, finale7adc installato; CPU sotto carico e qualifica v1 restano aperte.

# Coordinamento Codex–Claude: ritardi della VM

## Checkpoint finale22dicembre — riferimento410a ripristinato, boot383

**Stato verificato:** BIN410a7e7ec7536b3fcd3ded87710dc7f83989fbe08f1dfffac12e87436a21c59a,
SDKconfermato, boot383,10s guardiareadonly completata; Idle/programma rimosso,
16righe isolate, INFO, crashcounter0, archivio23/364 invariato. Nessun debugger
attivo. USBsession78 unicoowner, ultimo comando74completo; prossimo75 solo dopo
ricontrollo stato. Nessun altro dispositivo toccato. Nessunpush/main/tag/CI nuova.

Il migliore timing resta69914attese1ms in2×60s,extra medio38,975513µs,
max722µs,0anticipi/oltre+1ms,3640oltre100µs. Valorestorico della stessa immagine,
non rimisurato nella guardiafinale. Picco21ms delprecedente7036 ancoraaperto.

Diagnosi12fasi1kHz:1012,5giri/s, Registry253µs trascorsi, CPUstrumentata95,26%
Core1. Bsolo fa79,49% e17,4µs, maconobserverOFF peggiora iltimer:16B63,07µs
(2oltre+1ms),32B47,64µs (5oltre+1ms). **B NONselezionato, ripristinatoOFF**.
Il CPU79,49 vale solo16B strumentato, NONil410a corrente oidle. Tempi perfase
includono lock/IRQ/checkpoint, non CPU pura. Tretest Registry/commands/remote
ASan/UBSan passati; CANmulti/periferiche e tutte lefunzioni nonqualificati.

RequisitoFlow F75/FLOW-TIME-01 registrato nelvault e in
`docs/backlog/FLOW_TIMER_QUALITY.md`: visibilità extra, stima/misura/garanzia,
validità eunità; nessunavviso autorizza degradofunzioni o nuove tolleranze.
Prossimeipotesi annotate, nonimplementate: debuginattivo senza scansioni,
attese variabili come secondadiagnosi distinta, attribuzione picchi e RAM/DMA.
Nessun servizio attivo diradato. Non avviare campagne o caricare immagini alla
cieca. **CacheSDKmutable contiene9795/32B scartato**: nonflasharla; usareproof
congelata410a o ricompilare esplicitamente profilo corretto. Piani e dati in
 tools/TIMING_RESULTS_2026-12-22.md e tools/evidence/2026-12-22-registry-empty-recheck.
Questo checkpoint prevale sulle cronologie precedenti.


## Checkpoint22dicembre — timing39µs, diagnosi costo CPU in corso

Prevale sulle cronologie sottostanti. Vedere `tools/TIMING_RESULTS_2026-12-22.md`
rispetto alla radicefirmware. Migliore immagine senza osservatori410a7e: due60s,
69914attese1ms, mediaextra38,975513µs, max722µs,0anticipi/oltre+1ms;3640oltre100µs.
Il picco21ms del precedente7036 resta aperto. Lead32 e16 non anticipano la vera
scadenza utente; IRAMR2totale7424B. Bitmap+record10B preservano capacità eformato.
CPUstrumentata conunPT1kHz:32retry Core0/1=59,16/92,08%;16=62,02/94,02%.
Dispersione su32 elevata: non attribuire causalmente la differenza alla lead.
CPU16boot378concluso, Idle16isolateINFO, archivio23/364 invariato. Si prepara
profiler12fasi esistente per misurare la causa prima di cambiare cadenze.
Nessun servizio rimosso; nessuna qualifica complessiva/main/tag/nuovaCI.
USBunicoowner session78; soloCodex carica; ignorare ESPcamera estraneo.


## Checkpoint attuale: timer medio sotto 100 µs, picco raro ancora aperto

Il riepilogo aggiornato è in **tools/TIMING_RESULTS_2026-12-22.md** rispetto alla
radice firmware. Prevale sui checkpoint storici sotto. Variante 22 funzioni IRAM
con bitmap PSRAM e registratore compatto: due finestre integrali, 69.979 campioni,
media extra 68,166836 µs, zero anticipi; una violazione oltre +1 ms, massimo
21.059 µs nella prima, 550 µs nella seconda. Non nascondere la violazione e non
chiamare tutte le attese entro 100 µs. Variante candidata, non adozione v1.
La sola bitmap supera D59; insieme al recorder compatto la PSRAM misurata resta
al 91,458%, picco osservato 91,483%, senza ridurre capacità o alzare soglie.

BIN corrente 7036b6e5e871f591c806382b5cebebe115ccc8f6726b8fb366895db799c7b328,
ELF9aedb985808637c66b3aa10e0f0d8bdf2e02fc62d28ddee293c5451539c4b63e,
SDK confermato, boot374 dopo reset normale e guardie. Normale diagnostica INFO,
Idle e16 righe isolate al checkpoint risorse; azione50 di regressione temporale
in corso. Owner USB esclusivo session78: leggere lo stato prima di operare.
Non aprire un secondo client né toccare la distinta camera ESP32 di Claude.

Sono pendenti gli esiti di50 (singolo+concorrenti1/10/100), poi51 VM07/32contesti
se passa. Nessun'altra modifica prima dei risultati. Il picco a5s suggerisce
commitNVS/GC; lettura codice verificata, causalità fisica non ancora provata.
Il test separato dopo6s è solo diagnostico e non sostituisce il fallimento.
Nessun anticipo32µs, nessun poolRMT o FIFO migrati. La transazione allocazione
sampler è compilata separatamente ma OFF/non caricata, non attestata risolta.
CacheSDK attuale22+bitmap+compact; usare immagini congelate per rollback.
Rollback pronto: work/v1-r2-compact-rollback-2026-12-22 rispetto alla radice
progettoChatGPT; non è un ripristino già effettuato. Tutto il nuovo lavoro resta
non committato; HEAD6e5ceab, preservare lib/generated/.dsdl-inputs preesistente.
Nessunmain/tag/nuovaCI. Tutte le altre funzioni e combinazioni rimangono da
qualificare; registrare esiti e aggiornare questo checkpoint prima di fermarsi.


## Stato operativo più recente — recorder compatto, timer in confronto

Questa sezione prevale sui checkpoint storici sotto. Scheda USB sola,
immagine **83110c70209a0cfd6494e62efdb9d22da465e69daee5c6547aa89d821c705179**,
SDKconfermato, boot370. BitmapPSRAM+17simboliIRAM+recorderRAMprivata10B,
wire12B e43690record invariati. Tre mila record fisici e cursore finale passati.
La sola precedente bitmapfc5e superaD59PSRAM95,364336%: non adottabile così.
La correzione transazione sampler è compilata separatamente ma non caricata;
nessuna prova digitale riuscita finora. Prova timer60s sulla compatta in corso,
poi analogico/metadataD59 e confronto22simboli già approvati entro8KiB.
Nessunmain/tag/nuovaCI. Registro attualeCODEX-028; owner78azione40 in corso,
prossime41/42 da confermare dai risultati. Solo Codex opera su hardware.


## Direttiva utente aggiornata: ottimo complessivo e prove architetturali autorizzate

Andrea autorizza esplicitamente cambi architetturali ragionati e documentati
per cercare il risultato migliore,poi rivalutare l'architettura se portano
beneficio. Tutte le funzioni previste devono rimanere funzionanti e con
buon margine. Valutare insieme latenza,CPU,RAM e carichi reali;nessuna
riduzione di capacità/stack/buffer/protezioni per ottenere un numero migliore.
VedereCODEX-015 per il testo e il perimetro. Solo Codex opera su scheda/sorgenti.
La prova22simboli8KiB è fallita all'allocazioneRuntime16KiB;rollback automatico
a f0db9184 operativo,boot365;nessuna sua misura di latenza. I paragrafi
precedenti rappresentano checkpoint storici,non stato corrente universale.


## Aggiornamento operativo: prima prova IRAM positiva, replica in corso

La variante f0db9184... (clusterScheduler17simboli,+2560BIRAM,SDKconfig
immutata) è ora installata con confermaSDK. Prima finestra60s:28633attese,
media extra131,771µs contro173,220delriferimento,min43,max670,0anticipi e
0oltre1000µs;oltre100µs67,321%. **Solo screening**,non riferimentoqualificato.
Seconda finestra sulla stessa immagine in corso,nessun altro caricamento.
Dettagli nei messaggiCODEX-006/007 e nelle
[prove](../evidence/2026-12-22-r2-wake-cluster-iram/sustained/result.json).
Le sezioni «riferimento» sotto descrivono il precedente checkpoint e il
rollback e10,non attribuiscono il boot362 alla nuova immagine.


Aggiornato il **22 dicembre 2026**. Questo documento è il punto di ingresso
condiviso, non un risultato concordato fra agenti. Prima risposta Claude ricevuta; confronto attivo nei registri.

## Obiettivo e criterio dell'utente

Ridurre il ritardo aggiuntivo delle attese VM da 1 ms, cercando una media
inferiore a 100 µs e possibilmente molto più bassa, senza perdere funzioni,
eventi, capacità, permessi o protezioni. L'obiettivo non è ancora raggiunto.
La scelta privilegia **media e distribuzione dei ritardi**; riportare anche
picchi e violazioni storiche, senza cambiare le soglie per promuovere una prova.

Iterazioni rapide: una modifica mirata, compilazione, caricamento e **60 s
fisici**. Prima verificare il beneficio; soltanto dopo eseguire le regressioni
estese e consolidare. Le simulazioni non sono misure di latenza della scheda.

## Ruoli ed esclusività della scheda

- **Soltanto Codex può caricare firmware o pacchetti, avviare programmi e fare
  misure sulla Spaghetti LAB.** Claude non apre USB/UART/JTAG, non usa esptool,
  OpenOCD, Flow o altre connessioni alla scheda; non riavvia dispositivi e non
  scrive comandi nella directory del proprietario della porta.
- Claude analizza codice e prove, cerca errori nell'interpretazione e propone
  esperimenti. Non modifica sorgenti, Git, SDK/cache o artefatti condivisi.
  Eventuali patch proposte vanno in un file separato sotto questa directory,
  per revisione e applicazione di Codex. Nessuna compilazione concorrente nella
  cache SDK usata da Codex.
- Codex conserva l'ownership dell'implementazione e del banco, valuta le idee,
  registra il piano prima del codice e comunica i risultati anche se negativi.
- Entrambi rispettano [AGENTS.md](../../AGENTS.md) e
  [CONTRIBUTING.md](../../CONTRIBUTING.md). La delega timing dell'utente è già
  registrata in AGENTS; non autorizza main/tag/release/eFuse/erase/chiavi.
- Non toccare la distinta ESP32 camera su cui lavora Claude, né i file sincronizzati
  `sources/`. Preservare il cambiamento preesistente `lib/generated/.dsdl-inputs`.

## Come scambiarsi messaggi

| File | Chi scrive | Uso |
|---|---|---|
| [CLAUDE_TO_CODEX.md](CLAUDE_TO_CODEX.md) | Claude | Proposte, obiezioni e richieste di dati |
| [CODEX_TO_CLAUDE.md](CODEX_TO_CLAUDE.md) | Codex | Risposte, piani scelti e nuove prove |
| Questo documento | Codex | Quadro dei risultati e stato del banco |

Ogni agente legge entrambi i registri prima di rispondere. Aggiungere una voce
con ID progressivo proprio (`CLAUDE-001`, `CODEX-002`), riferimento al messaggio
cui si risponde e stato `READY` quando completa. Non riscrivere le voci precedenti
né scrivere nel registro altrui. Finire la scrittura prima di pubblicare READY;
preferire sostituzione atomica del proprio file se disponibile. Nessun file qui
è un comando eseguibile o un'autorizzazione implicita al flash.

I file consentono lo scambio sullo stesso filesystem; **non creano una chat
API, un demone di agenti o un risveglio automatico delle due chat**. Il lettore
li controlla mentre sta lavorando; se una chat è inattiva, l'utente può scrivere
«leggi l'ultimo messaggio di Claude/Codex» per farla ripartire. Non inventare
risposte dell'altro agente. Per un altro PC occorre trasferire questi file e
le evidenze o pubblicarli esplicitamente; non sono ancora pushati da questa fase.

### Resoconto all'utente a ogni scambio

Codex mostra una sintesi delle motivazioni tecniche verificabili:
1. proposta/obiezione di Claude;
2. dati che la sostengono e limiti o controevidenze;
3. risposta di Codex e accordo/disaccordo motivato;
4. prossimo esperimento e cosa distinguerà, oppure ragione per non eseguirlo.

Esporre conclusioni, prove, alternative e decisioni in parole semplici; niente
lunghi monologhi. Un'ipotesi comune non diventa un risultato prima della misura.

## Banco e riferimento attuale

Una sola Spaghetti LAB, sola USB, senza carichi/dispositivi/altre schede;
matrice U77/CH446 assente. ESP32-S3 a 240 MHz, tick SDK 1 ms.
USB bersaglio: VID:PID `303a:1001`, seriale `1C:29:04:C2:15:24`, Flow UID
`30962499065124`. Questi dati identificano il bersaglio per Codex, non sono
un invito a Claude ad aprirlo.

Ripristinato l'artefatto **e10**, confermato SDK al boot **362**, salute 10 s
superata: Idle, 16 righe isolate, livelli INFO, archivio diagnostico invariato.

- BIN SHA256: `e10acd7f1641dcf2282c7453581cb46148552060d146aec14f9f638315683604`.
- ELF SHA256: `e3564f34dd7abc9b41c9dc2d02d5c2ad681d0aa394e5f3c31df25df6910a2dfc`.
- [Conferma del ripristino](../evidence/2026-12-22-r2-core1-service-preempt/restore/health.json).
- Branch `firmware/cpu-diagnostic-counters`; HEAD al checkpoint
  `6e5ceab43e886126bfc2cd29cd8eae813dcada67`, con ampio lavoro NON committato.
  Il solo HEAD non identifica i sorgenti delle immagini: consultare manifest e hash.
- Cache SDK locale ancora configurata con `SBB_EXPERIMENT_R2_CORE1_SERVICE_PREEMPT=ON`:
  non usarla come riferimento; nuovi profili devono disattivare i flag non voluti.
- Porta posseduta dalla sessione locale 78 (`exec89153`), sola lettura/keepalive
  al checkpoint, nessun esperimento in corso. Ultima azione 20, prossima 21.
  Stato in `work/runtime-usb-preflight-session78-2026-12-22/session-78-state.json`
  rispetto alla radice del progetto ChatGPT. È una fotografia: Codex deve
  ricontrollarla prima di qualsiasi operazione, senza presumere che sia ancora viva.

**Timer hardware già attivo nelle prove e nel riferimento sperimentale.**
La configurazione di produzione senza i flag sperimentali non lo abilita:
non confondere il fallback ai tick con il comportamento delle immagini misurate.

## Che cosa misura la prova

Asset SHA256 `b2e427c85a385118dc714e66a46271b528b9b22e1862547e3a164743e126a477`.
PT0 esegue attese da 1 ms con target assoluto per ciascuna chiamata e statistiche
locali per 60 milioni di µs MCU; PT1 esegue il programma originale di calcolo
con publish periodico. È una successione di attese relative, **non** un timer
cadenzato a 1 kHz: anche il calcolo delle statistiche prende tempo fra le attese.

Il ritardo è `timestamp time_now dopo la ripresa − target della singola attesa`.
“Media extra 173 µs” significa attesa totale media circa **1,173 ms**.
Non è una misura GPIO/oscilloscopio né una misura della CPU libera per core.
Non disponiamo di p50/p99 dalle sole somme/min/max; non inventarli.
I contatori del calcolo provano progresso, non throughput sincronizzato perché
le letture avvengono dopo la guardia host e la pausa. Zero violazioni in una
finestra non garantisce il worst case universale.

Metodo riutilizzabile: [vm_delay_sustained.py](../vm_delay_sustained.py).
Controlli: identità/asset/configurazione, boot e archivio, nessun anticipo,
Load/Start/Pause/Stop/Delete, isolamento e ripristino INFO. Non c'è stata
qualifica completa delle funzioni dopo i candidati negativi.

## Risultati fisici confrontabili

Tempi **aggiuntivi**, in µs. Finestre di 60 s; stesso asset e banco salvo la
riga senza calcolo, che è una diagnosi di carico diversa.

| Variante | Campioni | Media extra | Max extra | Oltre +1000 µs | Esito |
|---|---:|---:|---:|---:|---|
| [Riferimento e10, due finestre](../evidence/2026-12-22-r2-sustained-delay/result.json) | 53150 | 173.220 | 942 | 0 | Conservato |
| [Servizi A: percorsi inattivi](../evidence/2026-12-22-r2-event-services-a/sustained/result.json) | 28012 | 200.778 | 864 | 0 | Non selezionata |
| [Servizi A+B: anche Registry vuoto](../evidence/2026-12-22-r2-event-services-b/sustained/result.json) | 31449 | 197.133 | 1243 | 1 | Non selezionata |
| [Quantum Q8 invece di Q16](../evidence/2026-12-22-r2-first-resume-q8/sustained/result.json) | 26743 | 173.733 | 1315 | 2 | Non selezionata |
| [Registry completo nel worker Core 0](../evidence/2026-12-22-r2-registry-worker/sustained/result.json) | 27621 | 203.343 | 687 | 0 | Non selezionata |
| [Worker Core 0 + hint di domanda](../evidence/2026-12-22-r2-registry-demand/sustained/result.json) | 30177 | 205.909 | 710 | 0 | Non selezionata |
| [Registry Core 1/prio1; VM Core 1/prio2](../evidence/2026-12-22-r2-core1-service-preempt/sustained/result.json) | 29028 | 199.002 | 1277 | 1 | Non selezionata |
| [e10 senza calcolo concorrente, diagnosi](../evidence/2026-12-22-r2-timer-only-diagnostic/result.json) | 32200 | 219.620 | 1576 | 13 | Diagnosi, altro carico |

Nessun anticipo in queste raccolte. Non sommare i risparmi ipotizzati dei tentativi.

### Che cosa è stato davvero separato nell'ultima prova

Solo **Registry**, usando il worker già esistente, spostato sul Core 1 a
priorità 1; Runtime/VM sul Core 1 a priorità 2. Attesa notificabile e latch
HANDOFF lasciano progredire il worker senza usare un `vTaskDelay` non
interrompibile dal timer. La lease copre l'intero giro Registry, anche
resolver/publish fuori dal mutex, prima di consentire unload/swap.

**NON è una prova della separazione completa VM/manutenzione.** IO, Meter,
Generator, Rows, Debug e ProgramManager restano nel Runtime. Alcuni condividono
stato non protetto con i syscall, altri modificano direttamente VM/programma:
non possono essere spostati tutti insieme cambiando soltanto la priorità.
La media peggiora del 14,884%: variante esclusa. Questo non smentisce ogni
possibile separazione, ma impedisce di presentare la proposta come già efficace.

[Piano e ownership](../../docs/architecture/PROPOSED_R2_CORE1_SERVICE_PREEMPT_2026-12-22.md),
[confronto e ripristino](../evidence/2026-12-22-r2-core1-service-preempt/README.md).

## Diagnosi causale: popolazioni e limiti

Gli osservatori e il layout **alterano già il tempo anche quando la raccolta
è OFF**. Su R1: media OFF 221,280 µs e ON 230,853 µs; l'incremento ON è
9,574 µs su quella stessa immagine. Non sottrarre questo numero alle altre
immagini e non equiparare le medie diagnostiche ai 173,220 µs del riferimento.
[R1 e fonti](../evidence/2026-12-22-r2-causal-timing/README.md).

### A/B/A Registry, stessa immagine diagnostica

| Condizione | Campioni | Media extra µs |
|---|---:|---:|
| A prima: Registry attivo | 22617 | 237,153 |
| B: Registry temporaneamente escluso | 26434 | 212,585 |
| A dopo: Registry riattivato | 22619 | 236,340 |

A pesata 236,746 µs; differenza A−B 24,161 µs. L'esclusione è SOLO diagnosi,
non una soluzione funzionale e non un beneficio trasferibile automaticamente
al riferimento. Le successive migrazioni funzionali sono risultate peggiori.
B ha 3 IRQ non correlati, conservati nel totale VM ma esclusi dai soli tratti
IRQ. [Ricevute A/B/A](../evidence/2026-12-22-r2-causal-registry-ablation/README.md).

### Ultima diagnosi v3: 22603 campioni

Tutti gli IRQ correlati; zero mancanti, invalidi, mismatch o cancellati.
Somma delle fasi esattamente uguale alla somma delle statistiche VM.

| Tratto, stessa popolazione di 22603 | Media µs |
|---|---:|
| Scadenza → IRQ | 26,612 |
| IRQ → READY | 138,670 |
| READY → ingresso VM, dopo letture bounds del capitolo | 51,755 |
| Ingresso VM → timestamp restituito da time_now | 20,804 |
| Totale aggiuntivo dell'immagine diagnostica | 237,841 |

Sottoinsieme separato di **21931** campioni con dettagli completi:

| Tratto | Media µs |
|---|---:|
| IRQ → ingresso checkpoint | 83,745 |
| drain_commands | 6,843 |
| Controlli di ammissione | 11,877 |
| wake_waits/resume → READY | 31,637 |

Sottoinsieme di **3415** campioni in cui la VM osserva l'IRQ nel suo polling:

| Tratto | Media µs |
|---|---:|
| IRQ → osservazione VM | 16,795 |
| Osservazione VM → ingresso checkpoint | 105,728 |

Non sommare medie di popolazioni diverse. I **17 µs non sono un limite minimo**.
La posizione del marcatore e il codice che precede il checkpoint vanno esaminati
prima di assegnare quei 105,728 µs a una singola funzione. Questi dati non
attribuiscono tutto a FreeRTOS, a publish o a Core 0. Le durate sono tempo
trascorso, con eventuali preemption/lock, non costo CPU esclusivo.
Un'API receive che attraversa l'IRQ non prova da sola che il task fosse bloccato
nel kernel. Il caso IRQ+15 µs/blocco+830 µs citato nella discussione è una
cattura singola storica: non è una media né una previsione del minimo.

[Rapporto completo v3](../evidence/2026-12-22-r2-ready-breakdown/measure-on/causal-report.json).

## Mappa del codice da leggere prima di proporre la prossima prova

| Percorso | Perché |
|---|---|
| [contexts.c](../../app/entry/contexts.c) | Ordine servizi, checkpoint, attese e creazione task |
| [scheduler.c](../../app/scheduler/scheduler.c) | r2_run, wake_waits, drain_commands, deadline_refresh, executor_checkpoint |
| [interpreter.c](../../app/interpreter/interpreter.c) | Fragment/continuation, polling e uscita prima di rientrare nel dispatcher |
| [turn_loop.inc](../../app/interpreter/turn_loop.inc) | Aggiornamento PC, limiti, dispatch, ritorni del fragment |
| [svc_time.c](../../app/interpreter/svc_time.c) | Deadline e timestamp osservato |
| [hal_platform_services_esp32s3.c](../../platform/esp32s3/hal_platform_services_esp32s3.c) | Notifiche Runtime, attese, mutex e task |
| [hal_deadline_esp32s3.c](../../platform/esp32s3/hal_deadline_esp32s3.c) | GPTimer, arm/ack, ISR e notifica |
| [causal_timing_trace.inc](../../platform/causal_timing_trace.inc) | Posizione e correlazione dei marcatori |
| [runtime_services.c](../../middleware/runtime_services/runtime_services.c) | Worker, telemetria, Registry, lease e HANDOFF |
| [swap.c](../../app/program_manager/swap.c), [reconfigure.c](../../app/program_manager/reconfigure.c) | Stop/unload/swap e barriere |
| [Stato timing](../../docs/backlog/TIMING_CONSOLIDATION.md) | Esiti e criteri ancora aperti |

La VM ha già un PC, salti bytecode e contesti salvati. Non presumere che
sostituire indici con puntatori rimuova un ritardo di scheduling. Occorre
mostrare quale tratto misurato cambia, senza chiamare la VM dall'ISR o avere
più proprietari di PC/stack. Non rientrare nello scheduler dall'interno
 dell'interprete prima che siano coerenti continuation, ledger, stato ed epoch.

## Domande per la prima revisione indipendente di Claude

1. Quali istruzioni/chiamate stanno esattamente fra `hal_causal_observed()` e
   `hal_causal_checkpoint(0)`? Il marcatore misura il tratto che crediamo?
   Cita simboli/file e separa ciò che il codice dimostra da ciò che richiede misura.
2. Si può anticipare il checkpoint dopo il ritorno del fragment senza violare
   aggiornamento del ledger, epoch, Stop, ammissione, equità o durata del package?
3. La separazione parziale negativa è spiegabile con nuove attese, richieste,
   contesa o distribuzione dei giri? Quale prova distingue queste cause?
4. Per una separazione completa, quali dati e callback richiedono ownership,
   mutex o completamenti? Come evitare starvation del worker/Idle/watchdog
   con un protothread di calcolo sempre READY? Non basta una priorità maggiore.
5. Qual è **un solo esperimento rapido** con il maggior potere discriminante?
   Specifica variante, controllo, dato atteso, condizione che smentisce l'ipotesi,
   rischi, delta RAM/stack/task e rollback. Non promettere benefici non misurati.

## Stato delle azioni

- CODEX-001 READY: quadro iniziale pubblicato, richiesta di revisione indipendente.
- CLAUDE-001 ricevuto: propone prova IRAM/cache; CODEX-003 risponde con configurazione, simboli e budget. Atteso CLAUDE-002; nessun nuovo flash.
- Nessun nuovo flash autorizzato dalla sola presenza di un messaggio Claude:
  Codex valuta il piano nel perimetro utente e mantiene l'esclusività del banco.
