> **Follow-up100µs: APERTO, consolidamento completato.** [Ticket circoscritto](TIMER_100US_FOLLOWUP.md), [prove](../../tools/TIMER_100US_FOLLOWUP_2026-12-25.md).1bb4 confermato37,254µsmedio/max322;24Bstatici, getterepoch/hintProgramManager, esperimenti ulteriori scartati. Qualifica20/20 storica separata e CANinpausa.

> **Stato corrente — qualifica USB/rete chiusa20/20:** candidato `06263594…` consolidato, Bluetoothdati e ora continua superati; ultimo boot 533, nessunprogramma,16righeisolate,radioOFF. Preset `v1-candidate` allineata ai flag realmente provati. [Rapporto finale](../../tools/SINGLE_BOARD_FIXED_QUALIFICATION_2026-12-25.md). I NEXT sottostanti sono cronologia e non riaprono il perimetro fisso. Nessun tagV1 o qualifica elettrica/cluster implicita.

> **Aggiornamento DEC-VM-BUS-RETRY:** piano approvato, quattro varianti e confronti fisici da60s completati,15controlli fisici bus e6gruppi host passati. Nessuna variante adottata: R4 media44,258µs contro41,397µs del riferimento; due finestre da un minuto senza extra>1ms non eliminano la possibilità di picchi rari. Sonda R3: IRQ puntuale,1164µs fino aREADY, task Runtime/faseRegistry; causa esclusiva ancora da attribuire. Codice ripristinato e patch conservata. Scheda R19/boot529/crash0,16righe isolate,nessun programma,radioOFF,USBchiusa. [Rapporto e ripresa](../../tools/VM_BUS_RETRY_2026-12-25.md).

> **25 dicembre, diagnosi aggiuntiva:** [prove](../../tools/TIMER_OUTLIER_DIAG_2026-12-25.md) e [proposta non implementata](../architecture/PROPOSED_VM_BUS_RETRY_2026-12-25.md). Attesa bus osservata mentre System/Core0 controllaqualità; algoritmi compatibili senza beneficio, scartati. Il timer normale resta non universalmente qualificato sui picchi.

> Aggiornamento RAM/CPU del 22 dicembre: [checkpoint corrente](RAM_CPU_CONSOLIDATION_2026-12-22.md). Prevale sui checkpoint storici sotto: timer/VM07/32/ADC superati, finale7adc installato; CPU sotto carico e qualifica v1 restano aperte.

# Consolidamento temporale — priorità21dicembre2026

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


## Checkpoint 22 dicembre — confronto fisico della separazione parziale

**Ripristino verificato:** esatto e10 installato e confermato SDK,boot362,
salute10s superata,Idle/16righe isolate/INFO/archivio invariato.
La connessione USB esclusiva session78 (exec89153) rimane aperta soltanto per
keepalive/controlli di lettura;nessun esperimento in corso. Ultima azione20
completata,prossimo comando21. Non aprire un secondo client né toccare la
ESP32camera diClaude. Stato locale:work/runtime-usb-preflight-session78-2026-12-22/
session-78-state.json. Sorgenti e prove nuovi noncommittati;HEAD6e5ceab.
Non toccarelib/generated/.dsdl-inputs preesistente.

Il confronto richiesto è concluso sul primo gruppo di servizi: Registry nel
worker esistente su Core 1/priorità 1, VM su Core 1/priorità 2 con handoff
notificabile. Non sono ancora separati IO/Meter/Generator/Rows/Debug/PM.

| Variante | Media extra sul delay da 1 ms | Scelta |
|---|---:|---|
| Riferimento e10, 2×60 s / 53150 campioni | 173,220 µs | Conservato |
| Registry completo nel worker Core 0, 60 s | 203,343 µs | Non selezionata |
| Worker Core 0 + hint di domanda, 60 s | 205,909 µs | Non selezionata |
| Registry preemptibile Core 1 + VM prioritaria, 60 s / 29028 campioni | 199,002 µs | Non selezionata |

[Ultimo confronto](../../tools/evidence/2026-12-22-r2-core1-service-preempt/README.md),
[worker Core 0](../../tools/evidence/2026-12-22-r2-registry-worker/README.md),
[hint](../../tools/evidence/2026-12-22-r2-registry-demand/README.md).
Nessun anticipo; l'ultima variante ha 1 campione oltre+1000µs,max+1277µs.
Calcolo progredito,Stop/Delete/isolamento/livelli/boot/archive integri. Nessuna
promozione o qualifica completa; non sono misure di CPU libera per core.

Diagnosi v3 su immagine separata con osservatore: su3415campioni laVM vede
l'IRQ dopo16,795µs medi,ma raggiunge il checkpoint105,728µs più tardi.
**17µs non è un minimo fisico**. Non attribuire tutto il ritardo al kernel
o a publish;non confrontare direttamente i237,841µs della diagnostica cone10.
[Diagnosi e popolazioni distinte](../../tools/evidence/2026-12-22-r2-ready-breakdown/README.md).

Prossimo lavoro: accorciare il percorso poll→checkpoint e definire l'ownership
degli altri servizi prima di separarli;misurare publish se si interviene lì.
Mantenere prove rapide e criterio della media;non ridurre funzioni per passare.
CacheSDK locale attualmente conCORE1_SERVICE_PREEMPT=ON: disattivarlo esplicitamente
per altri profili. Tutti i nuovi flag sono defaultOFF. Il riferimento da
caricare è l'esatto artefatto e10,non una ricompilazione del sorgente sporco.


## Rettifica profili host

Lo script precedenteQ8testavaQ16/A+B:19regressioni realmenteQ8 rieseguite e passate,
6native precedenti restanoQ16/A+B. Misura fisicaQ8 corretta e invariata;nessuna
adozione. [Dettagli e ricevute](../../tools/evidence/2026-12-22-r2-first-resume-q8/README.md).


## Diagnosi timer senza compute — boot355

Stesso e10,stesso codice del protothread temporizzato e raccolta60s;solo flag
autostart del compute spento nel package (oltre alCRC).32200attese,mediaextra
219,620µs,max1576,13oltre+1000,zeroanticipi/giàscadute. Il compute non è mai stato
eseguito,verificato da statoDONE/locali0. Boot/archivio invariati,Stop/Delete,
INFO e16righe isolate ripristinati. [Prova portabile](../../tools/evidence/2026-12-22-r2-timer-only-diagnostic/README.md).

Questo carico più leggero NON sostituisce il confronto concorrente da173,220µs,
non promuove una variante né attesta maggioreCPUlibera. Il confronto orienta
verso il percorso di risveglio,ma non attribuisce causalmente la differenza di
46,4µs al solo cambio di contesto:anche l’ordine dei giri cambia senza compute.
Separare prossimamente scadenza hardware→task in esecuzione e task→prima
istruzione utente. Restano aperti anche servizi e contesa;non dichiarare che
l’intero ritardo è già localizzato nel risveglio. Nessun nuovo profilo selezionato.

## Decisioni22dicembre — eliminazione lavoro inattivo e Q8

La richiesta esplicita dell’utente privilegia **media e distribuzione dei ritardi**,
con picchi riportati separatamente. Non sostituisce i criteri originali dei ticket.
Piani prima del codice e funzionalità/capacità/permessi/protezioni conservati.

| Profilo,stessoasset sostenuto60s | Campioni | Media extraµs | Max extraµs | Oltre+1000µs |
|---|---:|---:|---:|---:|
| e10,riferimento,due raccolte | 53150 | 173,220 | 942 | 0 |
| ServiziA:remoto/watch/debug/I/O inattivi | 28012 | 200,778 | 864 | 0 |
| ServiziA+B:anche registryvuoto | 31449 | 197,133 | 1243 | 1 |
| e10con first-resumeQ8 anzichéQ16 | 26743 | 173,733 | 1315 | 2 |

Zeroanticipi in tutte. **Nessuna nuova variante selezionata**:A/B/Q8 non offrono
una media inferiore;più giri non significano meno latenza oCPUlibera. Non sommare
riduzioni teoriche.19gruppi ASan/UBSan per profilo,6nativi;controlliOFF/Q16 e
negativi privati mirati. A/B defaultOFF,Q16 defaultconservato. Watch fisicoA+B
Add→pause→Remove→reuse eassenza ripausa verificati;il primo script chiedeva
snapshot da running ed è stato corretto dopo il rifiuto previsto0x0906,con prova
fallita conservata. Nessuna funzione disabilitata per il banco vuoto.

Q8upload completato,Hello postOTA fallito;dopo powercycle utente lettohashELF
esattoQ8alboot353,normalereset354 e10s salute prima delconfronto. La ricevutaOTA
originaria resta fallita,non trasformata in successo. Ripristino ordinario esatto
e10SDKconfermato,boot355 e10s salute/righeisolate;archivio22/boot311 invariato.
CacheSDK locale contiene ancoraQ8:usare solo immaginefrozen di ripristino,non
flashare la cache come riferimento. Nessunmain/tag/release/CI/criterio chiuso.

La separazione completa esecutore/servizi e il trasferimento delle elaborazioni
acquisizioni sulCore0 **restano da implementare**,con piano di ownership,
barriere diStop/Unload e completamenti generazionali;il workerR2 prepara ancora
soltanto telemetria. Prossimo dato diagnostico:stesso bytecode timed su e10,
solo autostartcompute spento;è carico piùleggero,non criterio per promuovere
una variante. Non sostituisce il confronto concorrente precedente.


## Direzione concordata — separare esecutore e servizi

L'utente approva la modifica architetturale ma chiede prima l'elenco dei servizi
che condividono il turno. [Audit del codice](../architecture/RUNTIME_SERVICE_AUDIT_2026-12-22.md): righe stabili senza
riletture ADC/I2C continue; restano scansioni, mutex, registry chiamato due volte,
32 lock remoti a vuoto e8watchpoint controllati sotto lock per giro,227postiI/O.
Contatori strutturali, non attribuzione cronometrata dei170µs. Valutare media e
distribuzione prima, picchi separati; non classificare solo dal limite2ms.
Nuova architettura non implementata; prima definire ownership/code/risorse,
conservando tutte le funzioni. Nessuna nuova riduzione automatica delle frequenze.

Ultimo riferimento ripristinato e10/SDKboot349,10s salute e altra prova sostenuta:
26584attese,media+173,198µs,max+942µs,zeroanticipi/oltre+1ms. Con la prima prova:
53150attese,zerooltre+1ms. Recoveryempty eTimerCore0 esclusi senza media migliore
misurata (179,31/173,78µs); AtomicRecheck solo piano,non implementato. SDKcache
riconfigurata aconfige10e flagscartatiOFF,NON ricostruita:nonflashare il binario
rimasto nella cache. Sessione75successivamente persa conErrno6,portachiusa;
nessun recupero/caricamento/Start eseguito durante questa spiegazione.
Questi dati non garantiscono worstcase né chiudono i criteri originali.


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
servono nuovi tempi MCU.[Piano consolidamento](../architecture/CONSOLIDATE_R2_TIMING_WITHOUT_OBSERVERS_2026-12-22.md).

Fonte e default restano sperimentaliOFF; nessuna adozione prodotto/main/tag o
criteriooriginale chiuso. Riferimento25d53 ultimo restore ordinarioSDKboot317;
NON ripristinato dopo questi esperimenti. Board attuale da verificare al termine
OTA,unaBsoloUSB;seriale1C:29:04:C2:15:24/UID30962499065124. Camera diClaude esclusa.
Sessione71 mantieneUSB. PrecedenteErrno6 recuperato readonly,boot325/archivio22
invariati;nessun reset o replay nel recupero. Nessuna richiesta fisica pendente.
I checkpoint sotto sono cronologia,non stato hardware corrente.


## Checkpoint22dicembre — safepoints provati e scartati; ripristino in corso

Sonda row-owner8310 caricata/SDKconfermata boot302,18s completati. Lock massimo
27µs inwait344,non ilworst335:994µs,609in altroVM,462di syscall annidate.
Precedente lock1001µs non riprodotto;proprietario non attribuito. Probe528ms può
aver disturbato heartbeat500ms;archivegeneration20/boot302/SYS_WATCHDOG Runtime.
[Prove sonda](../../tools/evidence/2026-12-21-r2-row-lock/README.md).

Nuovo esperimentoDEC-R2-DEADLINE-SAFEPOINTS autorizzato dalla delega,defaultOFF.
60s/versione sulla scheda:singolo max758→689µs,ma concorrente1ms1→8/1000oltre+1ms,
max1018→4597µs;compute−4,86%. **Scartato**,nessuna adozione o precisione nuova.
4gruppi ASan/UBSanON+2OFF,SDKON/OFF e auditbudget passati;0Bstatici,+20Btesto,
zeroIRAM. VM07/32contesti non eseguiti sulla variante già esclusa.
[Confronto completo](../../tools/evidence/2026-12-22-r2-safepoints/README.md).

Primo ripristino25d53:FirmwareEnd timeout,**non attestato**;identità letta ancora
candidato412213/ELFbb9e,halt solo7,35ms. Archivio nuovo generation21/boot309,
SYS_WATCHDOG/PART_RUNTIME,isolamento non confermato nel record. Non riscrivere il
fallimento come restore riuscito. Secondo ripristino esatto25d53 in corso nella
sessione66 (cartella locale v1-r2-safepoints-final-reference2-2026-12-22):verificare
esito/confermaSDK,identità,60s+funzionali prima di dichiarare la scheda ripristinata.

USB:ricevuti COM_INVALID_MESSAGE conIDvalidi dopo perdita della sessioneFlow,
quindi trasporto attivo in quel fallimento. Nuovo server su errore prova una sola
Hello/status di lettura a porta aperta,mai replay di mutazioni o Start automatico.
Drain corretto dei byte pronti;non prova di soluzione universale. Riaperture60..65
conROM USB_UART_CHIP_RESET:anche l'apertura/chiusura seriale può riavviare il micro.
AltroUSBseriale=camera diClaude,esplicitamente escluso dall'utente. Selezionare
solo303a:1001/seriale1C:29:04:C2:15:24 e verificareHelloUID30962499065124.

Nessun main/tag,CI nuova o criterio originale chiuso. Delega timing ancora valida;
prossime modifiche con piano scritto prima del codice e misure sulla scheda.
Le annotazioni precedenti sotto sono cronologia,non stato hardware corrente.


## Ultimo checkpoint22dicembre — ritorno temporaneo USB, recupero fallito

Dopo il primo salvataggio a8092ab è ricomparsa /dev/cu.usbmodem101. Sessione56
respinta dal limite di accesso del processo prima dell'apertura; sessione57 con
accesso autorizzato:HelloUID B30962499065124,boot296,Idle/nessun programma attivo,
16righe isolate e senza errore,USB stabile10s. Nessun upload né Start VM.
Non letta l'appdescriptor:identità binaria corrente non nuovamente attestata.

Preflight richiesto dall'utente prima di OTA:aperto handle di controllo sul solo
ESP303a:1001/seriale1C:29:04:C2:15:24,senza claim/detach. Chiusa pulitamente la
sessione57,eseguito **un solo reset USB mirato** sull'handle già aperto.
libusb_reset_device ritorna **−7,TIMEOUT**;porta scomparsa,nessun recupero dimostrato.
Handle chiuso,nessun reset globale né modifica del firmware/eFuse/NVS.
**Nessun nuovo caricamento consentito nel banco attuale**,utente assente e
recupero autonomo non affidabile. Non ripetere reset ciechi. Dato completo in
[usb-preflight-2026-12-22.json](../../tools/evidence/2026-12-21-r2-row-lock/usb-preflight-2026-12-22.json).

L'ultima verifica esatta del binario resta25d53/SDKboot292 nella sessione53;
la successiva lettura di stato èboot296,prima del tentativo USB. Nessun upload
intermedio da questa sessione. Le precedenti annotazioni «nessun reset eseguito»
descrivono i tentativi21dicembre,non questa nuova prova22dicembre.


## Checkpoint22dicembre — diagnostica lock pronta, nessun nuovo upload

Delega timing esplicita valida, registrata in AGENTS.md; non richiedere nuove
approvazioni architetturali nel perimetro delegato. Nuovo vincolo dell'utente
assente: verificare recupero automatico USB prima di caricare altro.
DEC-R2-ROW-LOCK-OWNER-TRACE implementata/defaultOFF;6 gruppi ASan/UBSan,3 nativi,
3 OFF e SDK ON/OFF completati.252B oggetti/BSS netta+248B/testo+1844B/zeroIRAM.
[Contratto, artefatti, prove e ripresa](../../tools/evidence/2026-12-21-r2-row-lock/README.md).
**Nessuna prova fisica della nuova sonda e nessuna nuova riduzione del ritardo.**

Il Mac non enumera la scheda neppure dopo il ricollegamento dell'utente; nessuna
porta USB il22dicembre. Sessioni54/55 senza upload; nessun resetUSB eseguito.
Ultima immagine verificata25d53 esatto/SDKboot292,sessione53; identità corrente
non rileggibile. Non rischiare OTA mentre manca il recupero autonomo. Alla ripresa
prima porta/UID/identità/Idle e recupero USB, poi sonda18s e correzione basata sui
risultati. Nessun nuovo main/tag, adozione o criterio originale chiuso.
Cache SDK ora R2/Q16/critical-window ON e row-lock OFF, non baseline prodotto.
Le annotazioni precedenti sotto sono cronologia e possono riportare vecchie
richieste di approvazione superate dalla delega esplicita.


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

Nuova [diagnosi del proprietario del lock](../architecture/PROPOSED_R2_ROW_LOCK_OWNER_TRACE_2026-12-21.md),
contratti concorrenti/budget256B definiti,**da approvare prima del codice**.
Non attribuire1001µs allaCPU oI2C:detentore e istante di rilascio non identificati.
Nessuna migrazione,skip di manutenzione o variazione dei controlli implementata.

TIMING-R2-DIAG-03:sonda implementata e provata,attribuzione publish assente nel
worst,contributo1001µs acquisizioneRowManager correlato. Nessun criterio originale
chiuso. TIMING-R2-DIAG-04:proprietario/rilascio/ripresa rm.lock,nuovi contratti,
compatibilità/limiti256B e criteri nel piano,da approvare. Nessuna modifica di
funzioni,frequenze,capacità o protezioni per far passare il timing.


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
invariato;sessione52completata,USBchiusa. [ProblemaUSB](USB_POST_OTA_RECOVERY.md),
causa non attribuita. Nessun main/tag,criteriooriginale o nuova CI chiusi.

Nuova [diagnosi del costo publish](../architecture/PROPOSED_R2_PUBLISH_COST_TRACE_2026-12-21.md),
contratti/task ownership/budget192B definiti,**da approvare prima del codice**.
Non riaprire l'approvazione della continuazione già completata. CacheSDKshared
Q16sperimentale,non produzione; usare artefatti/hash espliciti.
Le annotazioni precedenti sotto sono cronologia,non stato hardware attuale.

TIMING-R2-CONT-01:implementato/provato,NON risolutivo; nessun criterio originale chiuso.
TIMING-R2-DIAG-03:nuova proposta per costo publish,da approvare;correlazione alla
stessa finestra,proprietario Runtime,clip/epoch/saturazione e test cross-thread.
CompatibilitànessunaISA/Flow,limiti192Bstatici/4KiBtesto/stack+32B/zeroIRAMentroR2.
FW-USB-RECOVERY-01:nuovo difetto registrato,non implementato;nessun conteggio
originale modificato.49righe fisiche/PRG-01 e collaudi esterni rimangono aperti.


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


## Ultimo checkpoint21dicembre — TIMING-R2-DIAG-02 completato nel proprio perimetro

Finestra critica approvata e misurata:929µs,di cui526 nel frammento di altro PT;
396µs syscall annidate,maxpublish289µs. Non CPUesclusiva. Nessun criterio originale
chiuso. [Prove e limiti](../../tools/evidence/2026-12-21-r2-critical-window/README.md).

TIMING-R2-Q8: confronto già autorizzatoR2 eseguito; relativo0/1250oltre+1ms,
ma VM07originale432/600fuori±1ms,max2479µs. Q16control600/600,max684µs.
**Q8 escluso.** [Evidenza](../../tools/evidence/2026-12-21-r2-quantum8/README.md).

Nuovo **TIMING-R2-CONT-01**: conservare precedenza della continuazione dello stesso
turno logico al confine dei frammenti. [Piano e contratti](../architecture/PROPOSED_R2_DEADLINE_CONTINUATION_2026-12-21.md).
Compatibilità:nessuna ISA/Flow/slot/clock o timeout cambiato; D10=1000 eD85 invariati.
Limite:8Bstatici,frame+32B,testo8KiB,zeroheap/task/IRAMentroR2. Fairness,32contesti,
Wait/Yield/Pause/Stop/Swap/debug e nessun tagobsoleto; test ripresa e evento osservabile
entrambi necessari. **Da approvare prima del codice**,non coperto dalle sonde.

Riferimento25d53/SDKboot278,60s+funzionali passati,Idle/16righeisolate,USBchiusa.
Le annotazioni precedenti sotto sono cronologia.


Checkpoint21dicembre: TIMING-R2-DIAG-01 approvato/implementato e provato,
contratto della sonda verificato,attribuzione causale inconclusiva. Nessun
criterio temporale chiuso. [Prove](../../tools/evidence/2026-12-21-r2-syscall-context/README.md).
Nuovo TIMING-R2-DIAG-02: [finestra critica](../architecture/PROPOSED_R2_CRITICAL_WINDOW_TRACE_2026-12-21.md),
contratti/budget/compatibilità/accettazione definiti;da approvare prima del codice.


Aggiornamento21dicembre — revisione worker4KiB approvata e misurata: avvio e
margine stack risolti per il carico telemetria, falso watchdogR2 corretto.
Confronto core1/core0 non risolve tutti gli outlier e non chiudeVM-07/v1.
[Prove](../../tools/evidence/2026-12-21-runtime-r2-worker4k/README.md).
Prossimo ticketTIMING-R2-DIAG-01: [attribuzione syscall](../architecture/PROPOSED_R2_SYSCALL_CONTEXT_TRACE_2026-12-21.md),
contratto/budget/compatibilità/accettazione definiti; **da approvare prima del codice**.
Nessuna modifica di priorità,capacità o frequenze per aggirare il ritardo.


**R2 approvata21dicembre:** risposta «Si approva procedi.».
[Primo incremento](../architecture/RUNTIME_R2_IMPLEMENTATION.md) implementato/defaultOFF:
risveglio diretto,frammenti con budget logico/debug,worker con supervisione,
preparazione telemetria su copie e guardia modalità. Migrazione periferiche
NON completata. Gate host/SDK in corso,nessuna nuova precisione MCU attestata;
sessione35 sul riferimento prima dell’OTA. Non richiedere nuovamente questo piano.


**Progetto aggiornato21dicembre:** l’obiettivo non è un limite fisso del10%:
l’utente chiede di ridurre le attese strutturali, considerando anche10µs su1ms,
e consente lavoro di sistema sulcore0 se migliora le misure. Nessuna precisione
attestata. [Proposta completaR2](../architecture/PROPOSED_RUNTIME_EXECUTOR_WORKER_R2_2026-12-21.md):
esecutorecore1/workerdi servizio,proprietà unicaVM,risveglio diretto,frammenti,
cancellazioni,supervisione,budget e confronto dei core. Nuovo piano da confermare
prima del codice; nessun task spostato o nuovo test hardware effettuato.
Riferimento25d53/boot237 eUSBchiusa sono l’ultimo stato verificato.


**Obiettivo aggiuntivo21dicembre:** l’utente chiede di puntare al10% su1ms,
cioè **100µs**,senza anticipi:durataobiettivo1000–1100µs. Non ottenuto né
garantito. Il ritardo tipico attuale221–277µs richiede lavorare anche sul
percorso ordinario,oltre aglioutlier. [Bersaglio e percorso di progetto](../architecture/DEADLINE_100US_DESIGN_TARGET.md).
Sono ammesse modifiche architetturali da proporre,non una riscrittura generica:
sonda di ammissione e pianoR2 da confermare esplicitamente prima del codice.
Stato hardware invariato:riferimento25d53 confermato boot237,USBchiusa.


**Ultimo stato21dicembre — prove concluse:** Burst16 è migliore di64/8
nel concorrente, ma resta fallito (3/1000,1/200,0/50oltre+1ms). Singolo1ms e
VM07originale600 passano;nessuna garanzia generale1ms. Diagnosi:1196µs fraReady
eVM in un caso,causa interna ancora da distinguere. **Riferimento25d53 esatto
ripristinato/confermato boot237**,60s+funzionali passati,INFO/16righeisolate,
USBchiusa. [Prove](../../tools/evidence/2026-12-21-deadline-burst/README.md),
[ripresa corrente](../../tools/RESUME_2026-12-20.md).
Nuova [sonda di ammissione](../architecture/PROPOSED_DEADLINE_ADMISSION_TRACE_2026-12-21.md)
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


Richiesta utente: tenere aperta l’evoluzione futura e concentrarsi ora sul millisecondo. Non cambiare tolleranze o256criteri originali; nessun ticket chiuso da questa pagina. [Architettura corrente](../architecture/DEADLINE_SCHEDULING.md), [pianoR1](../architecture/PROPOSED_DEADLINE_TIMER_PRIORITY_R1_2026-12-21.md), [prove](../../tools/evidence/2026-12-21-deadline-r1/README.md).

| ID | Lavoro | Esito necessario |
|---|---|---|
| TIM-01 | Attribuire gli outlier di scadenza/ripresa, distinguendo tempo effettivo delwait e costo del syscall/misura | Spiegare/rimuovere il caso1000→2283µs senza anticipi, tolleranze allargate o campioni scartati |
| TIM-02 | Misurare e ridurre costoR1, soprattutto ricalcoli/guardie e percorsoVM temporizzato | Confronto stesso carico/flag; perdita di calcolo−21,77% esplicita, non accettata tacitamente; preservare guardie e capacità |
| TIM-03 | Qualificare contratto1ms nel perimetro di carico dichiarato | VM07originale100→600, delay1ms/10ms/100ms, più scadenze eStop/Pause/Swap, stabilità e regressioni di consolidamento; documentare limiti durante flash/servizi concorrenti, non presumere garanzie |
| TIM-04 | Precisione submillisecondo/microsecondo futura | Piano separato dopo misure; conservare adesso clock/APIµs e il confineHAL, nessun rifacimento dell’ISA |
| TIM-05 | Qualifica dei segnali temporizzati inhardware | Stimoli/misure esterne e driver delle periferiche; nessuna promessa di precisione di un pin dal solo delayVM |

Stato: R1 implementato solo come esperimento defaultOFF, riferimento25d53 ripristinato. Primo screening1ms superato nel casoVM07breve, controesempio presente in altra prova: **non esiste ancora una garanzia generale1ms**. Nessuna approvazione qui a separare task, cambiare priorità/sicurezza, introdurre busywait o abilitareR1 inmain/tag. Nuovi impatti architetturali seguonoAGENTS.md e un piano concreto.


## Aggiornamento21dicembre — TIM-01/TIM-02 ancora aperti

Specializzazione localeVM:37050,70iter/s,+9,13%controR1B; perdita rispetto
riferimento ridotta da21,77%a14,63%. Non adozione automatica oCPU per-core.
Nuovo caso wait_ms1 fino2517µs; scadenza assoluta relativa nota4/1000riprese
oltre1ms,max+1411µs. Ultima lettura prima del syscall in anticipo, ma il breve
tratto d’ingresso resta non osservato: causa ancora da individuare.
[Prove](../../tools/evidence/2026-12-21-deadline-vm-specialized/README.md).
TIM-01: [sonda proposta](../architecture/PROPOSED_DEADLINE_OUTLIER_TRACE_2026-12-21.md)
NON approvata/implementata. Riferimento25d53 confermato boot217,60s+funzionali,
USB chiusa. Nessuno dei256criteri o106ticket originali modificato/chiuso.


## Aggiornamento21dicembre — singolo passa,concorrenza aperta

TIM-01:snapshotrighe migliora il caso singolo,ma tre attese1/10/100ms+calcolo
restano fallite. La sonda localizza1246µs fraReady eVM,non un guastoIRQ.
TIM-02:+2,85%lavoroutileOFF su dff642dd controe8294575 nello stesso programma;
nonCPU percore,non sommare programmi diversi o accettare tacitamente costoR1.
TIM-03:VM07originale600/600entro±1ms,max968µs,ma **nessuna chiusura generale**
con multiscadenza fallita (29/1000,26/200,1/50oltre1ms).
[Prove](../../tools/evidence/2026-12-21-row-admission/README.md).
Burst7crediti già approvato,corretto b1d98b39 pronto/NONcaricato,USBdarecuperare;
16/8solo se64non migliora.25d53NONripristinata a fine sessione,porta chiusa.
[Ripresa](../../tools/RESUME_2026-12-20.md),[preflight](../../tools/evidence/2026-12-21-deadline-burst-preflight/README.md).
Tutti defaultOFF,nessuna adozione/main/tag o modifica ai256criteri/106ticket.

## Nuovi passi mirati dopo RegistryB —22dicembre2026

- RegistryBisolato: beneficioCPU16profilato −15,76punti, malatenza16B63,07µs e32B47,64µs peggioridelriferimento32=38,98µs; rispettivamente2e5oltre+1ms. NONselezionato, criteriooriginariofallito; nonpromuovere perlasolaCPU.
- Prossimo candidato proposto: fastpathdebug soltanto se nessunwatch/comando/notifica/sessione da gestire. Audit invalidazione avvio/debug/epoch/wake; nessun controllo attivo soppresso. Nonimplementato.
- Secondadiagnosi proposta daClaude: attesevariabili800..1199µs come serie separata; niente sostituzione deltest1ms o aggiustamento a posteriori. Non eseguita.
- FlowF75/FLOW-TIME-01: osservabilità qualitàtimer registrata; telemetria/versioning/budget da concordare. [Contratto richiesto](FLOW_TIMER_QUALITY.md).
