> **Lettori Rows27dicembre:** [piano e revisioni autorizzate](PROPOSED_ROW_RECHECK_RECOVERY_2026-12-27.md), [prove e limiti](../../tools/TIMER_ROW_READERS_2026-12-27.md). Selezionata preset sperimentale timer-row-readers-candidate: attiva implementazioni esistenti SAFETY_RECHECK_ATOMIC eR2_RECOVERY_EMPTY_HINT insieme alla candidata precedente. Safety mantiene autorità fisica,Runtime ownership di replay/pending;hint non èREADY. Nessun cambioAPI/ISA/capacità/soglie. Due60s econtrolli pertinenti passati;v1default invariato e target10aperto.

> **Watchpoint27dicembre:** [piano locale autorizzato](PROPOSED_WATCH_ROUND_MASK_2026-12-27.md), [tracce, confronto e limiti](../../tools/TIMER_NATIVE_WATCH_MASK_2026-12-27.md). Nuova flagOFF limita ilbitmap esistente alla visita degli slot attivi; la coda eventi continua a essere elaborata anche a maschera zero. Runtime conserva ownership lifecycle,nessun nuovo shortcutpublished/debugidle. Variabile4B/BSSdelta8B,IRAM invariata;screen60s econtrolli debug pertinenti passati,non promozione generale.

> **Esperimento temporale27dicembre:** [early wake handoff R1 autorizzato](PROPOSED_EARLY_WAKE_HANDOFF_2026-12-27.md), [confronto e limiti](../../tools/TIMER_EARLY_WAKE_HANDOFF_2026-12-27.md). Pending può restare valido oltre ilsettle64 solo con nuova flagOFF perdefault; ricontrollo Runtime limitato64µs e interrotto percomandi/ammissione. Nessuna nuovaRAMstatica o servizio rimosso; prima prova conserva media/calcolo emax84. Non è una promozione dei contratti baseline o una qualifica completa.

> **DEC-DEADLINE-POST-CAPTURE-TIME-20261225.** Correzione locale con0B RAM/IRAM aggiunti: due minuti fisici,70276attese,extra27,526µs medio,max283µs,2,235%oltre100µs. Nessuna soglia/frequenza/capacità cambiata; criterio tutte≤100µs ancora aperto. [Diagnosi e confronti](../../tools/TIMER_CLOCK_CAUSE_2026-12-25.md).

> **Ultimo confronto publish:** cinque varianti fisiche da60s scartate, nessuna nuova modifica di produzione. Riferimento1bb4 conservato; obiettivo extra100us ancora aperto. [Esiti e ripresa](../../tools/PUBLISH_CONTINUATION_TRIALS_2026-12-25.md).

> **Timer25dicembre — consolidato24B, nuovo obiettivo100µs ancoraaperto:** [prove e ripresa](../../tools/TIMER_100US_FOLLOWUP_2026-12-25.md), [contratti](NONBLOCKING_EPOCHS_AND_MANAGER_QUIET.md). Conferma35341attese,extra medio37,254µs,max322µs,1863oltre100; nessuna soglia allargata. La checklist20/20 storica resta distinta.

> **Stato corrente — qualifica USB/rete chiusa20/20:** candidato `06263594…` consolidato, Bluetoothdati e ora continua superati; ultimo boot 533, nessunprogramma,16righeisolate,radioOFF. Preset `v1-candidate` allineata ai flag realmente provati. [Rapporto finale](../../tools/SINGLE_BOARD_FIXED_QUALIFICATION_2026-12-25.md). I NEXT sottostanti sono cronologia e non riaprono il perimetro fisso. Nessun tagV1 o qualifica elettrica/cluster implicita.

> **Qualifica a singola scheda USB/rete:** [checklist unica di 20 righe](../../tools/SINGLE_BOARD_USB_NETWORK_CHECKLIST.md), 19 PASS e SB-20 timer ancora bloccante. Non altera i 106 ticket/256 criteri né li dichiara tutti qualificati.

> **Aggiornamento DEC-VM-BUS-RETRY:** piano approvato, quattro varianti e confronti fisici da60s completati,15controlli fisici bus e6gruppi host passati. Nessuna variante adottata: R4 media44,258µs contro41,397µs del riferimento; due finestre da un minuto senza extra>1ms non eliminano la possibilità di picchi rari. Sonda R3: IRQ puntuale,1164µs fino aREADY, task Runtime/faseRegistry; causa esclusiva ancora da attribuire. Codice ripristinato e patch conservata. Scheda R19/boot529/crash0,16righe isolate,nessun programma,radioOFF,USBchiusa. [Rapporto e ripresa](../../tools/VM_BUS_RETRY_2026-12-25.md).

> **Piano non implementato 25 dicembre:** [VM/bus retry](PROPOSED_VM_BUS_RETRY_2026-12-25.md), motivato dalle [misure fisiche](../../tools/TIMER_OUTLIER_DIAG_2026-12-25.md). Richiede conferma per nuovi contratti HAL/bus e sospensione della syscall. Le sonde temporanee e i due tentativi non migliorativi sono ripristinati; nessuna modifica architetturale funzionale adottata.

> **Checkpoint 25 dicembre:** [stato e ripresa](../../tools/RESUME_2026-12-25.md), [prove](../../tools/DIGITAL_CAPTURE_2026-12-25.md). Profilo `v1-candidate`, Wi-Fi priorità 3, PSRAM 80 MHz e hint Runtime righe. Prevale sui NEXT storici; leggere i criteri temporali e di riconnessione ancora aperti. Nessun tag/release e nessuna chiusura indistinta dei criteri originali.

> **Checkpoint digitale24dicembre:** [4b09 e provePSRAM](../../tools/DIGITAL_PSRAM_2026-12-24.md). Due radioREADY+TCP+3×15000campioni a10k/100k/1MHz60sPASS, minimi conservativi11443B interni/111652BPSRAM; nessun nuovo pool, slot8/8. Fallback262000/1MHz conradioOFF,ADC/digitale,timer eOTAuscitaPASS. Ultimo443/crash0/VMferma/16isolate/radioOFF, owner101chiuso21. FlagdefaultOFF e restantiqualifiche aperte; autorizzata la prosecuzione autonoma su singola scheda. Prevale sulle proposte/stati storici sotto.

> **Checkpoint 24 dicembre:** [cache Flow e RAM radio/ADC](../../tools/FLOW_REPLY_CACHE_RAM_2026-12-24.md). Recuperati 4992 B interni, cache in PSRAM verificata e 8/8 slot persistenti. Immagine 682e installata; TCP + BLE READY + tre catture ADC da 15000 campioni/60s PASS, minimi conservativi 9403 B interni/115144 B PSRAM. Timer medio extra 43,997 µs, massimo 342 µs; OTA in uscita PASS. Ultimo boot 437/crash0, radio OFF/VM ferma/16 righe isolate; owner95 chiuso13. Flag default OFF, screening e non qualifica v1. Prevale sui checkpoint storici sotto.

> **Checkpoint di pausa23dicembre:** [LED e RAM misurata](../../tools/LED_OTA_RAM_2026-12-23.md). Installato52eb/ultimo boot433, LED confermati senza lampi, radio+ADC15000×3 PASS, minimo ordinario conservativo5159B/PSRAM120116B. CacheFlow682e compila e39test nativi passano ma **non caricata/non adottata**: pausa utente prima dei test fisici. Owner93chiuso58, niente lavoro in background; nonmain/tag/release. Prevale sui NEXT storici.

> **Checkpoint corrente23dicembre:** [Service/radio e coppiaINA226](../../tools/RADIO_SERVICE_POWER_PAIR_2026-12-23.md). Candidata5a666,boot430/crash0: TCP+ADC1+due radio60s,ADC2oneshot/rifiutoDMA con cleanup completo,BLE+WiFi60s e timer60s passati. PairV/I mantiene3ms/freschezza150ms; defaultOFF. ASan/UBSan bloccati anche su mainvuoto, non qualificati. LED: nuovo piano da approvare; nessunmain/tag/release. Prevale sui checkpoint storici sotto.

> **Checkpoint finale23dicembre:** [radio/RAM](../../tools/RADIO_FLOW_FRAMES_2026-12-23.md), [ripresa](../../tools/RESUME_2026-12-23.md). Immagine0cbf/boot424, radioOFF. Frame PSRAM:9504B interni recuperati; due radio READY60s PASS, max heap93,7073%. Non ancora traffico/acquisizioni simultanei o qualifica completa. Corretto il vecchio95,66%: pool interno, non PSRAM.

> Aggiornamento RAM/CPU del 22 dicembre: [checkpoint corrente](../backlog/RAM_CPU_CONSOLIDATION_2026-12-22.md). Prevale sui checkpoint storici sotto: timer/VM07/32/ADC superati, finale7adc installato; CPU sotto carico e qualifica v1 restano aperte.

# Registro di implementazione e differenze rispetto al manuale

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


## Esperimenti22dicembre:stato e contratti

Richiesta utente:media piùbassa,non solo numero sotto2ms. Audit dei servizi in
[RUNTIME_SERVICE_AUDIT_2026-12-22.md](RUNTIME_SERVICE_AUDIT_2026-12-22.md).
Piani prima del codice: [serviziA](PROPOSED_R2_EVENT_SERVICES_A_2026-12-22.md),
[serviziB](PROPOSED_R2_EVENT_SERVICES_B_2026-12-22.md),
[Q8](PROPOSED_R2_FIRST_RESUME_Q8_2026-12-22.md). Nessun nuovo profilo selezionato:
medie fisiche200,778/197,133/173,733µs controe10 173,220µs. DefaultA/B OFF,Q16
conservato;nessuna adozione implicita né criteri originali chiusi. Source Recovery
EmptyHint anch’esso defaultOFF e non selezionato. TimerSvcCore0 scartato,SDK
config del riferimento conservata. La migrazione completa dei servizi non è
stata realizzata da questi hint:workerR2 sempre solo telemetria. Dati e ripresa
nel [consolidamento](../backlog/TIMING_CONSOLIDATION.md).


## Checkpoint autonomo — USB da recuperare, 22 dicembre

La variante operand-cache ef5ea4/ELF334129 è compilata e supera14gruppi ASan/UBSan,
2nativi,2default piùwatchpointsOFF. +256Bstatici,+24Btesto,0IRAM/frame; defaultOFF.
Non adottata: upload77,94s poiHelloUSBtimeout,SDKbootnonconfermato; nessuntestfisico
eseguito sul candidato. DebugUSB selettivo autorizzatoLIBUSB_ERROR_IO,nessunhalt/
reset; una riapertura seriale autorizzata ancoraHello timeout. Portechiuse,nessun
altroflash. **Immagine corrente non verificata**: e10/boot341 è l'ultimo riferimento
confermato PRIMA dell'upload; ora candidato o rollback da identificare.
Al rientro scollegare/ricollegareUSB; prima UID/status/boot/archivio/hashreadonly,
poi riprendere prove60s o ripristinoesattoe10. Nessun altro dispositivo toccato.

Watchpoints:prima3/4gruppiaggiuntivi,stesso errore con cacheOFF; il driverSIM non
eseguiva il nuovoCONTEXT_SERVICE e scattava correttamente il watchdog. Cattura
pulita,falliva nuova registrazione dopoHello. Corretto SOLOil driver del test,
eseguevero worker;14/14poi passati,nessun prodotto/protezione modificato.
[Prove operand cache e recuperoUSB](../../tools/evidence/2026-12-22-r2-operand-cache/README.md).
La prova sostenuta precedente e10resta26566attese,media+173,24µs,max+885µs,
zero anticipi/oltre+1ms;obiettivo100µsancoraaperto. Nessuntag/main/criteriochiuso.


## Stato aggiornato — 22 dicembre, boot341

Riferimento sperimentale corrente **e10acd / ELFe3564f**, confermato dal SDK,
programma fermo,16righe isolate,INFO e archivio22/boot311 conservati. USB mantenuta
in sessione71. I valori/OTA «in corso» sotto sono cronologia, superati da questo stato.
OrdinaryIRQ15b6 e polling-only f219 **scartati**: picchi concorrenti rispettivamente
8105 e8059µs aggiuntivi. Polling da solo riproduce il peggioramento; causa fisica
non dimostrata. Flag entrambiOFF nel riferimento, nessuna adozione.
Prova sostenuta aggiuntiva e10:26566attese1ms in60s, media+173,24µs,max+885µs,
zero anticipi/oltre+1ms.21256oltre100µs: obiettivo più stretto ancora aperto.
Nessun reset/drop/countercrash nuovo; cleanup completo. Metodo distinto dai
conteggi fissi precedenti; nessuna garanzia universale o criterio originale chiuso.
Nessunmain/tag/nuovaCI. Vedere tools/evidence/2026-12-22-r2-sustained-delay,
2026-12-22-r2-ordinary-irq-preempt e2026-12-22-r2-instruction-irq-poll-only.




## Checkpoint 22 dicembre — riferimento sperimentale senza osservatori

Immagine cc2f2e / ELF 01af11, SDK boot 330. Due screening da 60 s con 4500
campioni: nessuno anticipato o oltre +1 ms. Singolo 1 ms: mediane 203,5/211 µs,
picchi 530/556 µs. Concorrenti 1 ms: mediane 203/205 µs, picchi 669/670 µs.
Sono ritardi **aggiuntivi**, non durate totali. VM07 originale: 600/600 eventi,
max 958 µs entro ±1 ms; 32/32 contesti verificati, almeno 7234 incrementi.
Throughput compute circa +18% contro clock con osservatori: non è CPU libera.
[Prove e limiti](../../tools/evidence/2026-12-22-r2-no-observers/README.md). Il raro +1093 µs non ricompare in queste finestre;
non è dimostrata l'eliminazione universale e l'obiettivo sotto 100 µs resta aperto.
Funzioni, debug Flow, recorder, logging e protezioni sono conservati. Tutti gli
osservatori temporanei sono compilati OFF.

Nuove risorse MCU: heap iniziale R2 5928 B, prefissi liberi Runtime almeno 512 B
e worker almeno 2048 B. Altri ruoli non rimisurati. Free 14723 / largest 7680 B
sono snapshot di startup, non heap live. Sonda di 77,8 ms e core ripresi, poi
reset normale 330→331 e 10 s salutari prima della ripetizione. Archivio 22 / boot
311 conservato; righe libere e isolate, nessun errore; INFO ripristinato.

Indice bus R2 provato e **scartato**: immagine 5975205, compute +6,1%, ma
un timer 10 ms a +1563 µs. Nessuna adozione. Ripristino ordinario esatto cc2f
confermato dal SDK, boot 333; controllo readonly di 10 s salutare, archivio
invariato. cc2f è il riferimento sperimentale corrente, 25d53 resta il prodotto
storico non caricato ora. Sessione 71 mantiene la USB, nessun intervento fisico
pendente. Consolidamento funzionale host in corso, non nuova prova di prestazione.
Consolidamento host: default 152/160, gli otto TCP locali negati poi 8/8 passati
con accesso locale autorizzato; 10 gruppi mirati R2 ASan/UBSan passati. Banco
SDK esteso per le notifiche; il controllo negativo con perdita volontaria del
risveglio fallisce come previsto. Nessun C target cambiato per questa estensione.

Esperimento IRAM 9e42e6 / ELF4aadb5, SDKboot334: singolo mediana165µs,
max468; concorrente1ms mediana172,5µs ma un evento a+1255µs. **Scartato**,
nessuna adozione nonostante mediana e compute migliori. Ripristino ordinario
cc2f confermato, boot335; salute readonly10s, righe isolate, INFO e archivio invariati.

Vport Comm hint e10acd / ELFe3564f qualificato e selezionato come nuovo
riferimento sperimentale: due60s,4500campioni senza anticipi/oltre+1ms,compute
circa+5%,singolo mediana188/184µs;concorrenti simili. VM07originale600/600,max910µs;
32/32contesti. Nuova sonda77,1ms:heapiniziale5928B,prefissi Runtime>=512B/worker
>=2048B,altri ruoli non rimisurati. Free14867/largest7680sono snapshotstartup,
nonheaplive. Reset336→337 e10s salutari prima della ripetizione. INFO,archivio22/
boot311 e16righe isolate conservati. Host10ASan/UBSan,native2 e RowManagerOFF1
passati; negativo privato che omette il publisher perde i commit e fallisce4casi.

Salta soltanto il mutex Comm nel caso vuoto, con indicatore atomico pubblicato
da row_unlock; controlli originali sotto lock per il lavoro vero. Frequenze e
protezioni invariate. +8Bstatici con padding,+792Btesto,noIRAM controcc2f. Non è
prova elettrica Vport né garanzia sotto100µs. cc2f resta fallback sperimentale;
25d53èil prodotto storico,NON caricato. Scheda corrente e10,boot337,sessione71
USB mantenuta senza richieste fisiche. Indice,IRAM e osservatori OFF.

Ordinary IRQ preempt implementato dopo il piano,defaultOFF. Due casi
funzionali falliscono col vecchio Scheduler/Interpreter e passano col nuovo;
10gruppi ASan/UBSan,2nativi e2OFF passati. Conservati stato/ripresa/D10 e minimo
avanzamento; nessuna syscall o mutex interrotti a metà. Il solo pending viene
controllato fra istruzioni ordinarie; prossimo allarme armato prima del frammento
ordinario del checkpoint. Non è il vecchio esperimento safepoints.
SDK15b6c5/ELF2e75d3 compilato,auditpassati:0statici/IRAM/frame,+20Btesto controe10,
configSDKidentica. OTA in corso sessione71/comando28; SDKconfirmation e nuovi
60s vanno verificati prima di qualunque esito. Costo compute da misurare,nessuna
precisione sotto100µs o guadagno CPU dichiarati. Ripristino selezionato e10se
non utile/regressivo. Default sperimentaliOFF; nessunmain/tag/nuovaCI o criterio
originale chiuso. I checkpoint sotto sono cronologia.


## Checkpoint22dicembre — clock qualificato, variante senza osservatori in caricamento

Nuova politica first-resume migliora i concorrenti; due60sa1ebab tutti i concorrenti
entro+1ms,ma un singoloassoluto a+1093µs nella ripetizione: problema non chiuso.
Clock-bracket78e4eb/ELFb24abd,SDKboot328:2250campioni senzaoltre+1ms,VM07originale
600/600entro±1ms,max890µs e32/32contesti avanzano. Picchi concorrenti817/698/572µs,
ma mediana singolo286µs contro242: non dichiarare calo generalizzato o garanzia.
[Prove clock](../../tools/evidence/2026-12-22-deadline-clock-bracket/README.md). Vecchiofirst-step/post-wake isolato scartati;
indicebus non conclusivo,nuova prova preparata ma NON caricata.

Il targethardware ora usaµsPRIMA del count e un tick1µs di guardia;pending se la
deadline è passata durante campionamento/programmazione. No busywait o nuova
soglia. UnitSDK6casi passati,vecchioalgoritmo3fallimenti attesi. WitnessIRQ−5µs
nel controllo,+15µs nel candidato: una finestra,non tutti gliIRQ. FonteSDK5.5.4
verificata localmente;0RAM/IRAM/stack,+64Btesto.10ASanUBSanON+3OFF passati.
R2heapMCU5928B,prefissi>=512B/worker>=2048B su78e4eb,sonda94,6ms/core ripresi.
Freeheap èsnapshotstartup,non disponibilità live o qualifica di tutte le periferiche.

Reset normale328→329 e10s salutari dopo debugger. Candidato senza osservatori
cc2f2e/ELF01af11 compilato,auditpassati,OTA in corso nella sessione71,comando10:
NON dire già caricato/confermato finché mancaresult. Stessa politica funzionale
R2/Q16/first-resume/reentry/post-wake/clock-bracket/finalizer1ON,indice e vecchie
politicheOFF. Tutti SBB_DIAG_* assenti dallecompile_commands;logging/debugVM/
recorder regolari restano. Recupera720Bstatici,256BIRAM,5604Btesto contro78e4eb;
servono nuovi tempi MCU.[Piano consolidamento](CONSOLIDATE_R2_TIMING_WITHOUT_OBSERVERS_2026-12-22.md).

Fonte e default restano sperimentaliOFF; nessuna adozione prodotto/main/tag o
criteriooriginale chiuso. Riferimento25d53 ultimo restore ordinarioSDKboot317;
NON ripristinato dopo questi esperimenti. Board attuale da verificare al termine
OTA,unaBsoloUSB;seriale1C:29:04:C2:15:24/UID30962499065124. Camera diClaude esclusa.
Sessione71 mantieneUSB. PrecedenteErrno6 recuperato readonly,boot325/archivio22
invariati;nessun reset o replay nel recupero. Nessuna richiesta fisica pendente.
I checkpoint sotto sono cronologia,non stato hardware corrente.


## Checkpoint21dicembre — sonda publish provata, attesa lock righe correlata

DEC-R2-PUBLISH-COST-TRACE approvata «si prosegui»,implementata/defaultOFF e provata.
Una cattura18s:nel peggior wait1511µs extra,1399 fino aReady/112dopo;1201 in
RowManager,310 incheckpoint. Acquisizione mutex1001µs da+62a+1063,**stessafinestra**,
callerinline row_manager_round→vport_round,hal_lock(rm.lock). Nessun altroVM,
syscall o publish sovrapposto:le fasi publish non sono quantificate da questa
cattura,non prendere dati da un altro wait. [Prove](../../tools/evidence/2026-12-21-r2-publish-cost/README.md).
164Boggetti/BSSnetta+160,testo+1272,zeroIRAM,frame≤+32;6ASanUBSan/3nativi/3OFF
pertinenti eSDKON/OFF passati. Nessun miglioramento funzionale oCPU attestato.

Riferimento25d53 esatto/SDKboot292,60s+funzionali10s,archivio invariato,StopDelete,
INFO/16righeisolate;sessione53completata,USBchiusa. Nessun main/tag,criteriooriginale
o nuova CI chiusi. CacheSDK condivisa nuova sondaOFF maR2/finestra/syscallON,
non baselineprodotto. Le annotazioni sotto sono cronologia.

Nuova [diagnosi del proprietario del lock](PROPOSED_R2_ROW_LOCK_OWNER_TRACE_2026-12-21.md),
contratti concorrenti/budget256B definiti,**da approvare prima del codice**.
Non attribuire1001µs allaCPU oI2C:detentore e istante di rilascio non identificati.
Nessuna migrazione,skip di manutenzione o variazione dei controlli implementata.


## Checkpoint21dicembre — continuazione provata ed esclusa, riferimento recuperato

PianoDEC-R2-DEADLINE-CONTINUATION approvato «si!»,implementato/defaultOFF e provato
fisicamente con8e16istruzioni. Q8:relativo5/1000+8/200+0/50oltre+1ms,periodico
30/600fuori±1ms. Q16:singolo1/1000oltre+1ms,concorrente4/1000+4/200+0/50;
periodico600/600entro±1ms,max698µs. **Nessuna variante adottata**,timing aperto.
[Prove complete](../../tools/evidence/2026-12-21-r2-continuation/README.md).
4gruppi ASan/UBSan perquantum,2OFF,SDK/audit passati,0Bstatici/stack/IRAM,+28Btesto.
32contesti/watermark delle nuove immagini non eseguiti:già escluse dai tempi.

USBrecuperata dopo ricollegamenti;Riferimento25d53esatto identificato daappdescriptor
boot289,confermaSDK dedotta da sopravvivenza ai reboot conrollbackabilitato,
notifica non ricevuta.60s+funzionali10s,StopDelete/INFO/16righeisolate e archivio
invariato;sessione52completata,USBchiusa. [ProblemaUSB](../backlog/USB_POST_OTA_RECOVERY.md),
causa non attribuita. Nessun main/tag,criteriooriginale o nuova CI chiusi.

Nuova [diagnosi del costo publish](PROPOSED_R2_PUBLISH_COST_TRACE_2026-12-21.md),
contratti/task ownership/budget192B definiti,**da approvare prima del codice**.
Non riaprire l'approvazione della continuazione già completata. CacheSDKshared
Q16sperimentale,non produzione; usare artefatti/hash espliciti.
Le annotazioni precedenti sotto sono cronologia,non stato hardware attuale.


## Checkpoint21dicembre — continuazione approvata, USB da recuperare

DEC-R2-DEADLINE-CONTINUATION approvato esplicitamente «si!»,implementato/defaultOFF.
Riusa gli stati esistenti per mantenere l'urgenza dello stesso turno tra frammenti;
Wait/Yield/D10/debug e lifecycle la ritirano. Turno logico1000istruzioni e servizio
ordinario preservati. [Contratto,prove e ripresa](../../tools/evidence/2026-12-21-r2-continuation/README.md).
4gruppi ASan/UBSan e2OFF passati,SDKON/OFF e audit:0Bstatici/stack/IRAM,+28Btesto
controQ8. **Nessuna prestazione fisica nuova attestata.**

ON13e328f0 trasferito finoaFirmwareEnd,ma Hello postriavvio timeout e confermaSDK
non osservata. Secondo tentativo sola lettura fallito;sessioni46/47USBchiuse.
Richiesto scollegamento5s/ricollegamento all'utente. Immagine avviata da verificare,
**25d53 non ripristinata dopo questo upload**. Non dire che la scheda è sul riferimento.
Poi ripresa60s+VM07originale,32contesti/watermark e ripristinoesatto. Nessun'altra
approvazione di questo piano necessaria. Nessun main/tag o criteriooriginale chiuso.
Le annotazioni precedenti sotto sono cronologia,non stato hardware attuale.


## Checkpoint21dicembre — finestra misurata, Q8 escluso

Sonda finestra critica approvata («approvo»),implementata/defaultOFF e provata.
929µs extra:225 fino aReady,704 fino alla ripresa;526 nel frammento di un altro
contesto,con396µs di syscall annidate (massima publish289µs). Tempi di parete,
non CPU esclusiva. [Prove e contratto](../../tools/evidence/2026-12-21-r2-critical-window/README.md).
256B statici/zero nuova IRAM; nessuna modifica della politica di scheduling.

Confronto Q8 già previsto daR2: relativo0/1250oltre+1ms,ma VM07originale
**432/600fuori±1ms,max2479µs**; controlloQ16 **0/600,max684µs**.
**Q8 non adottato.** [Confronto completo](../../tools/evidence/2026-12-21-r2-quantum8/README.md).
La continuazione dopo8istruzioni perde l'urgenza prima della nona,publish.
[Nuovo piano](PROPOSED_R2_DEADLINE_CONTINUATION_2026-12-21.md) da approvare:
conservare precedenza nello stesso turno logico senza saltare servizi o limiti.
Nessuna implementazione di questa nuova politica,nessuna promessa10/100µs.

25d53 esatto ripristinato/confermatoSDK boot278,60s+funzionali/StopDelete/INFO e
16righe isolate;sessione44completata,USBchiusa. R2/sonde defaultOFF,nessun main/tag,
criterio originale o nuova CI chiusi. I checkpoint sotto sono cronologia.


**Checkpoint21dicembre — sonda syscall approvata e provata:** nuova opzione
SBB_DIAG_R2_SYSCALL_CONTEXT_TRACE defaultOFF,64Bstatici/256BIRAMallocata,
nessuna modifica di scheduling/protezioni. Due catture18s,1000riprese valide
ciascuna; **causa non attribuita**. Ready→VM887/989µs; all’IRQ osservato fuori
syscall,timerPT0 non marcato armato. Non escludere lavoro successivo all’IRQ.
[Prove](../../tools/evidence/2026-12-21-r2-syscall-context/README.md).
Riferimento25d53 esatto/SDKboot273,60s+funzionali/INFO/righeisolate e USBchiusa.
[Proposta finestra completa](PROPOSED_R2_CRITICAL_WINDOW_TRACE_2026-12-21.md)
da approvare prima del codice. Le annotazioni precedenti sotto sono cronologia.


**Checkpoint21dicembre — revisione worker4KiB approvata e verificata:** avvio
riuscito,stacklibero3188/3172B,32contesti e lifecycle fisici verificati. Falso
watchdog atomicoR2 corretto,uscitaSafe esplicitamente autorizzata. Confronto
core1/core0 non elimina tutti gli outlier (3contro1oltre+1ms,maxfast+1271µs);
nessuna adozione. [Prove](../../tools/evidence/2026-12-21-runtime-r2-worker4k/README.md).
Riferimento25d53 esatto/SDKboot270,60s+funzionali/StopDelete/INFO/righeisolate,
USBchiusa. [Prossima sonda syscall](PROPOSED_R2_SYSCALL_CONTEXT_TRACE_2026-12-21.md)
da approvare,non implementata. Ipotesi active/pending ritirata,mai caricata.
[Backlog riconnessione Flow](../backlog/FLOW_RECONNECTION.md) registrato separatamente.
Annotazioni precedenti sotto storiche,non stato finale.

**R2 approvata21dicembre:** risposta «Si approva procedi.».
[Primo incremento](RUNTIME_R2_IMPLEMENTATION.md) implementato/defaultOFF:
risveglio diretto,frammenti con budget logico/debug,worker con supervisione,
preparazione telemetria su copie e guardia modalità. Migrazione periferiche
NON completata. Gate host/SDK in corso,nessuna nuova precisione MCU attestata;
sessione35 sul riferimento prima dell’OTA. Non richiedere nuovamente questo piano.


**Progetto aggiornato21dicembre:** l’obiettivo non è un limite fisso del10%:
l’utente chiede di ridurre le attese strutturali, considerando anche10µs su1ms,
e consente lavoro di sistema sulcore0 se migliora le misure. Nessuna precisione
attestata. [Proposta completaR2](PROPOSED_RUNTIME_EXECUTOR_WORKER_R2_2026-12-21.md):
esecutorecore1/workerdi servizio,proprietà unicaVM,risveglio diretto,frammenti,
cancellazioni,supervisione,budget e confronto dei core. Nuovo piano da confermare
prima del codice; nessun task spostato o nuovo test hardware effettuato.
Riferimento25d53/boot237 eUSBchiusa sono l’ultimo stato verificato.


**Ultimo stato21dicembre — prove concluse:** Burst16 è migliore di64/8
nel concorrente, ma resta fallito (3/1000,1/200,0/50oltre+1ms). Singolo1ms e
VM07originale600 passano;nessuna garanzia generale1ms. Diagnosi:1196µs fraReady
eVM in un caso,causa interna ancora da distinguere. **Riferimento25d53 esatto
ripristinato/confermato boot237**,60s+funzionali passati,INFO/16righeisolate,
USBchiusa. [Prove](../../tools/evidence/2026-12-21-deadline-burst/README.md),
[ripresa corrente](../../tools/RESUME_2026-12-20.md).
Nuova [sonda di ammissione](PROPOSED_DEADLINE_ADMISSION_TRACE_2026-12-21.md)
proposta,NONapprovata; nessun’altra politica implementata. Tutti defaultOFF,
nessuna adozione/main/tag o criterio originale chiuso. Questo stato prevale
sui checkpoint storici sotto.


**Aggiornamento operativo21dicembre:** Burst64 caricato/confermato e misurato:
singolo1000/1000 entro+1ms(max877µs), concorrente ancora fallito
(15/1000,19/200,1/50 oltre+1ms). Nessuna adozione. Build16 valida ma upload
interrotto al chunk1744 per perditaUSB, prima di conferma; nessuna prova16.
Sessione31/porta chiuse, recupero USB richiesto. Ultima immagine confermata
Burst64;25d53 NON ripristinata a fine sessione. Stato e procedura nella
[ripresa corrente](../../tools/RESUME_2026-12-20.md),
[prove](../../tools/evidence/2026-12-21-deadline-burst/README.md).
Questo aggiornamento prevale sui checkpoint storici sotto. Tutti defaultOFF.


Ricognizione iniziale del 16 dicembre 2026, baseline codice `2b00657`. Le tabelle
IMP/OPEN mantengono le osservazioni di quel checkpoint; non approvano differenze
storiche. Le decisioni esplicitamente confermate riportate sotto integrano i
contratti nel solo perimetro approvato. Prima di nuovi impatti architetturali
restano obbligatori piano, arresto e conferma dell'utente.

## Precisazioni e sviluppi presenti nel codice

| ID | Implementazione osservata e motivo | Riferimenti e stato |
|---|---|---|
| IMP-01 | `row_adc` porta i middleware da17 iniziali a18. Condivide snapshot coerente del guadagno di fabbrica, senza task o cache duplicata; evita correzioni divergenti o doppie | Già annotato nel manuale struttura. `middleware/row_adc/CALIBRATION.md`, `definitions/system.yaml`; accuratezza e range restano fisici |
| IMP-02 | Console UART e USB dedicata a Flow; variante `usb_echo` separata. Il testo iniziale «console USB» non descrive più la configurazione reale | `sdkconfig.defaults`, `platform/esp32s3/main_esp32s3.c`, `tools/USB_ECHO.md`. Documentare questo assetto; non cambiare pin/mezzo senza piano |
| IMP-03 | Cinque contesti firmware più ISR; worker privati Platform/SDK per operazioni hardware. LED usa worker3072B/priorità3/core0 (DEC-SYSTEM-FAIRNESS-20261216 approvata); BLE lifecycle/host4096B/priorità3/core0 | `app/entry/contexts.c`, `tools/LED_DRIVER.md`, `tools/RADIO_BLE.md`. Non sono nuovi contesti applicativi; heap/stack MCU ancora da misurare |
| IMP-04 | Radio Wi-Fi/BLE realizzate, core portabile byte-stream, autenticazione e controllo USB inseriti nei percorsi esistenti; «radio futura» è storico | `middleware/flow_channel/radio_flow.c`, `platform/radio_core/`, `platform/esp32s3/radio_ble.c`, `tools/RADIO_TCP.md`, `tools/RADIO_BLE.md`, `definitions/flow.proto`. Integrazione software verificata, RF/ADC2/GATT fisici aperti |
| IMP-05 | Correzione ExitSafeMode: Attesa e codice caricato fermo; flag persistente contro commit parziale | Ripristina la macchina a stati, non la sostituisce. `tools/SAFE_EXIT.md`, `app/mode_manager/`, `app/program_manager/`; prove software e nuova immagine registrate |
| IMP-06 | SIM riallineata a rollback SDK: cambiare slot richiede verifica anche con trial=0; conferma esplicita | D79, `tools/BOOT_POLICY.md`, HAL system/storage. Non cambia la politica target; journal completo/power-loss/rollback fisico aperti |
| IMP-07 | I2C target conserva16handle per bus ma li riusa; registro32 dispositivi non limitato artificialmente a16 indirizzi. SIM rappresenta il dominio7bit | `tools/I2C_CACHE.md`, `platform/esp32s3/hal_bus_esp32s3.c`. Non aumenta cache MCU o scadenze; costi reali da misurare |
| IMP-08 | Timeout diagnostico non libera richieste ancora possedute da HAL; backend e comandi mantengono buffer/token e completamenti correlati | `tools/BENCH_BUS.md`, `tools/BUS_HAL.md`, `tools/BENCH_DIAGNOSTICS.md`, `tools/LED_DRIVER.md`; correzioni di durata e gestione errori |
| IMP-09 | Codice/protocolli generati da YAML/protobuf/DSDL; cache DSDL include provenienza e hash. Alcune rigenerazioni cambiano solo metadati | `tools/gen/`, `lib/generated/`. Non editare output o aggiornare hash senza confronto/revisione; dettagli in `tools/FINAL_VERIFICATION.md` |
| IMP-10 | La suite è cresciuta dai22 test dello scheletro al checkpoint146 e37 casi nativi; CI seleziona tutti gli `_threads$` e rifiuta selezione vuota | `test/`, `.github/workflows/ci.yml`. I conteggi iniziali non sono limiti finali; nessun esito CI remota attestato |

## Difformità e requisiti da decidere

| ID | Problema attuale | Azione ammessa adesso / arresto richiesto |
|---|---|---|
| OPEN-01 | PRG-01 contiene rifiuto70KB e capacità128KiB totali/64KiB codice | Mantieni il comportamento corrente, segnala il conflitto; nessuna riduzione né riscrittura del test originale senza piano confermato |
| OPEN-02 | UART_EXP43/44 è provvisoria e sovrapposta a SPI e console | Richiedi schema/pinout; non inventare pin o dichiarare coesistenza |
| OPEN-03 | VPORT_SEL alto=5V è un'ipotesi non misurata | Conferma elettrica sul banco prima di accettazione o cambiamento del BSP |
| OPEN-04 | Range conservativo3100mV di alcune letture vs riferimenti3.3V nel manuale | Nessun clipping o modifica arbitraria; misure e piano se cambia un contratto |
| OPEN-05 | La regola1 di struttura vieta HAL in app salvo entry, ma la stessa tabella assegna storage/platform_services ad altri moduli; codice usa anche hal_system | Incoerenza normativa preesistente esplicita. Non autorizza nuovi accessi e non va rimossa con refactor automatico; proposta di chiarimento/migrazione da approvare |
| OPEN-06 | Grafo astratto app/middleware aciclico; grafo di link target include il legame HAL→Platform→entry e richiede più scansioni | Non confondere cicli del linker con dipendenze logiche consentite. Commenti legacy in row_adc/CALIBRATION.md e CMake parlano di «Settings/Flow/meter cycle», ma l'estrazione attuale dei REQUIRES app/middleware non trova cicli. Non aggiungerne e non rifare il linking senza piano |
| OPEN-07 | «Da ogni contesto» nel manuale è un elenco ristretto; le API implementate hanno precisazioni operative ulteriori | Leggi contratto e chiamanti, non inferire thread safety. Chiarimenti o estensioni della proprietà richiedono piano |
| OPEN-08 | Margini memoria/stack, IRQ/cache, RF/ADC2, quote distribuite simultanee e merge di componenti CAN disconnessi non certificati | Conserva limiti documentati e prove aperte. Non sostituire i criteri reali con un modello host |

Il controllo del grafo in questa revisione legge i `sbb_module(REQUIRES...)`
dei24 moduli app/middleware e non trova componenti cicliche. È un riscontro
statico di quei collegamenti, non un'analisi di tutte le chiamate, hook o del
link SDK. `tools/check_includes.py` copre soltanto i prefissi SDK configurati.

## Problema di avvio misurato dopo la variante opzionale

OPEN-09: Runtime richiede 16384 byte di stack, ma il massimo blocco interno
libero al primo errore è 11860 byte; totale interno 19671 su heap distinti.
PSRAM al 94.974%, nessuno spostamento automatico approvato. Misura senza patch
nel report MATRIX_VARIANT. La [proposta RMT](PROPOSED_RMT_MEMORY.md) è distinta
da DEC-MATRIX: la variante per-riga da 16 KiB è stata approvata esplicitamente
il 16 dicembre 2026 dopo la spiegazione; implementazione e verifiche in corso.
Il pool condiviso da 24 KiB non è approvato.

## Registro delle approvazioni future

### DEC-MATRIX-20261216 — stessa immagine con o senza U77/CH446

Piano confermato dall'utente nella chat «Riprendi implementazione firmware»:
U77 viene montato soltanto insieme alla CH446Q; il suo ACK a0x21 identifica
la variante con matrice. L'assenza deve consentire avvio normale, senza errore
hardware per quel solo componente. Flow non deve offrire collegamenti NET/Y7
né riferimento analogico bufferizzato nella variante senza matrice.

Verificati branch wire-matrix@510e92eb e backbone-55x55@9027140a. U77 controlla
solo RST/DAT/CS-CK/STB della CH446; gli altri12GPIO sono no-connect. U25@0x20
e U73@0x22 controllano i gate e restano obbligatori, così come INA226@0x40.
Reti di alimentazione e bus I2C condivisi non vengono disabilitati.

Implementazione nel perimetro approvato: sonda indirizzo I2C sul worker esistente,
cache atomica UNKNOWN/ABSENT/PRESENT nella HAL rows, classificazione all'avvio
prima dell'isolamento, controlli delle operazioni NET e generatore bufferizzato,
tre campi additivi Info11..13 e filtro nel client Flow Python. Nessun nuovo
task/coda, pin, capacità di memoria o limite di sicurezza modificato. La sonda
riusa un descrittore privato senza payload, senza cambiarne il layout; la normale
hal_bus_transfer continua a rifiutare transazioni vuote.

La sonda dedicata SDK5.5.4 restituisce ESP_ERR_NOT_FOUND soltanto per NACK,
mentre timeout e altri errori diventano guasti e mantengono Recupero. Non viene
usata la lettura generica dei registri per classificare l'assenza: il precedente
driver di trasferimento aggrega più errori SDK nello stesso HAL_NO_ACK.
Un U77 già rilevato presente non viene riclassificato assente dopo un guasto.

Senza matrice, connect è HAL_NOT_SUPPORTED; una richiesta di isolamento del
blocco fisicamente assente completa come già isolato, senza traffico verso0x21.
UNKNOWN non permette connect. I gate delle righe, GPIO, ADC e PWM diretto non
sono esclusi. La HAL getter è leggibile da ogni contesto; il setter è soltanto
di avvio, prima dei contesti, non un comando applicativo/Flow.

Compatibilità: numeri e significato dei campi esistenti invariati; vecchi client
possono ignorare i nuovi campi. Un client nuovo tratta Info legacy/UNKNOWN come
assenza di autorizzazione a offrire le funzioni opzionali. Capabilità separate
da modalità operativa/sicurezza, sempre da rispettare. Il firmware rifiuta i
comandi incompatibili anche se un client non filtra la propria interfaccia.

Alternative escluse: ignorare tutti gli errori I2C, saltare verifiche dei gate,
fingere completamenti di connect o dedurre la CH446 dal solo nome firmware.
Ripristino: revert della modifica opzionale; nessuna migrazione di partizioni,
NVS o pacchetti, nessuna eFuse. Richiesti test con/senza U77, guasti e confini
SDK, protocollo/client, suite complete e nuova verifica fisica. Gli esiti sono registrati nel [report](../../tools/MATRIX_VARIANT.md); le vecchie
prove restano storiche. Il [contratto aggiornato](OPTIONAL_MATRIX.md) integra
esplicitamente SYS-02 e Flow senza riscrivere il manuale originale.

### DEC-USB-20261216 — avvio della sola diagnostica USB

Stato: **confermato dall'utente, implementato e verificato nel perimetro**.
Conferma del 16 dicembre 2026 nella chat «Riprendi implementazione firmware»:
«ok procedi. considera quetsa versione non ha la matrice crossbar» in risposta
al piano limitato spiegato prima del codice. Non è un'approvazione generale
di modifiche a sicurezza, avvio o assenza della matrice nel prodotto completo.

Ambito HAL-08: soltanto SBB_USB_ECHO in platform/esp32s3/main_esp32s3.c.
Valori MCU sicuri → coda privata di 4 completamenti → Alert armato → inhibit → USB.
Nessun nuovo task, pin/soglia/HAL pubblica o percorso applicativo modificato.
La coda è persistente durante la diagnostica; gli errori impediscono l'eco.
Il rollback del codice è il ripristino del solo ramo diagnostico precedente;
prima del flash è conservato un backup integrale della scheda.

Alternativa scartata: ignorare HAL_INVALID_PARAM e avviare comunque USB senza
protezione pronta. La console UART non è trasferita sulla USB. La scheda
disponibile non ha crossbar: nessun fallback che ne finga la presenza è aggiunto.
Requisiti Safety e contratti HAL restano invariati; vengono rispettate le
precondizioni della HAL già esistente. Nuovi cambi fuori da questo ambito
richiedono un altro piano confermato.

Prove: 10 casi dell'entry reale normali/sanitizzati (il vecchio codice ne fallisce 9),
tre gruppi CTest per profilo, quattro build SDK e Alert IRAM/DRAM. I payload
non diagnostici restano identici salvo descrittore ELF e footer. HAL-08/1 passa
sul dispositivo fisico; tempi elettrici e altri criteri restano aperti.
Dettagli e limiti: [report hardware](../../tools/HARDWARE_USB_2026-12-16.md).

La richiesta del 16 dicembre 2026 stabilisce il processo: segnalazione e arresto
prima di implementare impatti architetturali, ripresa dopo conferma del piano.
Non contiene l'approvazione di un nuovo piano tecnico per OPEN-01..08.

Per ogni futura decisione registra: ID, ticket/requisito, stato proposta/approvata/
implementata/verificata, data e riferimento alla conferma dell'utente, piano e
alternative, D#/pagine coinvolte, compatibilità/migrazione, rischi, verifiche e
commit effettivo. Aggiorna i contratti normativi interessati solo nel perimetro
confermato, conservando questa baseline. Non è dichiarata alcuna approvazione
tecnica ulteriore rispetto ai piani DEC-USB-20261216 e DEC-MATRIX-20261216
registrati sopra.

### DEC-MEM-RMT-20261216 — buffer alternativi TX/RX per riga

Conferma esplicita nella chat, 16 dicembre 2026: «si procedi con la proposta della memoria e continua quello che stavi facendo», dopo la spiegazione della variante raccomandata da 16 KiB. Il [piano](PROPOSED_RMT_MEMORY.md) autorizza soltanto la union privata dei buffer TX/RX di ciascun PulseJob. Restano 16 job indipendenti, 256 elementi TX, 512 word RX, stati e proprietà fino a cleanup e consegna del completamento invariati. Nessun pool fra righe, nuova allocazione, trasferimento in PSRAM, modifica di stack, task, API o protezioni.

La modifica riguarda HAL-06/IO-04 e la verifica dell’avvio HAL-03/CTX-01/HLT-01/02. Il risparmio atteso di 16384 byte richiede conferma da ELF e hardware; non prova automaticamente avvio e margini. Se insufficiente, fermarsi prima di un altro piano di risorse. Le prove elettriche RMT restano aperte senza strumenti/sensore.

### OPEN-10 — watchdog System dopo il recupero RAM

DEC-MEM-RMT-20261216 recupera esattamente16384 byte da ELF; Runtime è ora creato sulla scheda. OPEN-09 è quindi risolto limitatamente a quell’allocazione, non ai margini sotto carico o alla stabilità generale. [Prove](../../tools/RMT_MEMORY_2026-12-16.md). Il firmware completo si riavvia ancora: il log SDK identifica System/CPU0 che non alimenta il watchdog. Nessuna nuova modifica a priorità, cadenze, timeout o protezioni è stata applicata. Distinguere la diagnosi ammessa da una correzione che tocchi l’architettura: in quel caso presentare un piano e attendere conferma. La scheda è riconsegnata con usb_echo verificata.

### Proposta distinta DEC-CPU-240-20261216 — NON APPROVATA

OPEN-10: due stop reali sul watchdog e contatori RTOS mostrano System READY e core0 saturo a160MHz. [Piano concreto](PROPOSED_CPU_CLOCK.md): provare240MHz nominali, preservando contesti/core/priorità, stack, Safety e watchdog, con rollback e collaudo senza rehandshake. La scelta non è stata implementata né dedotta dalla conferma della memoria.

### Conferma DEC-CPU-240-20261216

Il16 dicembre2026 l’utente conferma esplicitamente «si procedi con i 240MHz e i test scheda». Approvata la selezione nominale240MHz e la verifica della configurazione risolta, preservando tutti i contesti/core/priorità, stack, buffer/capacità, campionamento e watchdog. [Piano](PROPOSED_CPU_CLOCK.md). Implementazione e verifiche in corso; nessun esito fisico dedotto dall’approvazione. Le precedenti note NON APPROVATA descrivono il checkpoint anteriore a questa conferma. Se il margine resta insufficiente, fermarsi prima di altre modifiche di risorse.

### Esito DEC-CPU-240 e OPEN-11 — continuità USB

Candidato240MHz conservato nel ramo firmware/cpu240-validation, senza promozione a main: software/build passano, sessione600s fallita dopo256s con COM_INVALID_MESSAGE. Diagnosi distinta intercetta USB_DISCONNECTED transitorio; nessuna nuova patch. CPU0 idle circa0.54% nello snapshot; requisito CTX-01/2 sotto5% non soddisfatto. Il tratto senza watchdog non chiude OPEN-10 o i criteri comuni. [Esiti/limiti/rollback eseguito](../../tools/CPU240_2026-12-16.md). Scheda riconsegnata usb_echo160MHz,10240B identici. [DEC-USB-LINK-20261216](PROPOSED_USB_CONNECTION.md) resta NON APPROVATA/NON IMPLEMENTATA: richiede consenso distinto prima di modificare la latenza del distacco.

### Follow-up CI candidato CPU240

Run49840177809 fallita:149/149 cooperativi,37/38 nativi; can_capture_i2c_delayed_digital_threads interviene con Safety0x0301 a3031µs di età monitor. Board e immagine passano, demo saltata; nessun retry o allargamento di soglie. Run main di riferimentodbee1e8/49840564688 verde149/38/1. Questo non cancella il fallimento candidato, che resta problema aperto separato dalla proposta USB. [Prove](../../tools/evidence/2026-12-16-cpu240/published-ci.json).

### Conferma DEC-USB-LINK-20261216

Il16 dicembre2026 l’utente conferma «si approvo il piano se necessario al funzionamento della scheda, continua». Approvato il [piano USB30ms](PROPOSED_USB_CONNECTION.md), limitatamente al filtro nel worker esistente, senza modifiche a SDK, watchdog, Safety, contesti/priorità/stack/capacità. Il candidato combina questo filtro con il precedente clock240MHz già approvato. Le precedenti note NON APPROVATA restano checkpoint storici; non autorizza ulteriori risorse o estensioni della finestra.

### Esito DEC-USB-LINK con CPU240

Sorgente768cd97 verificato:150/150 normali e ASan/UBSan,38/38 nativi per entrambi, quattro profili SDK; CI49848836389 verde150/38/1. Test fisico600.140s/un solo Hello, ExitSafe,60s senza Flow, USB10240B identici e nuovo avvio dopo7.06s senza USB superati. Firmware completo240MHz lasciato inIdle, programma fermo e righe isolate; matrice/buffered reference non esposte. [Report e prove](../../tools/USB_LINK_2026-12-16.md). Le precedenti consegne usb_echo e note NON APPROVATA sono checkpoint storici. Diagnostica GDB successiva perturbata con ripartenza ed errore host, registrata separatamente; riavvio e60s senza debugger poi verificati. Non certifica tutti i carichi o il distacco USB mantenendo alimentazione esterna; CTX-01/2 sotto5% resta non soddisfatto, nessuna nuova riga originale chiusa. Nessuna estensione di finestra, cambio scheduler/stack/buffer o altra modifica architetturale approvata dal solo esito positivo.


### DEC-SYSTEM-FAIRNESS-20261216 — approvazione e candidato

Il16 dicembre2026 l’utente conferma «ok! procedi con i lcambii priorità!». Approvato il [piano dei due cambi di priorità](PROPOSED_SYSTEM_FAIRNESS.md): System2→3 e worker hal_led2→3, mantenendo Safety5, I2C4, gli altri task, gruppi/core, stack, buffer/code, cadenze, timeout e watchdog1s. Il candidato è implementato in un ramo di verifica; regressioni e collaudo ancora in corso, non dichiarati superati. Nessuna autorizzazione ad altre risorse o ottimizzazioni. Le precedenti etichette NON APPROVATA riguardano il checkpoint anteriore a questa conferma. La copia storica reference/ resta intatta.

## DEC-OTA-FINALIZE-20261216 — approvazione e implementazione candidata

Approvazione esplicita «si procedi» il16 dicembre2026 al piano pubblicato sul ramo candidato. Estensione circoscritta a HAL storage, finalizzazione FW locale/CAN, risorse e cancellazione descritti nel [piano](PROPOSED_OTA_FINALIZATION.md). Aggiunto worker privato4096B/priorità3/core0 e motore di proprietà condiviso SIM/ESP. [Guida e contratti](../../tools/OTA_FINALIZATION.md). Nessuna modifica alle fonti storiche, alle altre priorità, code/stack, watchdog e soglie Safety. Le prove precedenti restano riferite ai propri sorgenti; gate completi e banco ancora da concludere.

## OPEN-FW-READBACK — misurato il17 dicembre2026

I gate software del worker sono conclusi, inclusi nativi ASan/UBSan38/38 e CI49929687745. MCU600s e60s senza Flow passati. OTA fallisce anche senza debugger; al punto diagnostico di annullamento phaseFW_VERIFY, writerVERIFYING,1245184/1439648B riletti, worker non creato. Non attribuire questa prova a blocco SDK né dichiarare superata l’OTA. [Rapporto](../../tools/OTA_FINALIZATION_2026-12-17.md). La [strategia HAL map proposta](PROPOSED_FW_READBACK_MMAP.md) richiede conferma esplicita e non modifica ancora la normativa corrente.

## Conferma e implementazione DEC-FW-READBACK-MMAP-20261217

Il17 dicembre2026 l’utente risponde «procedi» dopo la spiegazione della proposta. Implementata nel solo writer la rilettura con HAL map, conservando scratch256B e4096B per giro. Bounds e fallimenti della vista annullano prima del job; nessuna vista trattenuta o copiata nel master. Sei casi mirati sul writer reale più integrazione USB/proof/target passati; gate completi e MCU da terminare. La diagnosi e i fallimenti precedenti restano storici. [Decisione e limiti](PROPOSED_FW_READBACK_MMAP.md).

## Qualificazione DEC-FW-READBACK-MMAP-20261217

Il [rapporto di banco](../../tools/FW_READBACK_MMAP_2026-12-17.md) registra software/CI,600s USB,4720/5120B interni e1424B di stack libero osservato, OTA sana entro30s con conferma al riavvio, rollback automatico/FW_BOOT_FAILED e ripristino completo. Il caso bloccato è resettato dal TaskWDT IDLE0 prima del limite del guard: non attribuire questa prova alla scadenza30s. I criteri originali restano intatti; aggiornate soltanto FW-01/1 e FW-02/1. Nessuna altra modifica architetturale autorizzata implicitamente; futuri carichi/immagini devono preservare il margine e richiedono un piano confermato se cambia un contratto.


## Proposta DEC-WDT-IDLE-HOOK-20261218: nessuna implementazione autorizzata

Riprodotto sulla0.7.0 il messaggioSDKtasknotfound con chiamanteIDLE1/Core1,lookupNULL e ritorno all'idle_hook_cb verificati dall'ELF/immagine fisica. È una diagnosi separata, non qualifica della primaOTAfallita o del candidato. [Evidenza e limiti](../../tools/SDK_WDT_IDLE_CALLER_2026-12-18.md).

[Nuovo piano proposto](PROPOSED_WDT_IDLE_HOOK_FIX.md):serializzare nel solo hookIdle il controllo della maschera e ilreset con lo spinlockSDK esistente,in una copia privata della singola sorgenteSDK5.5.4; nessuna modifica alSDKcondiviso,APIpubblica,insieme di task monitorati o timeout. Il pianoSDKSizeprecedente vietava patchSDK:fermato il lavoro dipendente fino a conferma esplicita. Nessun sorgenteSDKoCfunzionale modificato; il piano a maschere rimane distinto e non approvato.

## Proposta DEC-CPU-DIAGNOSTIC-20261218: misure senza halt

[Contatori diagnostici temporanei](PROPOSED_CPU_DIAGNOSTIC_COUNTERS.md) proposti dopo il recuperoUSB e il nuovo archivio516/SYS_WATCHDOG/PART_SAFETY. Nuova lettura HAL indipendente dei due Idle, contatori proprietari Safety/Power e log limitati,flagOFF di default,budgetstatico256B,nessuna allocazione/task/cambio protezioni. Impatto su contratto HAL e costi di diagnostica:non approvato,nessuna API/flag/contatore firmware implementato. Distinto dai piani SDKIdle-hook e remote-scan,entrambi ancora separati e non approvati. Continuano soltanto prove baseline già autorizzate e CI.

## Conferma DEC-CPU-DIAGNOSTIC-20261218

Il18 dicembre2026,l’utente risponde «si procedi» alla spiegazione semplice della versione temporanea di misura. Approvato il piano CPUdiagnostic senza halt nel perimetro pubblicato:APIHAL di sola lettura indipendente,contatori Safety/Power,flagOFF,limite256B/8record/s,protezioni invariati e ripristino baseline. Implementazione e prove in corso,non qualificate. Non approva pianiSDKIdle-hook/remote-scan né modifiche operative successive.


### DEC-CPU-DIAGNOSTIC-20261218 — variante in verifica

Flag OFF di default; estensione HAL di sola osservazione con backend SIM/ESP e stato indipendente dal carico aggregato. I contatori Safety/Power restano del proprietario, senza nuovi task/lock/heap. Catalogo F070..F077, decoder e test sotto tools/test; [guida dei record](../../tools/CPU_DIAGNOSTIC_COUNTERS.md). Test modulari ON/OFF e dodici casi decoder superati; regressioni complete, SDK, budget RAM e prova fisica ancora in corso. Nessuna ottimizzazione CPU dichiarata e nessun nuovo criterio originale qualificato.


### Esito DEC-CPU-DIAGNOSTIC-20261218 — R1 respinta

Codice sperimentale b48c5d9:156SIM/156sanitizzati/38nativi/38nativi sanitizzati e quattro profiliSDK OFF/ON superati,statica+112B. Confronto fisico600s+60s:73,8837%baseline contro75,1628%R1,+1,2791punti oltre il limite1punto. Contatori integri:core0≈99,784%,core1≈49,956%,Safety≈2519,602valutazioni/s,Power≈759,800coppie/s;nessun errorePower nel segmento attivo. Gli errori3/6 all’avvio restano tracciati separatamente. LaR1 non è qualificata come osservatore e non viene promossa a firmware operativo. [Rapporto](../../tools/CPU_PROFILE_BOARD_2026-12-18.md),[ripresa corrente](../../tools/RESUME_2026-12-18.md). RipristinoOTA fallito aEnd30,001s;baseline inattiva rilettaSHA343,poi selezionata con lo strumento ufficialeSDK. Controllo finale:slot1/seq14SDKVALID,SHA343,60,343s stabili,EMPTY/Idle1/righe isolate,archivio516. Nessuna prova di successoEndOTA attribuita al recuperoSDK.

R2 di alleggerimento della sola sonda [proposta separatamente](PROPOSED_CPU_DIAGNOSTIC_R2.md),non approvata e non implementata. Non saltare controlliSafety,non modificare il filtro10ms e non usare l’approvazioneR1 come consenso aR2,SDKIdle-hook o remote-scan. I criteri originali rimangono invariati.


## DEC-POWER-10HZ-20261219 — tempi approvati

Il19 dicembre2026 l'utente conferma esplicitamente «si» al [piano concreto](PROPOSED_POWER_10HZ.md): acquisizione V/I100ms, snapshot valido150ms, soglie su nuovi campioni con intervento al secondo sovraccarico consecutivo (circa100–200ms più jitter), manutenzione Safety10ms/attesa20ms. ISR/Alert hardware immediati e soglie elettriche invariate; heartbeat Safety50ms, watchdog, core, priorità e capacità invariati. La durata della coppia V/I resta limitata a3ms e la prima conversione attende1ms: non confondere queste scadenze con il periodo100ms. È una revisione esplicita di D1/PWR-01/SAF-01/CTX-01, non una prova dei vecchi criteri1ms/10ms. Nessuna migrazione di protocollo o storage. Implementazione candidata in qualificazione; nuova misura per-core e accettazione fisica delle protezioni sotto carico non ancora dimostrate. La R2 diagnostica del18 dicembre rimane distinta e non approvata.


### Eccezione approvata: misura dopo cambio VPORT

[DEC-POWER-10HZ-REFRESH-20261219](PROPOSED_POWER_10HZ_REFRESH.md) è confermata con «Approvo l’eccezione». Il cambio tensione richiede una coppia monouso tramite Safety e accetta solo una tensione la cui acquisizione è iniziata dopo il cambio. Verifica10ms e soglie95–105% invariate, spegnimento su errore,10Hz a regime. Due funzioni Power, nessun nuovo formato/task/coda/heap; massimo32B statici aggiuntivi da verificare. Candidato in qualificazione; le regressioni precedenti di ROW-04 sono conservate, non mascherate allargando le scadenze.


### Prova fisica19dicembre e stato di consolidamento

[Prova](../../tools/POWER_10HZ_BOARD_2026-12-19.md):73,90→61,25% complessivi,600s+60s senzaFlow, nessun reset. Misura successiva per attività: core0 81,43%, core1 39,35%, senza peer; [esiti](../../tools/CPU_TASKS_BOARD_2026-12-19.md). Fonte numericaD1 in definitions ancora storica: consolidarla prima della versione definitiva secondo la ripresa19dicembre, senza cambiare snapshot originali o reintrodurre1ms. Su istruzione utente le prove hardware precedono le simulazioni nelle ottimizzazioni; qualifica finale aperta. [Attribuzione task approvata e implementata](PROPOSED_CPU_TASK_ATTRIBUTION.md): nessuna ulteriore ottimizzazione da applicare prima della scelta dell'utente.

## DEC-CAN-DIAG-20261219 — diagnostica approvata

L’utente conferma «si» alla [proposta](PROPOSED_CAN_DIAGNOSTIC_2026-12-19.md): snapshotHAL solo lettura, cinque parole statiche entro32B, quattro record/s, flagCAN separatoOFF e mutuamente esclusivo col profiloCPU. Una solaUSB sul gateway con schede unite ai pogo; nessuna modifica funzionale CAN o ottimizzazione approvata. Implementazione/prova fisica in corso, esiti non ancora attestati.

### Esito diagnosticaCAN19dicembre

[Misure e ripristino](../../tools/CAN_DIAGNOSTIC_BOARD_2026-12-19.md): immagineONad41 su prima scheda verificataSDKVALID,0TXok/0RX anche con secondaunita, erroribit e nessuna rotta remota. Ripristino79ab viaOTA con avvio60s verificato; nessun readbackROM finale. [Revisione elettrica](../../tools/CAN_SCHEMATIC_REVIEW_2026-12-19.md): nessuna causa dimostrata; misurare alimentazione dopoD6 e segnali/terminazioni. Precisato il commento dell’API: bus_errorsSDK si azzera anche inrecovery. Correzione solo documentale, nessuna variazione al codice eseguito dell’immagine4acf5d6. Punto3 e qualificazioneCAN ancora aperti.

### Confronto continuo B–C e ripristino finale

[Misure19dicembre](../../tools/CAN_TRANSITION_BOARD_2026-12-19.md): coppiaB–C comunica nella primafase; B sola senzaACK, contatoreavvii39 invariato fra unite/sola. Ricongiungimento perdeUSB, segmento finale incompleto. Ripristino79ab riletto esatto slot0/seq3SDKVALID e controllo60s stabile49→49; segnalazioneSDKtasknotfound ancora presente e gatecleanOTA2 fallito conservato. Nessuna modifica firmware/SDK/retry applicata. PropostaSDKIdle-hook non approvata, nessuna autorizzazione implicita a correggerla da questi esiti. La qualificazioneCAN completa/CPU sotto carico resta aperta.


## DEC-CORE0-DISCOVERY-SCAN-20261219 — esperimento approvato

Il19 dicembre2026 l’utente conferma «Approvo l’esperimento» al [piano](PROPOSED_CORE0_DISCOVERY_SCAN_2026-12-19.md). Cambiamento limitato ai giri privati della discovery: maschere locali32bit degli slot remoti `used`, acquisite sotto il mutex esistente, e rivalidazione dello slot sotto il lock originale prima di agire. Allocazione/identità dei peer restano di proprietàCAN; non vengono conservati puntatori oltre il lock, né introdotti task, code, memoria persistente o nuoveAPI. Snapshot rinnovati fra le fasi; `used` include anche LOST/detached dove necessario, senza sopprimere la relativa manutenzione. Frequenze e capacità restano quelle esistenti, nessuna nuova derogaD# o revisione del protocollo.

Sorgente candidato9f2402e; staticdelta0 rispetto al riferimento, incrementi perframe entro32B (discovery+16B, summary+16B, helper32Bnuovo; cammino annidato fino+48B). Stack allocati invariati. [Prova fisica in corso](../../tools/CORE0_DISCOVERY_BOARD_2026-12-19.md): non è ancora una qualificazione di rete multi-scheda, un risultatoCPU o una chiusura del requisito originale. La diagnostica resta temporanea eOFF di default. Rinvio del recuperoUSB/CAN non significa problema risolto.


### Esito del primo esperimento Core0

[Misura fisica](../../tools/CORE0_DISCOVERY_BOARD_2026-12-19.md): Core0 82,06→65,42%, Core1 40,22→41,77%, staticdelta0B. Fonte9f2402e, conferma risorse e71casi unitari/2concorrenti sanitizzati; candidatoOFF164bb209 riletto esatto/SDK VALID e60s finali stabili. Beneficio su scheda singola, non qualifica multi-scheda, requisitoCPU<5% o intero firmware. Per successive iterazioni l’utente prescrive60s perversione, riferimento riusato e nessun doppio flash/rilettura a ogni tentativo; osservatore temporaneoON nella sessione eOFF alla fine. I tempi1ms del giroCAN restano invariati: non ogni blocco ha lavoro da rifare a quella cadenza. Nessun’altra variazione di tempi/servizi è approvata da questo risultato.


## DEC-CORE0-CLOCK-SCAN-20261219 — screening approvato

Approvazione esplicita «si» al piano della sola condizione locale. Fontef7a2bab: sotto il lock originale il loop125indirizzi è saltato soltanto quando known==verified sui16byte; per ogni differenza ricerca circolare invariata. Servizio1ms, protocolli, fencing/authority, timestamp, limiti e risorse preservati. RAMstatica0B nuova, stack+16B entro32B approvati. [Misura fisica60s](../../tools/CORE0_CLOCK_BOARD_2026-12-19.md): Core0 65,48→62,19%, Core1 41,83→38,07%;57casi normali e57sanitizzati passati. È un candidato di banco con diagnosticaON temporanea, non nuova qualifica completa o decisione sui periodi. ReadbackSDK finale e rete ancora aperti.


## DEC-CORE0-SIGNAL-EMPTY-20261219 — screening approvato

Approvazione esplicita «si». Source72c0e9b: solo il predicato di lavoro in signals.c, sotto il lock esistente dopo la revoca/mapping. Ritorno anticipato soltanto a coda vuota e senza drop; altrimenti percorso originale. Preservare questo ordine e il fallback per perdite differite,32slot, budget8, timestamp/epoch/priority e servizioCAN1ms. Nessuna nuova risorsa statica o variazione di stack. A traffico attivo si aggiunge un breve controllo protetto, da qualificare sotto carico. [Screening fisico60s](../../tools/CORE0_SIGNAL_BOARD_2026-12-19.md): Core0 62,19→58,84%, Core1 38,07→37,30%;73casi normali/73sanitizzati e un concorrente sanitizzato passati. Candidato diagnosticoON temporaneo, readback finale/rete/consolidamento ancora aperti.

## 19 dicembre2026 — sonda temporanea CAN R3

Qualificato il costo incrementale nella stessaimmagine/accensione, dopoR1/R2 respinte: [rapporto](../../tools/CORE0_PHASE_BOARD_2026-12-19.md), [pianoR3](AUTO_CORE0_PHASE_TIMING_R3_2026-12-19.md). DefaultCPUflagOFF; conON il bridge campiona1/128,48B, getterdiagnosticolevel in lettura e recordF07D–F080, nessuna nuova capacità o modifica dei16byteLogRecord. LivelloCAN INFO/DEBUG abilita soltanto la sonda; il confrontoWARNING era temporaneo, tabella originale ripristinata. Non disabilitare log come ottimizzazione di prodotto. Le percentualiCPU core/task restano separate dagli elapsed span inclusivi di attese/IRQ. Ogni candidato funzionale deve migliorare il consumo e passare i controlli; la delega automatica della sessione finisce soltanto a interruzione esplicita, senza estensione generica a future sessioni. Nessun criterio originale chiuso.

## DEC-CORE0-RX-COMPARE/DEFAULT-OFF-20261219 — delega temporanea CPU/RAM

[Studio fisico](../../tools/CORE0_RX_BOARD_2026-12-19.md): confronto duepercorsiRX nello stesso binario/boot98, con contatoregiriRuntime diagnostico. Core0−4,9807punti eCore1−1,2248, giriRuntime+0,35%; il vecchiofallimentoaf95ad2 resta tale, nuova domanda/criterio registrati prima. FlagRX_COMPARE separato/defaultOFF e subordinatoCPU_PROFILE, nuoviIDappend-onlyF081/F082 sullo stesso record16B. Selettorebench source13 eRuntimecounter spariscono senzaflag; nessun task, APIcomando, protocolloFlow, periodo, capacità o protezione modificato. La mascheraRX privata node!=0 usa padding e viene aggiornata con il nodo sotto lock; conserva transizioni unbound/rientranti. Source481261f prepara percorsoottimizzato ordinario; selezione subordinata a provaOFF, regressioni e audit. Rete/pieno carico, CPU<5%, consolidamento integrale ancora aperti.

Esito defaultOFF dello stesso piano: CPUaggregata49,2581→45,9677%, source481261f/immagine3c601cb1 lasciata sullaB, diagnostica tuttaOFF. Memoria/stack invariati e75casiCAN/clock normali+75sanitizzati piùcan_threads sanitizzato superati sul percorsoottimizzato. [Report e limiti](../../tools/CORE0_RX_BOARD_2026-12-19.md). Ottimizzazione trattenuta per questo banco, non qualifica integrale né prova percoreOFF; nessun criterio originale chiuso.

CLOCK-PEER-DIRTY bcf0f1b sperimentato nella delegaattiva e respinto: Core0−0,9465punti, media−0,3151, non soddisfa il piano. I3filefunzionali sono ripristinati e RXOFF3c601cb1 ricaricato/confermato; nessun nuovo contratto privato/bitdirty permanente. [Fallimento conservato](../../tools/CORE0_CLOCK_PEER_DIRTY_REJECTED_2026-12-19.md). Nessun criterio originale modificato.

## TUNNEL-COPY-R2/OFF — approvazione esplicita e prova da completare

L’utente approva la guardiaFREE prima delle copie5312B/giro, prima diDMA. R2ON56dd418 misuraCore0−0,8269punti,Core1+0,0229; sotto il suo filtro, ripristinoRXOFFtrasmesso ma Hello nonrisponde, anche su nuovaapertura read-only. Nessuna confermaavvioSDK o immaginecorrente attestata; USB5s richiesta, nessun altroflash/erase/resetSDK. Nelcheckout il soloTunnel è tornatoRX; proposta conservata nelcommit. VerificaOFF37bc5df3 costruita/auditpassati secondo [nuovo piano antecedente](APPROVED_TUNNEL_COPY_OFF_2026-12-19.md), non caricata/provata in attesa di recuperoUSB. [SommaCPU](../../tools/CPU_CUMULATIVE_2026-12-19.md) distingue scenariaritmetici da misure cumulative reali; nessun ticket chiuso o capacità/tempo/protezione modificato.

TUNNEL-COPY-OFF: USB recuperata dopo ricollegamentoutente, nuovaOTA37bc5df3 confermata e60s boot112 stabile. CPUaggregata45,9677→44,7419%, risorse/frame invariati; regressioniTunnel/Flow normali/sanitizzate piùcan_threads/flow_threads sanitizzati passate. GuardiaFREE mantenuta comeapprovata; R2ON resta con il suo vecchioesito. [RapportoOFF](../../tools/CORE0_TUNNEL_OFF_BOARD_2026-12-19.md), nessunDMA/contratto/tempo/capacità cambiato o criteriooriginale chiuso.


## GiroCPU Comm, driverCAN, quoteCAN e primo Core1 —19dicembre2026

Nella delegaCPU/RAM temporanea sono stati registrati i pianiAUTO_COMM_PROFILE, AUTO_COMM_PROOF_WORK, AUTO_CAN_DRIVER_IDLE, AUTO_CAN_QUOTA_EMPTY eAUTO_CORE1_REMOTE_SCAN prima dei rispettivi interventi. [Tracker](../../tools/CPU_PASS_ORDER_2026-12-19.md). Ordineutente seguito con cambiofase annunciato. SondaComm defaultOFF,56B soloON,7fasi elapsed1/16, recordappend-onlyF083–F086 edecoder rigoroso: stessoimmagine il costo incrementaleON è+0,02534puntiCore0/−0,02065Core1; il salto comuneversoRX/Tunnel è riportato separatamente, non attribuito alfunzionale.

Comm: helperprivatoFirmwareProofneedsround limita dalchiamante la manutenzione incrementale agli statiWAIT/HASH. I corpi preesistenti di round/query/encode/save/init restano byte-identici. Non usare ilhelper come criterio d’accettazione: queryfresh deve ancora validare slot/trial/metadati correnti, hash/readback/budget/protezioni invariati. [Prova e regressione dopoREADY/cambioboot](../../tools/COMM_BOARD_2026-12-19.md). ON52,7140/37,9689→45,9287/36,1973%, static0/frameesistenti0/helper32B, senza modifica pubblica oSDK.

QuoteCAN: peers_mask privata nelpadding,800BQuotaState/24BQuotaPeer immutati. Solo inventorycompletamentevuoto salta scansione31 ehal_time_us. Con recordpresenti la scansione originale continua, anche con quote scadute: uncertainty/riserva restano finché identity/lifetime noninvalidano ilrecord. Record ebit mutano nello stessolock. [Prova](../../tools/CAN_QUOTA_EMPTY_BOARD_2026-12-19.md): ON45,9287/36,1973→44,1286/36,0092%, frame/static0delta; normale/sanitizzato/concorrente con cleanup→repopulation→expiryprudente passati. Nessun periodo oservizio ridotto.

Driveridle event-driven e lockbatch delregistroremoto **scartati**, sorgenti ripristinati: [driver](../../tools/CAN_DRIVER_IDLE_REJECTED_2026-12-19.md), [Core1](../../tools/CORE1_REMOTE_SCAN_REJECTED_2026-12-19.md). Ilprimo non migliora; ilsecondo aumenta giriRuntime533→731/s ma ancheCPU. Non riproporli come ottimizzazioni qualificate, non introdurre ritardi per mascherarne i risultati. La campagnaCore1 deve separare lavoro attivo per giro, attesa effettiva e carico/throughput. Controllo defaultOFF dell’insieme in rapporto finale; reteattiva/worstcase/CPU<5%/tuttefunzioni restano aperti.

Esito delconsolidamento ordinario: OFF2716e7ea/source6270ebd, CPUaggregata44,7419→41,9677%, memoria statica invariata e13gruppi normali/13sanitizzati+6concorrenti passati. Comm equote trattenuti per questo banco; nessuna qualifica integrale. [Rapporto finale](../../tools/CPU_PASS_BOARD_2026-12-19.md).


## Nuova misura delle fasi Runtime —19dicembre2026

PianoAUTO_CORE1_PHASE_PROFILE, source2c16443. Nuovo flagRUNTIME_PROFILE defaultOFF/richiedeCPU eRX_COMPARE;12fasi elapsed1/16, attesa richiesta e risvegli su completamento, recordappend-onlyF087–F08C/sourceDeviceRegistry9.80B temporanei soloON,0B aggiuntiviOFF, frameesistenti invariati/helper48B max; nessun task/coda o modifica del clock240. [Costo stessoimmagine](../../tools/CORE1_PHASE_BOARD_2026-12-19.md): +0,0844/+0,1982punti, gate/livelli ripristinati e0altriINFORegistry soppressi. Costo per funzione resta tempo trascorso conIRQ/preemption, non CPU esclusiva; confrontare anche attesa e giri/s indipendentiF081.

Maschere8+8remote d6c0bc4 scartate: registro248→126µs/giro, ma giri501→713/s eCore1+1,1095punti. Nessuna nuova selezione funzionale; remote.c originale ripristinato. [Rapporto](../../tools/CORE1_REMOTE_EMPTY_REJECTED_2026-12-19.md). RipristinoOTAsonda non confermato per timeoutUSB, recupero fisico richiesto: non usare l’esito di trasferimento come attestazione dell’immagineattiva. [Task160MHz/clock adattivo](../../tools/FUTURE_CLOCK_TASKS_2026-12-19.md) rinviati dall’utente fino a fase successiva. Nessun ticket originale chiuso.

## DEC-CORE1-IDLE-HINT-CACHE-R2 — approvata e verificata a banco vuoto

R1 con predicati ripetuti è scartata: nessun beneficio nel prodotto ordinario. R2, esplicitamente approvata, è mantenuta dopo 156 gruppi SIM per profilo normale/sanitizzato, 38 scenari nativi per profilo e prove fisiche. [Contratto](RUNTIME_IDLE_WAIT.md), [rapporto e limiti](../../tools/CORE1_IDLE_HINT_BOARD_2026-12-20.md).

Entry usa fino a 2 ms soltanto con un suggerimento privato di inattività, invalidato da ogni ricezione o errore e riarmato dopo tutti i predicati. Tutti i moduli eseguono il giro originale. Nuovi ingressi concorrenti devono pubblicare il lavoro e notificare; non introdurre scadenze silenziose. Safety, priorità, stack, buffer e SDK invariati. Un byte nell’oggetto; totale RAM statica del prodotto invariato nel layout provato. SafetyState usa una sottoscrizione aggiuntiva nel pool preallocato, riutilizzando il subscriber delle impostazioni delle righe.

Sorgente prodotto db0e287, immagine ordinaria ebd7a15b: 35,6452% aggregato contro 41,8710% del riferimento fresco. Percentuali separate dei core non misurate con sonde OFF. Due vecchie prove di pausa Safety sono state adeguate alla revisione a 10 Hz: verificano misura oltre 150 ms, sensore raggiungibile, watchdog effettivo di Safety e cattura arrestata senza dati; i casi di sensore mancante/lento mantengono PWR_READING_FAILED. Fallimenti storici e diagnosi conservati, nessuna protezione modificata. Nessun criterio originale chiuso; applicativi, rete e collaudi elettrici restano aperti.


## Checkpoint Performance — 20 dicembre2026

L’utente chiede di fermare nuove ottimizzazioni e consolidare per i collaudi prima del freezev1. Copie remote vuote evitate mantenendo gli stessi lock; sei snapshot locali BoardMode inizializzati senza modificare stati/contratti. Performance-O2 solo progetto dà beneficio fisico; SDK protettoDebugOg invariato. Si prepara la candidata con tutte le sondeOFF. Default, qualifica integrale e tag attendono i gate fisici della nuova immagine. [Risultati, limiti e manutenzione](../../tools/CPU_CONSOLIDATION_2026-12-20.md).


**Pausa richiesta successiva20dicembre:** nessuna immagineOFF nuova caricata; resta PerformanceON. Suite normaleO2 completa, ASan/UBSan interrotta, native complete e quattroSDK ancora da fare. [Ripresa esatta](../../tools/RESUME_2026-12-20.md).


## DEC-VM-TIMED-WAKE-20261220 — approvata, R1 non promossa

Il20dicembre2026 l’utente conferma «ok prova!» al [piano concreto](PROPOSED_VM_TIMED_WAKE_2026-12-20.md).
Revisione esplicita D11: timer scaduti prima degli altri pronti, ordine circolare
in ciascun gruppo; massimo un turno per contesto/giro. Interprete Runtime-only
può cedere tra istruzioni complete alla scadenza WAIT_TIME di un altro contesto
non ancora servito. Legacy1000 istruzioni, attese topic/operazioni, comandi,
protezioni, clock/core/risorse invariati. R1 fisica:1/100oltre±1000µs,max1005µs,
calcolo utile−45,71% rispetto al riferimentoOFF fresco. Non promossa: codice
e immagine ordinari ripristinati; patch/prove conservate. Limite1ms invariato
su conferma successiva dell’utente. R2 richiede conferma del piano specifico.


## DEC-VM-TIMED-WAKE-R2-20261220 — approvata, non promossa

L’utente conferma «ok procedi» al [secondo piano](PROPOSED_VM_TIMED_WAKE_R2_2026-12-20.md).
Stessi contratti R1, controllo immediato poi ogni8istruzioni lontano dalla
scadenza, ogni istruzione negli ultimi256µs. Limite±1000µs e protezioni invariati;
budget0static/heap/task/code,+64B/frame,+8KiBtesto rispetto alla baseline,
non sommati aR1. R1 resta respinta e conservata. R2:100/100entro1ms,max954µs,
poi9/600oltre,max1308µs nello stesso programma. Calcolo utile−19,38%; non
promossa, codice ordinario ripristinato. Prima di ulteriori revisioni localizzare
il ritardo residuo; prova bytecode separata indica prevalentemente attesa prima
del primo time_now, senza attribuzione esclusiva a manutenzione/lock/dispatch.


## DEC-VM-WAKE-LATENCY-DIAG-20261220 — diagnosi approvata e conclusa

L’utente conferma «ok procedi» al [piano mirato](PROPOSED_VM_WAKE_LATENCY_DIAGNOSTIC_2026-12-20.md).
Solo variante bancoR2, nuovo flagVM_TIMING esclusivo/defaultOFF, callback
Runtime-owned PT0 e quattro record/s; fino96Bstatic,+96B/frame e8KiBtesto
rispetto25d53 comprendendoR2. Non approva cambi a scheduling/SDK/priorità,
IRQ o tolleranza. Verifica perturbazione stessa immagine/boot gateOFF/ON,
poi ripristino25d53 e livelli log. Conclusa:−1,8391% lavoro utile e+0,6452punti
CPUaggregata,59intervalli validi,56deadline già passate prima della coda.
Coda6–39µs,manutenzione precedente175–717µs; nessuna attribuzione esclusiva
alla funzione successiva/precedente. Variante rimossa dal prodotto; patch e
file nelle prove,decoder eIDlogF094–F097 conservati.25d53 ripristinata e
confermata,boot190; VM07 e gli altri collaudi restano aperti.


## DEC-VM-REGISTRY-EMPTY-TIMING-20261220 — esperimento approvato

L’utente conferma «ok procedi» al [piano](PROPOSED_VM_REGISTRY_EMPTY_TIMING_2026-12-20.md).
Due inventari8bit privati sotto registry.lock; si salta soltanto il ciclo della
tabella completamente vuota, tutti gli altri giri e servizi invariati. Nuovo
criterio temporale/lavoro utile, non riqualifica il vecchio fallimentoCPU.
Budget+8Bstatica/+32Bframe perregistro, combinato conR2+sonda solo di banco:
max96Bstatica/+96Bframe/8KiBtesto rispetto25d53. Promozione e1ms non attestati;
ripristino25d53 obbligatorio se non migliora o regredisce. Preflight terminato:
9gruppi normali+9sanitizzati,2nuovi casi riattivazione,SDK/IRAM/config passati;
statica+8B/complessivi96B,frame registro0delta.1c00c8f3 costruita, non caricata:
USBHello e verifica read-only falliti, porta chiusa, attesa ricollegamento.
Codice candidato archiviato, logica ordinaria ripristinata; piano già approvato.


### Esito registro vuoto —20dicembre2026

Dopo il recuperoUSB,1c00banco migliora600eventi18→5outlier,max1571→1153µs,
+7,44%lavoro utile;VM07originale ancora1/100oltre,max1116µs. Verifica
prodottoOFF del piano: soltanto maschere sulla logica ordinaria,5ffff431,
+2,84%lavoro utile,idle29,81%aggregato(simile30,06%);VM0714/100oltre,max1431µs.
8gruppi ordinari e5nativi perprofilo normale/sanitizzato passati;static+8B,
testo+272B,frame non aumentati. Prove promettenti ma nessuna soluzione1ms,
nessuna promozioneR2,tolleranza o tag. Patch/test archiviati,logica operativa
ripristinata. [Prove](../../tools/evidence/2026-12-20-vm-registry-results/README.md).
La [proposta di misura successiva](PROPOSED_VM_POST_SCHEDULER_PROFILE_2026-12-20.md)
usa profilatori esistenti con budget maggiore,ancora da approvare.


## DEC-VM-POST-SCHEDULER-PROFILE-20261220 — misura approvata

Il20dicembre l’utente conferma «si procedi» al piano di sola misura e alla
pubblicazione dei dati diagnostici. CPU/RX/RUNTIME esistenti, VM ordinaria e
registro sperimentale; nessuna modifica funzionale o tolleranza. Budget
temporaneo2KiB statici/512B frame/32KiB testo. Prima delflash verificati
+384B statici,+6700B testo,config SDK invariata. Frame aggiuntivi massimi176B;
le funzioni RX rinominate mantengono960B come la precedente can_receive_round,
con wrapper separato entro512B: non sono960B aggiuntivi. Confronto60sOFF/60sON
e ripristino25d53 previsti. OTA confermata; confronto non completo: errore lettore Mac corretto, poi
USB non risponde. Porte chiuse, recupero fisico richiesto; diagnostica ancora
installata e ripristino25d53 ancora da fare. Nessuna graduatoria attestata.


### Esito finale della misura post-scheduler —21dicembre2026

USB recuperata; misura completata stesso boot204,60sOFF+60sON. Righe118µs,
registrodopo77µs,programma71µs,misure70µs,I/O31µs,generatore18µs medi
per giro campionato. Nessuna attribuzione esclusivaCPU o certezza causale
sugli outlier. Costo incrementale sonda−0,6718% lavoro utile; errori
per-taskCPU restano invalidi. WatermarkRuntime13112B,pausa separata0,1685s.
Riferimento25d53 confermato,boot205,60s e funzionali passati; sorgenti operativi
invariati. Nessuna tolleranza cambiata:1ms e collaudi restano aperti.
[Rapporto](../../tools/evidence/2026-12-21-post-scheduler-results/README.md).


## Gestore scadenze — obiettivo richiesto, varianteR1 da confermare

Il21dicembre l’utente chiede di realizzare e provare il gestore unico timer/
scadenze. La revisioneC1 mostra che una separazione immediata VM/manutenzione
introdurrebbe accessi concorrenti non coperti dagli attuali contratti.
PropostaR1: GPTimerCore1, flagISR e punti sicuri con precedenza limitata alle
scadenze, mantenendo Runtime unico proprietario; budget e limiti nel
[piano concreto](PROPOSED_DEADLINE_TIMER_PRIORITY_R1_2026-12-21.md).
Questa variante è diversa dalla separazione dei task discussa: da confermare
prima dell’implementazione. Nessun codice operativo o firmware modificato.


## R1 scadenze — approvata, implementata e provata

Conferma utente «ok proedi e proviamolo», prove1µs/100µs/1ms; conservati32
contesti effettivi, non16. GPTimer/core1+punti sicuri, nessun task/coda nuovi.
Sorgenti con opzione sperimentale defaultOFF. R1B migliora le mediane ma
non raggiunge precisioneµs; costo calcolo−21,77%,outlier1000→2283µs.
VM07breve100/100entro±1ms,max750µs;600 e qualifica generale restano aperti.
Sotto nuovo obiettivo utente, consolidare il millisecondo e lasciareµs come
evoluzione separata, preservando unità/API. Non promuovereR1 né allargare
tolleranze implicitamente.312Bdati,316BcodiceIRAM,248Bheapnetto;13256Bwatermark
Runtime nel carico provato.25d53 ripristinata/confermata boot210,60s+funzionali
passati,USB chiusa. [Architettura](DEADLINE_SCHEDULING.md),
[prove](../../tools/evidence/2026-12-21-deadline-r1/README.md).


## R1 — specializzazione locale e outlier,21dicembre

Nel seguito già autorizzato diR1, specializzati i cicliVM con politica costante
usando turn_loop.inc invariato, senza nuovi stati/API/guardie/limiti. Banco:
37050,70iter/s,+9,13%controR1B,−14,63%contro25d53. Candidato051ef91fboot216,
312Bdati invariati,8284Btesto totale aggiuntivo incl316BIRAM,heap248B.
9gruppi normaliON+9ASan/UBSanON passati. R1sempre defaultOFF/non qualificata.
Scadenza assoluta nota:4/1000riprese oltre1ms,max+1411µs; ultima lettura prima
del syscall in anticipo, ma resta un tratto non osservato. Causa non attribuita.
25d53 ripristinata/confermata boot217,60s+funzionali,sessione28/USB chiuse.
[Prove](../../tools/evidence/2026-12-21-deadline-vm-specialized/README.md).
Nuova propostaDEC-DEADLINE-OUTLIER-TRACE-20261221: nuovi contratti diagnostici
HAL/Runtime, massimo160Bnuovi entro512Btotali; **da confermare e non implementata**.
[Piano](PROPOSED_DEADLINE_OUTLIER_TRACE_2026-12-21.md). Nessuna nuova tolleranza,
priorità/task o promozione main/tag autorizzata; criteri originali aperti.


## Scadenze concorrenti — approvazioni21dicembre e stato reale

DEC-DEADLINE-OUTLIER-TRACE fase1/2 approvata ed eseguita: localizzati intervalli
attorno ai lock, senza attribuzione esclusiva a contesa. Healthstopatomic
approvata/provata ma non risolve,nessuna adozione. Rowadmissionsnapshot
approvata/provata:publisher a ogni unlockRuntime/Comm,query soloScheduler,
nessun bypassD85. Singolo1ms e600VM07 passano,tre attese concorrenti no.
[Rapporto](../../tools/evidence/2026-12-21-row-admission/README.md).
DEC-DEADLINE-BURST-BUDGET esplicitamente approvata:7crediti per passaggio,
stessi448istruzioni prioritarie,64prima e16/8solo se necessario;Stop/lifecycle
anche senza crediti,32contesti,nessun nuovo task/coda. Implementata/defaultOFF,
solo preflightb1d98b39passato. Primo controllo stackper-frame incompleto,
catena+80B oltre64;invalidato e helperinlineporta catena+16B. Nessun limite
allargato. Prima immagine22fa34fc NON inviata:HelloUSBfallisceprima diBegin.
Nuovo candidato NON caricato,nessuna misuraCPU/heap/stackMCU trasferibile.
Ultima confermatadff642ddboot224;USBnoninterrogabile,sessione29chiusa,25d53NON
ripristinata a fine sessione. Attendere ricollegamento5s richiesto,poi riprendere
piano già approvato. [Preflight](../../tools/evidence/2026-12-21-deadline-burst-preflight/README.md).
Nessun default/main/tag/criterio originale modificato o garanzia generale1ms.


### 24 dicembre 2026 — precedenza Wi-Fi, esperimento non adottato

[DEC-WIFI-SYSTEM-PRECEDENCE](EXPERIMENT_WIFI_SYSTEM_PRECEDENCE_2026-12-24.md)
prova una sola mappa di creazione del task SDK `wifi`, priorità 23→4 sullo stesso
core, senza cambiare stack o contratto dell’API. Il calcolo SDK di circa69ms
ritardava timer/Power/Safety. Diagnostica e variante sono defaultOFF; SDK5.5.4
richiesto. R2 a2 non ha risolto il caso digitale lungo, quindi il sorgente torna
a4 e l’artefattoR1 resta quello della qualifica in corso. Tutti gli altri task,
protezioni, capacità e formati rimangono invariati. Nessun segreto o funzione
crittografica sostituito. Le osservazioni non sono una nuova garanzia WCET.

[Rapporto e risultati](../../tools/WIFI_SYSTEM_PRECEDENCE_2026-12-24.md): screening
radio/ADC, TCP, timer con entrambeREADY, ADC2 e memoria/stack passati nei casi
precisati; ora combinata in corso, GATT nuovo profilo da completare e digitale
150k/due radio fallito. Non attivare come profilo release o dichiarareV1 chiusa
dai soli screening. ConservarePAIR_URGENT durante questa campagna: rimuoverlo
sarebbe una seconda variabile. Nessun aggiornamentoSDK senza riesame della mappa.


## 27 dicembre — residuo Meter, ripristino bloccato

La traccia nativa localizza tutti gli otto picchi maggiori nel giro Meter senza acquisizioni attive. Nessuna correzione funzionale adottata: USB persa prima del ripristino normale. Sonda archiviata e rimossa dal sorgente, ma ancora ultima immagine confermata sulla scheda. Dettagli, limiti e procedura obbligatoria in [TIMER_RESIDUAL_PHASE_2026-12-27](../../tools/TIMER_RESIDUAL_PHASE_2026-12-27.md). Target tutti sotto10µs aperto.


## 27 dicembre — cause accertate e due interventi misurati

[Registro chiaro di cause, TODO, piani e limiti](TIMER_CAUSES_AND_PLAN_2026-12-27.md): recorder inattivo ottimizzato, poi nuovo checkpoint fra turno VM e servizio dispositivi. Due60s finali77.407attese/media7,096632µs/max55/1.326oltre10;CPUaggregata89,648%,lavoro utile38.447,64/s. RAMstatica+0B,IRAMselezionata8.007B invariata,defaultOFF. R3 confermataSDK eguard10sPASS,boot723/crash0/Standby/vuoto/16FREE/radioOFF.75casiUBSan e8casi fisicidebugPASS;Entryprofilocompatto9/10confallimentomemoria minima preesistente riprodottoOFF,profilooriginale10/10:nonqualifica totale. Targettutti<10aperto;residui55da localizzare prima dialtra correzione. Nessun nuovo obiettivo della checklist fissa e nessun tag/main/release.


## Ciclo atomico residuiR4–R6 — ancora aperto

[Cause,pianoedati](TIMER_CAUSES_AND_PLAN_2026-12-27.md):letturasonda via log finale senzaJTAG,R5WakeBitsnonadottata(picco1440),R6DebugEmpty positiva e verificata. R6normal5c8,due60smedia7,062453/max53/1.145oltre10su78.827,CPUaggregata89,972%,work39.121,09/s. RAMstatica+0,IRAM8.007B invariata,defaultOFF. Regressioni3gruppiUBSan eThreadeddebug+9casi fisiciPASS,guardfresco/SDKconfermati boot732/crash0. Targettutti<10ancoraaperto:nuovalocalizzazione prima dialtra correzione,nonchiuderesessioneperrisultatoparziale. Ricevuteguardcopiate17/22NONvalide conservatecomeerrore;nuoviguardfreschi. Nonqualifica totale e nessun nuovo criterio della checklist20.


### Checkpoint R8, ciclo atomico ancora aperto

R8 c4e18959, preset timer-row-empty-prefix-candidate:82.248attese/due60s,
media7,021447µs/max38/897oltre10/zeroanticipi/crash,CPUaggregata89,009%,
work41.401,07/s. RAMstatica+0,stackcatena+48Bentro64,IRAM8155/8192B,SDKinvariato.
3gruppiUBSan+2threaded+nuovocasocompletamentilocali+8casifisicidebugPASS.
Guard49frescoPASS,boot735/crash0/Standby/vuoto/16FREE/radioOFF/INFO.
Piano/cause/limiti inTIMER_CAUSES_AND_PLAN_2026-12-27.md ed evidenze row-empty-r8.
Solo checkpoint,nonchiusuratarget<10;continuare diagnosi mirata sulresiduo.
Nessunmain/tag/release;ritorno5c8R6. Owner156attivo,dopocomando49,prossimo50.


### Checkpoint R9, continuare sul residuo

R9BIN5f91fa98,preset timer-bus-empty-wake-candidate:82.019misure/due60s,
media7,000866/max36/737oltre10/zeroanticipi/crash. CPU/work nelcombined-summary
bus-empty-r9;static+0,IRAM8155,framepublishinvariato.3gruppiUBSan+threadedbus+
composizioneWakeBitsONhost+watchcapturefisicoPASS. Guard55frescoPASS,boot736/
crash0/Standby/vuoto/16FREE/radioOFF/INFO. Targettutti<10ancoraaperto,prossima
sonda tick appaiata senza spostare i simboli normali. Owner156attivo,prossimo56.
Nessunmain/tag/release. RitornoR8c4e esatto. PresetbaseOFFespliciti impediscono
flag residui nella cache;nuovabuild riproducestessaimmagine5f91.


### 27 dicembre 2026 — R13, contabilità del turno e completamento prova

Nel solo profilo sperimentale `timer-round-accounting-candidate`, helper privato
IRAM per la contabilità ordinaria e helperFlash per il raro completamento della
prova iniziale. Nessun confine di comando/checkpoint spostato,32contesti eD10,
servizi,errori,prova5s,persistenza/rollback e controlliSafety invariati. Disposizione
codice documentata prima del confronto e autorizzata nella delega temporale;
non è una nuova architettura di scheduling. [Cause e risultati](TIMER_CAUSES_AND_PLAN_2026-12-27.md).
Due minuti83.184campioni,media6,995925/max30µs:target entrambi<10 aperto.
IRAM8027/8192B,DRAMstatica+0,stack allocati invariati,SDKprotezioni identiche;
regressioniUBSan Scheduler/ProgramManager e8debug fisiciPASS. Baseline/main/tag
non modificati. Le sondeR10/R12 e la tabellaDRAMR11 non fanno parte del candidato.

### 27 dicembre 2026 — esperimenti successivi non adottati e ripresa USB

R15 uscita da consegna vuota eR16 prioritàRuntime2 sono confronti negativi,
entrambi rimossi/scartati. Non sono nuovi contratti del firmware corrente.
SondeR14/R14b rimosse;R17 solamente preparata per identificare la vera selezione
RTOS,non caricata. Il codice operativo restaR13d7141f4,senza modifiche a task,
servizi,capacità o soglie rispetto a quel checkpoint. Il solo cambiamento
conservato in questo giro riguarda la collocazione privata della contabilità e
del completamento della prova iniziale,già descritto e regredito sopra.

Attenzione allo stato fisico: ritornoOTA R13 completato come trasferimento ma
non confermatoSDK/Hello;USB non risponde eowner156 termina a comando100.
Non attestare l'immagine avviata senza recupero e nuova conferma. Stato/istruzioni
in [ripresa corrente](../../tools/RESUME_FLASH_TIMING_2026-12-26.md).
Target media e massimo<10µs ancora aperto: normaleR13 media6,995925/max30.


## FLOW-REC-01 — identità del binding Runtime e readback dopo Hello

Piano eef6dda7 e HAL R1 confermati esplicitamente dall’utente nella sessione corrente.
Query additiva66/67, protocollo1, capability Info14 e bootID15. Runtime pubblica
il binding effettivo distinto dal setting dello slot persistente e dallo staging;
Comm copia metadati bounded, senza VM/Flash nella query. SHA completo SBBP
attestato al LoadEnd/boot, cache per-slot, generazione volatile e nonce.
Identità d’avvio non segreta startup-only in HALsystem; radio RNG, chiavi ed
eFuse invariati. Nessun task/coda o formato persistente nuovo. +128B statici,
handler288B di frame, helper Runtime massimo48B nel profilo ESP32-S3 misurato.
[Contratto finale](../protocol/FLOW_PROGRAM_IDENTITY_V1.md) e
[prove/limiti](../../tools/FLOW_REC_01_IMPLEMENTATION_CHECKPOINT.md).
Le letture non autorizzano deploy/Start né ripresa automatica. Perimetro Flow
riconnessione, non modifica dei requisiti temporali o garanzia su cluster remoto.
