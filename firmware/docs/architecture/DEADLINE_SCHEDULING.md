# Scadenze e attese — stato del21dicembre2026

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


Aggiornamento21dicembre: revisioneR2 worker4KiB approvata e provata; avvio e
margine stack verificati, falso watchdog del nuovo controllo atomico corretto
senza cambiare500ms. Confronto core1/core0 e32contesti fisici completati,ma
restano superamenti concorrenti oltre+1ms. Nessuna adozione o precisione≤100µs
attestata. [Prove](../../tools/evidence/2026-12-21-runtime-r2-worker4k/README.md).
Riferimento25d53 esatto/SDKboot270,60s+funzionali,USBchiusa. [Nuova sonda syscall](PROPOSED_R2_SYSCALL_CONTEXT_TRACE_2026-12-21.md)
da approvare prima del codice. Le annotazioni precedenti sotto sono cronologia.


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


Priorità utente: consolidare il comportamento al millisecondo perV1, conservando la possibilità di precisione maggiore in futuro. Non è approvata una nuova tolleranza: i criteri originali restano invariati. [ProveR1](../../tools/evidence/2026-12-21-deadline-r1/README.md).

## Stato operativo

Ultima immagine confermatadff642dd,boot224,ultima puliziaStop/Delete/16righe isolate.
USBpoi non risponde:stato attuale non interrogabile,25d53 NON ripristinata a fine
sessione. NuovoBurst approvato/b1d98b39 pronto ma NON caricato.
[Ripresa corrente](../../tools/RESUME_2026-12-20.md). R1/health/row/trace/Burst
sono tutti defaultOFF,cacheSDK possono conservarliON: non confondere banco e
prodotto. Nessun main/tag/default modificato.

## Invarianti da mantenere

- hal_time_us e wake_us rimangono inµs/64bit; wait_until mantiene confronto low32bit e wrapD86. Non quantizzare o arrotondare richieste a1ms, non eliminare wait_us: obiettivo temporale e unità dell’API sono distinti.
- Timer/coda trasportano avvisi, non autorizzazioni ad anticipare. Runtime ricontrolla la scadenza e conserva proprietà esclusiva dellaVM, dei servizi, delle syscall e del lifecycle.
- InR1 un soloGPTimer one-shot core1, tabella autorevole32contesti, flagISR persistente e notifica alla codaRuntime esistente. Scadenze già passate gestite inRuntime; nessun programma/callback generico nell’ISR.
- Precedenza solo ai punti sicuri: un servizio/syscall in corso termina. Massimo7checkpoint/passaggio e64istruzioni per turno prioritario, normaleD10=1000 invariato. GuardieStop/debug/configurazione/isolamento eD85 prima dell’esecuzione; scadenze vecchie non riavviano programmi ritirati.
- Safety/I2C/core0/protezioni restano proprietari dei loro percorsi. Nessun busywait, task/coda nuovi o modifica dei timerSafety/System inR1. La sceltaInitIPC registra il timer sul core1 senza creare un nuovo contesto.

## Cosa è dimostrato e cosa manca

Prova breveVM07:100/100eventi100ms con calcolo entro±1ms,max750µs. Non basta per promettere1ms sempre. Un delay richiesto1000µs ha raggiunto2283µs sotto carico: ritardo aggiuntivo1283µs. Le misure racchiudono il syscall fra due lettureVM e includono costo del percorso; non sono latenza puraISR né tempi di un pin.

La varianteB costa−21,77% di calcolo utile nel programma scelto.312Bdata/BSS,316BcodiceIRAM aggiuntivo (compreso nel testo7312B), delta nettoheap248B osservato; ISRcore1 e stack verificati nei rapporti. Tenere distinti dati, codiceIRAM, heap e margini del carico realmente provato. Nessuna garanziaµs o qualifica di periferiche implicita.

## Evoluzione

[Backlog di consolidamento](../backlog/TIMING_CONSOLIDATION.md): individuare gli outlier e il costo del percorso prima di adottareR1. Un’eventuale separazioneVM/manutenzione in task o una nuova politica di attesa richiedono un piano sui nuovi contratti: non spostare servizi o eseguireVM dall’ISR per aggirareC1. Per impulsi/bitstream precisi usare e qualificare le periferiche dedicate; il ritardo software non certifica un driverLED.

## Aggiornamento: specializzazione locale e scadenza nota

La stessa politica compilata costante nei due cicliVM recupera9,13% di calcolo
utile suR1B, senza nuovi stati/contratti né modifica dei budget1000/64 o delle
guardie; resta−14,63%contro25d53. Non è miglioramento uniforme delle latenze.
Scadenza assoluta relativa nota:4/1000riprese oltre1ms,max+1411µs; lettura
precedente anticipata ma prima di alcune istruzioni del syscall. Nessun
anticipo osservato; causa non attribuita. [Prove](../../tools/evidence/2026-12-21-deadline-vm-specialized/README.md).
R1 e specializzazione restano sperimentaliOFF. [Sonda successiva](PROPOSED_DEADLINE_OUTLIER_TRACE_2026-12-21.md)
richiede conferma prima di implementare i nuovi contratti diagnostici.


## Checkpoint successivo: più attese ancora aperte

[Snapshotrighe](../../tools/evidence/2026-12-21-row-admission/README.md):singolo
1ms1000+1000passati,max981/859µs;VM07originale600passati,max968µs. Ma trewait_ms
1/10/100+calcolo falliscono,max1652/1574/1025µs. Nel casoC correlatoReady+426µs,
VM+1672µs:1246µs dopoReady. Nessuna garanzia generale1ms o precisioneGPIO.
[Contratti di ammissione/Burst](EXPERIMENTAL_ADMISSION_AND_BURST.md).
Burst approvato7crediti/448istruzioni massime,generic quantum64prima,16/8solo
se necessario; attualmente soltanto preflightsoftware/SDK,NON provaMCU.
