> **Checkpoint timer28dicembre:** [Wi-Fi, cause misurate e confronti](../../tools/TIMER_WIFI_AND_OUTLIERS_2026-12-28.md). R13, due controlli sulla nuova rete: circa 7 µs medi, massimi 32/40 µs (avvio incluso); target sotto 10 µs aperto. R43/R44/R46 non adottate.

> **Timer1ms: abbinamento dei contatori.** Correzione locale con0B RAM/IRAM aggiunti: due minuti fisici,70276attese,extra27,526µs medio,max283µs,2,235%oltre100µs. Nessuna soglia/frequenza/capacità cambiata; criterio tutte≤100µs ancora aperto. [Diagnosi e confronti](../../tools/TIMER_CLOCK_CAUSE_2026-12-25.md).

> **Ultimo confronto publish:** cinque varianti fisiche da60s scartate, nessuna nuova modifica di produzione. Riferimento1bb4 conservato; obiettivo extra100us ancora aperto. [Esiti e ripresa](../../tools/PUBLISH_CONTINUATION_TRIALS_2026-12-25.md).

> **Timer25dicembre — consolidato24B, nuovo obiettivo100µs ancoraaperto:** [prove e ripresa](../../tools/TIMER_100US_FOLLOWUP_2026-12-25.md), [contratti](NONBLOCKING_EPOCHS_AND_MANAGER_QUIET.md). Conferma35341attese,extra medio37,254µs,max322µs,1863oltre100; nessuna soglia allargata. La checklist20/20 storica resta distinta.

> **Qualifica corrente USB/rete: 20/20 PASS.** [Contratti VM/bus e Registry](VM_BUS_RETRY_AND_QUIET_REGISTRY.md); profilo `v1-candidate` allineato al binario qualificato. Il rapporto finale distingue nuove prove e riuso delle evidenze storiche. Nessun nuovo obiettivo automatico.

> **Checkpoint 25 dicembre:** [stato e ripresa](../../tools/RESUME_2026-12-25.md), [prove](../../tools/DIGITAL_CAPTURE_2026-12-25.md). Profilo `v1-candidate`, Wi-Fi priorità 3, PSRAM 80 MHz e hint Runtime righe. Prevale sui NEXT storici; leggere i criteri temporali e di riconnessione ancora aperti. Nessun tag/release e nessuna chiusura indistinta dei criteri originali.

> **Checkpoint digitale24dicembre:** [4b09 e provePSRAM](../../tools/DIGITAL_PSRAM_2026-12-24.md). Due radioREADY+TCP+3×15000campioni a10k/100k/1MHz60sPASS, minimi conservativi11443B interni/111652BPSRAM; nessun nuovo pool, slot8/8. Fallback262000/1MHz conradioOFF,ADC/digitale,timer eOTAuscitaPASS. Ultimo443/crash0/VMferma/16isolate/radioOFF, owner101chiuso21. FlagdefaultOFF e restantiqualifiche aperte; autorizzata la prosecuzione autonoma su singola scheda. Prevale sulle proposte/stati storici sotto.

> **Checkpoint 24 dicembre:** [cache Flow e RAM radio/ADC](../../tools/FLOW_REPLY_CACHE_RAM_2026-12-24.md). Recuperati 4992 B interni, cache in PSRAM verificata e 8/8 slot persistenti. Immagine 682e installata; TCP + BLE READY + tre catture ADC da 15000 campioni/60s PASS, minimi conservativi 9403 B interni/115144 B PSRAM. Timer medio extra 43,997 µs, massimo 342 µs; OTA in uscita PASS. Ultimo boot 437/crash0, radio OFF/VM ferma/16 righe isolate; owner95 chiuso13. Flag default OFF, screening e non qualifica v1. Prevale sui checkpoint storici sotto.

> **Checkpoint di pausa23dicembre:** [LED e RAM misurata](../../tools/LED_OTA_RAM_2026-12-23.md). Installato52eb/ultimo boot433, LED confermati senza lampi, radio+ADC15000×3 PASS, minimo ordinario conservativo5159B/PSRAM120116B. CacheFlow682e compila e39test nativi passano ma **non caricata/non adottata**: pausa utente prima dei test fisici. Owner93chiuso58, niente lavoro in background; nonmain/tag/release. Prevale sui NEXT storici.

> **Checkpoint corrente23dicembre:** [Service/radio e coppiaINA226](../../tools/RADIO_SERVICE_POWER_PAIR_2026-12-23.md). Candidata5a666,boot430/crash0: TCP+ADC1+due radio60s,ADC2oneshot/rifiutoDMA con cleanup completo,BLE+WiFi60s e timer60s passati. PairV/I mantiene3ms/freschezza150ms; defaultOFF. ASan/UBSan bloccati anche su mainvuoto, non qualificati. LED: nuovo piano da approvare; nessunmain/tag/release. Prevale sui checkpoint storici sotto.

> **Checkpoint finale23dicembre:** [radio/RAM](../../tools/RADIO_FLOW_FRAMES_2026-12-23.md), [ripresa](../../tools/RESUME_2026-12-23.md). Immagine0cbf/boot424, radioOFF. Frame PSRAM:9504B interni recuperati; due radio READY60s PASS, max heap93,7073%. Non ancora traffico/acquisizioni simultanei o qualifica completa. Corretto il vecchio95,66%: pool interno, non PSRAM.

> **Rettifica23dicembre2026:** `TOPIC_MEMORY_USED` è il massimo fra occupazione heap interno e PSRAM. Nel fallimento simultaneo95,65562% il log3331 riporta `arg1=0`: è **RAM interna**, non PSRAM. La precedente attribuzione e la stima13,43KiB PSRAM sotto sono errate e conservate come cronologia. Con pool interno239911B il deficit nominale per la sola soglia è circa1573B, senza margine di carico. Il recupero recorder resta valido, ma non risolve da solo questo limite. Nessuna qualifica radio simultanea da quei risultati.

> Checkpoint23dicembre aggiornato: [tabelle PSRAM e prove](../../tools/RAM_TABLES_PSRAM_2026-12-23.md). Firmwareae01/boot422, radioOFF. Recuperati15096B interni; entrambi avviano ma sogliaPSRAM95.66% impedisce qualifica simultanea. Timer34399attese,media40.15us,max351us. Prevale sulle cronologie precedenti.

> Checkpoint RAM/radio23dicembre: [recuperi e stato verificato](../../tools/RADIO_RAM_RECOVERY_2026-12-23.md). Firmwarea866 sperimentale, boot418/radioOFF; recuperi recorder/metadati/FIFO provati, simultaneo ancora insufficiente e picco timer da chiarire. Prevale sulle cronologie precedenti.

> Aggiornamento RAM/CPU del 22 dicembre: [checkpoint corrente](../backlog/RAM_CPU_CONSOLIDATION_2026-12-22.md). Prevale sui checkpoint storici sotto: timer/VM07/32/ADC superati, finale7adc installato; CPU sotto carico e qualifica v1 restano aperte.

# Architettura corrente del firmware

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


**Obiettivo aggiuntivo21dicembre:** l’utente chiede di puntare al10% su1ms,
cioè **100µs**,senza anticipi:durataobiettivo1000–1100µs. Non ottenuto né
garantito. Il ritardo tipico attuale221–277µs richiede lavorare anche sul
percorso ordinario,oltre aglioutlier. [Bersaglio e percorso di progetto](DEADLINE_100US_DESIGN_TARGET.md).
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


**Ultimo stato21dicembre:** [ripresa corrente](../../tools/RESUME_2026-12-20.md)
prevale sui checkpoint sotto. Snapshotrighe passa singolo1ms eVM07originale600,
ma tre attese concorrenti restano fallite. [Prove](../../tools/evidence/2026-12-21-row-admission/README.md).
[Burst approvato](PROPOSED_DEADLINE_BURST_BUDGET_2026-12-21.md),candidato corretto
b1d98b39 pronto ma NON caricato;USBda recuperare. Ultima immagine confermatadff642dd,
boot224;25d53 NON ripristinata a fine sessione. Porta chiusa.
[Contratti sperimentali](EXPERIMENTAL_ADMISSION_AND_BURST.md),
[preflight](../../tools/evidence/2026-12-21-deadline-burst-preflight/README.md).
Tutti flag defaultOFF,nessun main/tag o garanzia generale1ms.

**Stato corrente21dicembre2026:** misura post-scheduler conclusa e riferimento
25d53 ripristinato/confermato,boot205; nessuna modifica funzionale adottata
dall’esperimento,1ms ancora aperto. [Risultati](../../tools/evidence/2026-12-21-post-scheduler-results/README.md)
e [ripresa corrente](../../tools/RESUME_2026-12-20.md) prevalgono sui checkpoint storici sotto.
**Pausa20dicembre:** consolidamento interrotto dall’utente prima del nuovo caricamentoOFF. PerformanceON resta sulla scheda; defaultSDK protetto conservato fino ai gate finali. [Consolidamento CPU](../../tools/CPU_CONSOLIDATION_2026-12-20.md).

**Aggiornamento corrente:** [attesa Runtime R2](RUNTIME_IDLE_WAIT.md) approvata e verificata nel banco senza applicativo, peer o carichi. [Ripresa](../../tools/RESUME_2026-12-20.md), [prove e limiti](../../tools/CORE1_IDLE_HINT_BOARD_2026-12-20.md). Prodotto senza diagnostica: 35,6452% aggregato. CPU sotto il 5% e collaudi fisici originali restano aperti. Le annotazioni precedenti sotto sono cronologia.


Mappa iniziale del 16 dicembre 2026 sul sorgente del commit
`2b0065767f33ed7ba0e3af33976c1c7b99b44a56`, integrata dalla revisione approvata
[matrice opzionale](OPTIONAL_MATRIX.md). Questa pagina è una mappa per la
manutenzione: non sostituisce le decisioni originali e non approva differenze
storiche. Prima di cambiare l'architettura valgono [AGENTS.md](../../AGENTS.md)
e la procedura di [CONTRIBUTING.md](../../CONTRIBUTING.md).

**Aggiornamento18dicembre:** [ripresa corrente](../../tools/RESUME_2026-12-18.md),[diagnosticaCPU misurata e respinta](../../tools/CPU_PROFILE_BOARD_2026-12-18.md). L’estensioneHAL della sonda è approvata solo per uso diagnostico;con flagOFF restituisce non supportato e non sostituisce le API operative. [R2](PROPOSED_CPU_DIAGNOSTIC_R2.md) ancora da approvare;nessuna modifica dei tempi o delle protezioni del prodotto.

## Fonti e precedenza

- [Indice portabile del manuale](REFERENCE_INDEX.md): snapshot dei capitoli
  0–12, con specifiche originali e decisioni D#; integrità in `reference-manifest.json`.
- [Principi](reference/00_indice/principi_e_decisioni.md),
  [struttura](reference/11_implementazione/struttura_progetto.md),
  [contesti](reference/11_implementazione/contesti_esecuzione.md),
  [interfacce](reference/11_implementazione/interfacce_blocchi.md),
  [stati](reference/11_implementazione/macchine_a_stati.md) e
  [definizione di fatto](reference/11_implementazione/verifica_e_fatto.md).
- [Registro corrente](IMPLEMENTATION_NOTES.md): ciò che il codice realizza,
  precisazioni rispetto al manuale e conflitti aperti. Il codice non prevale
  automaticamente su una specifica; una difformità richiede decisione.
- [Stato dei ticket](../backlog/STATUS.md) e
  [matrice delle prove](../../tools/acceptance_audit.json).

Una conferma esplicita a un piano architetturale può aggiornare i contratti
interessati. In assenza di quella conferma, preserva i contratti e segnala
l'incoerenza. La copia `reference/` è una baseline storica: non cambiarne testo
o hash per nascondere una differenza. Le evoluzioni approvate vanno registrate
come revisioni normative esplicite, con riferimento alla decisione dell'utente.

## Strati e punti di ingresso

```mermaid
flowchart TD
  D[definitions: contratti condivisi] --> G[generatori e lib/generated]
  A[app: avvio, VM, scheduler, programmi, debug, modalità] --> M[middleware: servizi portabili]
  M --> H[hal: contratti hardware]
  P[platform/esp32s3 e platform/sim] -. realizza .-> H
  P --> B[bsp/backbone: dati scheda]
  G -. tipi e tabelle .-> A
  G -. tipi e tabelle .-> M
```

Il diagramma mostra il modello principale; i limiti e le eccezioni presenti
nelle tabelle del manuale sono discussi nel registro, non autorizzano nuovi
collegamenti diretti. Sul target `platform/esp32s3/main_esp32s3.c` possiede
`app_main`; sul PC `platform/sim` avvia il modello. Entrambi compongono il
firmware attraverso `app/entry`. L'entry di banco e `usb_echo` sono varianti
diagnostiche esplicite; `app/main.c` vuoto non è un punto di ingresso.

| Cartella | Responsabilità da preservare |
|---|---|
| `definitions/` | Errori, decisioni D#, sistema, ISA, servizi, protobuf/DSDL condivisi con Flow |
| `app/` | 6 moduli: entry, interpreter, scheduler, program_manager, debug_control, mode_manager |
| `middleware/` | 18 moduli portabili; gestione bus, comunicazioni, righe, sicurezza, dispositivi, aggiornamento e supervisione |
| `hal/` | 12 famiglie di interfacce; dati di richiesta/completamento, senza SDK |
| `platform/esp32s3/` | Implementazione SDK, ISR e worker privati; diagnostica di banco |
| `platform/sim/` | Modello hardware, clock deterministico e backend nativo concorrente |
| `platform/radio_core/` | Meccanica byte-stream condivisa tra backend; nessun dispatcher applicativo nelle callback |
| `bsp/backbone/` | Tabelle pin/righe/dispositivi/limiti; nessuna logica applicativa |
| `lib/` | Tipi comuni, librerie portabili/vendorizzate, prodotti generati |
| `test/`, `tools/`, `cmake/` | Verifiche, generatori, client e build; non implementazioni alternative del firmware |

## Contesti e confini di fiducia

Le cinque funzioni di contesto sono in `app/entry/contexts.c`. Il termine «sei»
del manuale comprende anche gli interrupt; non indica un sesto task applicativo.

| Contesto | Priorità | Cadenza/risveglio | Proprietà |
|---|---:|---|---|
| Safety | 5 | manutenzione10ms, misure/soglie100ms; alert immediato (DEC-POWER-10HZ) | Misure di alimentazione, protezione, I2C interno |
| Runtime | 1 | turni e risvegli | VM/protothread, scheduler, I/O e dispositivi, operazioni sulle righe |
| Comm | 3 | dati, almeno 10 ms | Flow, caricamento/verifica, impostazioni, update e ammissione comandi |
| CAN | 3 | frame, almeno 1 ms | Ponte, scoperta e quote condivise |
| System | 3 | ciclo 10 ms | LED, salute, log e qualità bus |
| ISR | hardware | evento | Solo cattura/avviso e taglio immediato previsto dalla Safety |

Su ESP32-S3 gruppo sistema core 0, Runtime core 1; stack richiesti 8192B,
Runtime 16384B. I worker HAL/SDK sono aggiuntivi e richiedono un bilancio distinto
di heap/stack; non spostare logica di modulo nei worker. Le priorità native del
PC sono suggerimenti di scheduling, non garanzie real-time.

Comm ammette comandi e copia i dati necessari; Runtime ricontrolla sessione,
modalità e proprietà al confine del turno. Solo Safety opera sull'I2C interno.
Le funzioni «da ogni contesto» devono essere esplicitamente tali nel contratto;
non generalizzare questa proprietà ad altre API. I lock sono brevi, senza
attese o operazioni HAL lente. I protothread cedono, non bloccano.

## Invarianti dei percorsi principali

| Percorso | Invariante |
|---|---|
| Righe/potenza | Uscite inibite finché misura/configurazione/proprietà non sono valide; isolamento confermato prima di riavvio, swap, update e reset |
| VM/scheduler | Limite per turno, stack e risorse verificati; errore di un programma non priva Safety del suo contesto |
| I/O asincrono | Una richiesta ammessa possiede dati e token fino al terminale correlato o al rilascio realmente verificato; timeout non equivale a rilascio |
| Flow | Handshake, proprietario, epoca, deduplicazione e risposte correlate; scritture parziali mantenute, backpressure limitata |
| Programmi | Ricezione nello slot inattivo, verifica prima di READY, swap al confine Runtime, trial e rollback; slot valido preservato su errore |
| Modalità Safe | ExitSafeMode confermato porta in Attesa con programma fermo; solo Start successivo esegue codice |
| Firmware OTA | Partizioni/slot e guardia di avvio esistenti, immagine verificata e conferma esplicita; nessuna conferma implicita con trial=0 |
| Radio | OFF al boot, gestione fidata USB, sessioni e contatori autenticati prima di dispatch/keepalive; nessun fallback segreto in chiaro |
| ADC | Conversione HAL e guadagno di scheda distinti; guadagno applicato una sola volta e snapshot unico per una cattura |
| CAN | Owner/proxy/clock/topologia attraverso i percorsi esistenti; limiti di merge e quote simultanee non nascosti dai modelli |

Valori e ID vanno letti nelle `definitions/` e nei contratti dei moduli, senza
copiarli in una seconda tabella normativa. Il limite corrente dei pacchetti è
128KiB totali/64KiB codice; il test originale «rifiuta70KB» è un conflitto aperto,
non una deroga approvata. Non cambiare autonomamente nessuno dei due requisiti.

## Stato e questioni aperte

La variante senza matrice è ora prevista dalla revisione approvata
[DEC-MATRIX-20261216](OPTIONAL_MATRIX.md): soltanto U77/CH446 è opzionale;
gate e misura restano obbligatori. Flow riceve le capacità effettive della scheda.
Prove e problemi riscontrati sul banco sono nel [report aggiornato](../../tools/MATRIX_VARIANT.md).
Il [primo collaudo USB](../../tools/HARDWARE_USB_2026-12-16.md) resta storico.

Le prove complete sotto descrivono il checkpoint precedente; per i nuovi esiti
consultare il report della variante.

Suite finali: 146/146 SIM, 146/146 ASan/UBSan, 37/37 nativi per entrambi i
profili. Quattro build ESP 5.5.4 e controlli immagine/IRAM superati. Non sono
prove di esecuzione fisica, margini heap/stack, RF/ADC2 o tempi elettrici.

Nuovo OPEN-09: la creazione Runtime fallisce con stack richiesto 16384 byte e
blocco interno massimo 11860 byte. La [proposta di memoria RMT](PROPOSED_RMT_MEMORY.md)
è separata: la variante per-riga da 16 KiB è approvata esplicitamente il
16 dicembre 2026 ed è implementata:16384 byte recuperati, Runtime creato sulla scheda.
Resta OPEN-10, watchdog System; [prove e consegna diagnostica](../../tools/RMT_MEMORY_2026-12-16.md). Il pool condiviso da 24 KiB resta non approvato.

Da decidere/verificare: limite PRG-01; pin UART43/44 condivisi con SPI/console;
polarità VPORT_SEL; intervallo ADC3.1V/3.3V; chiarimento delle regole Application
→HAL rispetto alle tabelle; avvio/rollback e criteri comuni sul banco; CI remota.
Per qualsiasi cambiamento che risolva questi punti con impatto architetturale,
presenta prima il piano e attendi conferma. Nessuna riscrittura è autorizzata
da questa documentazione.

OPEN-10/11: [CPU240MHz](PROPOSED_CPU_CLOCK.md) e [conferma USB30ms](PROPOSED_USB_CONNECTION.md) approvate separatamente e implementate. Verifiche locali150/150 normali/sanitizzate,38/38 nativi in entrambi i profili, quattro build e CI150/38/1. Sulla scheda senza matrice:600s/un solo Hello, uscita Safe,60s senza Flow, USB10KiB e avvio dopo ciclo fisico superati. Firmware completo lasciato inIdle, nessun programma attivo. [Report, hash e limiti](../../tools/USB_LINK_2026-12-16.md). La prima campagna CPU e la consegna diagnostica sopra restano storiche. CPU0 ha circa0.69% idle nel campione; carico complessivo70–76%, quindi CTX-01/2 sotto5% e margini sotto carico simultaneo restano aperti. Il distacco USB su scheda mantenuta alimentata separatamente non è provato dal semplice ciclo USB/alimentazione. Nessuna ulteriore finestra, risorsa o protezione autorizzata da questi due piani.


## Revisione approvata: servizio di System sotto carico OTA

La diagnosi del watchdog OTA è documentata in [DEC-SYSTEM-FAIRNESS-20261216](PROPOSED_SYSTEM_FAIRNESS.md): propone esclusivamente System2→3 e worker hal_led2→3. **Approvata esplicitamente il16 dicembre2026**, con «ok! procedi con i lcambii priorità!». Candidato in verifica: System e hal_led passano a3; altre priorità, core e risorse invariati. Nessun esito funzionale dedotto dal consenso. La revisione è separata dai precedenti consensi CPU240/USB30ms.

## DEC-OTA-FINALIZE-20261216 — revisione approvata

Il16 dicembre2026 l’utente approva il [piano di finalizzazione OTA](PROPOSED_OTA_FINALIZATION.md) con «si procedi». Il candidato aggiunge un worker privato HAL pigro/persistente4096B/priorità3/core0, budget totale5KiB, e una sola richiesta copiata fino a96B. Cinque contesti applicativi invariati. Comm mantiene il protocollo; HAL persiste il record opaco e chiama la selezione SDK senza callback verso middleware. L’ammissione è il nuovo confine irrevocabile; scadenza locale30s e reset sicuro preservano proprietà e protezioni. La rete conserva il proprio budget15min. [Contratto operativo e manutenzione](../../tools/OTA_FINALIZATION.md). Implementazione in verifica, nessuna nuova attestazione fisica.

## Diagnosi rilettura flash — proposta non approvata

Il banco del17 dicembre2026 conferma HAL_TIMEOUT prima dell’ammissione del worker:1245184/1439648B riletti al guard30s. Il confronto senza debugger fallisce con lo stesso codice. Il worker approvato resta implementato ma non fisicamente qualificato. [Proposta separata DEC-FW-READBACK-MMAP-20261217](PROPOSED_FW_READBACK_MMAP.md), non applicata: attendere consenso prima di cambiare strategia di accesso/cache/MMU. [Esiti](../../tools/OTA_FINALIZATION_2026-12-17.md).

## DEC-FW-READBACK-MMAP-20261217 — approvata

Dopo la proposta pubblicata e la spiegazione, il17 dicembre2026 l’utente conferma «procedi». Approvata la sola [strategia di rilettura HAL map](PROPOSED_FW_READBACK_MMAP.md), con scratch256B,4096B/giro, vista locale al giro e limiti/protezioni conservati. La verifica del writer usa dati flash mappati nuovamente per ogni giro, senza puntatore persistente nel writer/master. Il backend conserva la propria mappatura per partizione secondo il contratto esistente; MMU e metadati insieme al worker devono rientrare nel budget5KiB. Implementazione candidata in verifica: nessuna nuova attestazione OTA fisica. Le note precedenti di proposta non approvata sono cronologia, superate solo da questo consenso.

## Misura del banco OTA del17 dicembre2026

Il percorso approvato di finalizzazione e rilettura è misurato nel [rapporto corrente](../../tools/FW_READBACK_MMAP_2026-12-17.md):4720B interni aggiuntivi conservativi su5120B, inclusi176B per handle/lista e metadati MMU, stack4096B con1424B liberi osservati dopo SDK. La mappa1536KiB virtuali usa24 pagine64KiB; puntatore locale fresco per giro, nessuna copia dell’immagine in RAM. Nessun nuovo contesto, API o variazione dei limiti approvati. La misura qualifica il percorso osservato; futuri carichi e immagini richiedono nuove verifiche. Le finalizzazioni sane intere senza debugger richiedono26.78–27.55s/30s nei casi provati; preservare il limite e registrare il margine. [Procedura di banco](../../tools/OTA_BOARD_GUIDE.md). OTA sana con riavvio confermato, rollback automatico e ripristino finale sono verificati nel perimetro del banco; non chiudono i criteri comuni.


## DEC-POWER-10HZ-20261219 — tempi approvati

Il19 dicembre2026 l'utente conferma esplicitamente «si» al [piano concreto](PROPOSED_POWER_10HZ.md): acquisizione V/I100ms, snapshot valido150ms, soglie su nuovi campioni con intervento al secondo sovraccarico consecutivo (circa100–200ms più jitter), manutenzione Safety10ms/attesa20ms. ISR/Alert hardware immediati e soglie elettriche invariate; heartbeat Safety50ms, watchdog, core, priorità e capacità invariati. La durata della coppia V/I resta limitata a3ms e la prima conversione attende1ms: non confondere queste scadenze con il periodo100ms. È una revisione esplicita di D1/PWR-01/SAF-01/CTX-01, non una prova dei vecchi criteri1ms/10ms. Nessuna migrazione di protocollo o storage. Implementazione candidata in qualificazione; nuova misura per-core e accettazione fisica delle protezioni sotto carico non ancora dimostrate. La R2 diagnostica del18 dicembre rimane distinta e non approvata.


### Eccezione approvata: misura dopo cambio VPORT

[DEC-POWER-10HZ-REFRESH-20261219](PROPOSED_POWER_10HZ_REFRESH.md) è confermata con «Approvo l’eccezione». Il cambio tensione richiede una coppia monouso tramite Safety e accetta solo una tensione la cui acquisizione è iniziata dopo il cambio. Verifica10ms e soglie95–105% invariate, spegnimento su errore,10Hz a regime. Due funzioni Power, nessun nuovo formato/task/coda/heap; massimo32B statici aggiuntivi da verificare. Candidato in qualificazione; le regressioni precedenti di ROW-04 sono conservate, non mascherate allargando le scadenze.


## DEC-CORE0-DISCOVERY-SCAN-20261219 — esperimento approvato

Il19 dicembre2026 l’utente conferma «Approvo l’esperimento» al [piano](PROPOSED_CORE0_DISCOVERY_SCAN_2026-12-19.md). Cambiamento limitato ai giri privati della discovery: maschere locali32bit degli slot remoti `used`, acquisite sotto il mutex esistente, e rivalidazione dello slot sotto il lock originale prima di agire. Allocazione/identità dei peer restano di proprietàCAN; non vengono conservati puntatori oltre il lock, né introdotti task, code, memoria persistente o nuoveAPI. Snapshot rinnovati fra le fasi; `used` include anche LOST/detached dove necessario, senza sopprimere la relativa manutenzione. Frequenze e capacità restano quelle esistenti, nessuna nuova derogaD# o revisione del protocollo.

Sorgente candidato9f2402e; staticdelta0 rispetto al riferimento, incrementi perframe entro32B (discovery+16B, summary+16B, helper32Bnuovo; cammino annidato fino+48B). Stack allocati invariati. [Prova fisica in corso](../../tools/CORE0_DISCOVERY_BOARD_2026-12-19.md): non è ancora una qualificazione di rete multi-scheda, un risultatoCPU o una chiusura del requisito originale. La diagnostica resta temporanea eOFF di default. Rinvio del recuperoUSB/CAN non significa problema risolto.


### Esito del primo esperimento Core0

[Misura fisica](../../tools/CORE0_DISCOVERY_BOARD_2026-12-19.md): Core0 82,06→65,42%, Core1 40,22→41,77%, staticdelta0B. Fonte9f2402e, conferma risorse e71casi unitari/2concorrenti sanitizzati; candidatoOFF164bb209 riletto esatto/SDK VALID e60s finali stabili. Beneficio su scheda singola, non qualifica multi-scheda, requisitoCPU<5% o intero firmware. Per successive iterazioni l’utente prescrive60s perversione, riferimento riusato e nessun doppio flash/rilettura a ogni tentativo; osservatore temporaneoON nella sessione eOFF alla fine. I tempi1ms del giroCAN restano invariati: non ogni blocco ha lavoro da rifare a quella cadenza. Nessun’altra variazione di tempi/servizi è approvata da questo risultato.


## DEC-CORE0-CLOCK-SCAN-20261219 — screening approvato

Approvazione esplicita «si» al piano della sola condizione locale. Fontef7a2bab: sotto il lock originale il loop125indirizzi è saltato soltanto quando known==verified sui16byte; per ogni differenza ricerca circolare invariata. Servizio1ms, protocolli, fencing/authority, timestamp, limiti e risorse preservati. RAMstatica0B nuova, stack+16B entro32B approvati. [Misura fisica60s](../../tools/CORE0_CLOCK_BOARD_2026-12-19.md): Core0 65,48→62,19%, Core1 41,83→38,07%;57casi normali e57sanitizzati passati. È un candidato di banco con diagnosticaON temporanea, non nuova qualifica completa o decisione sui periodi. ReadbackSDK finale e rete ancora aperti.


## DEC-CORE0-SIGNAL-EMPTY-20261219 — screening approvato

Approvazione esplicita «si». Source72c0e9b: solo il predicato di lavoro in signals.c, sotto il lock esistente dopo la revoca/mapping. Ritorno anticipato soltanto a coda vuota e senza drop; altrimenti percorso originale. Preservare questo ordine e il fallback per perdite differite,32slot, budget8, timestamp/epoch/priority e servizioCAN1ms. Nessuna nuova risorsa statica o variazione di stack. A traffico attivo si aggiunge un breve controllo protetto, da qualificare sotto carico. [Screening fisico60s](../../tools/CORE0_SIGNAL_BOARD_2026-12-19.md): Core0 62,19→58,84%, Core1 38,07→37,30%;73casi normali/73sanitizzati e un concorrente sanitizzato passati. Candidato diagnosticoON temporaneo, readback finale/rete/consolidamento ancora aperti.

### Estensione loader Safety del 28 dicembre 2026

[Contratto implementato](../protocol/LOADER_SAFETY.md),
[piano e dipendenze](LOADER_SAFETY_READBACK_PLAN.md),
[prove separate SIM/Backbone](../../tools/evidence/2026-12-28-loader-safety/README.md).
Query read-only e capability1 dopo Hello; lease per settore/Chunk, vecchio
attempt mai riabilitato dal riarmo; End verifica il consenso prima di READY.
Nessun cambiamento a Start, timer, soglie o immagine attiva. Le modifiche future
al loader devono conservare questo confine e il controllo prima della dedup.
