# R2 — worker4KiB avviato, confronto fisico concluso, timing aperto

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


Nuovo checkpoint: [sonda syscall](PROPOSED_R2_SYSCALL_CONTEXT_TRACE_2026-12-21.md)
approvata,implementata/defaultOFF e provata.4gruppi ASan/UBSan,2pthread,2OFF e
buildSDKON/OFF.2catture18s reali,1000recordvalidi ciascuna,causa non identificata;
nessuna modifica funzionale. [Prove](../../tools/evidence/2026-12-21-r2-syscall-context/README.md).
Riferimento25d53 esatto/SDKboot273,60s+funzionali/USBchiusa. Nuova finestra critica
solo proposta,da confermare; non implementarla usando l’approvazione della prima sonda.


Aggiornamento21dicembre: revisione4KiB approvata («si approvo+»). Primo avvio
riuscito; individuato e corretto il falso watchdog del nuovo controllo atomico
(ordine stamp→ora). UscitaSafe esplicitamente autorizzata, archivio conservato.
Corretto core1:60s stabili inSafe,60s timing,32contesti fisici e lifecycle riusciti.
Timing: singolo1000campioni max+560µs; concorrente2/1000,1/200,0/50oltre+1ms,
nessun anticipo. Nessuna precisione≤100µs o risoluzione completa attestata.
Worker3188B liberi dopo carico (richiesti≥2048B), Runtime13096B. Confronto core0:1/1000oltre+1ms(max+1271µs),mediana singolo206,5µs;
nessun vincitore uniforme. Riferimento25d53 esatto boot270,60s+funzionali e USBchiusa; [evidenze](../../tools/evidence/2026-12-21-runtime-r2-worker4k/README.md).
Resto del testo sotto descrive anche i fallimenti precedenti, non lo stato finale.


21 dicembre 2026. [Piano approvato](PROPOSED_RUNTIME_EXECUTOR_WORKER_R2_2026-12-21.md):
risposta esplicita «Si approva procedi.» Tutto rimane sperimentale e disattivato
di default. Nessun main/tag o criterio originale chiuso. Non confondere questo
primo incremento con la migrazione completa di tutti i servizi.

## Perimetro del primo incremento

- HAL: attesa Runtime combinata per dati e avvisi; notifica diretta del timer,
  dei produttori della coda e dell’IRQ GPIO. I dati restano nelle code o nel
  ring IRQ. Solo il destinatario Runtime usa la propria notification slot0;
  i worker delle periferiche hanno notification slot appartenenti ai loro task.
  Future chiamate SDK eseguite da Runtime non devono consumare la stessa slot.
- Esecutore: batch limitato dei contesti scaduti, una visita per contesto,
  frammento16, poi frammento ordinario con cursore equo. Controlli fra istruzioni
  e syscall completate; nessuna VM nell’ISR. Turni logici D10 debitati senza
  azzerarli a ogni frammento, compreso il budget delle condizioni di debug.
- Primo lavoro migrato: preparazione del riepilogo di telemetria, usando copie
  di stato e dei massimi temporali di tutti i32contesti. Runtime continua a
  produrre il dato, decide loaded/executing e pubblica subito i cambiamenti di
  lifecycle. Il worker non legge la VM e non decide l’ammissione.
- Nuovo modulo `runtime_services`: due code da32descrittori16B e due buffer
  privati di telemetria coalescibile. I due buffer non riducono la capacità IO:
  nessuna operazione IO è ancora migrata. Nessun nuovo errore pubblico se sono
  occupati; Runtime riprova il riepilogo più recente. Buffer non riusati fino
  all’ack; epoch invalidata su lifecycle, risposte vecchie scartate e ritirate.
- Un worker privato con stack4KiB/priorità2 (revisione approvata; originariamente8KiB), collocabile sulcore1 per il controllo
  e sulcore0 per il confronto. ID dei cinque contesti originali invariati.
  Il nuovo ruolo non deve essere registrato come task diagnosticoI2C(id5).
- Supervisione: heartbeat reale del worker, sottoparte Runtime500ms distinta
  dall’esecutore. System conserva watchdog e cleanup. Per il Runtime500ms,
  progresso pubblicato in un valore atomico32bit; le registrazioni con tempi
  molto lunghi conservano il percorso64bit protetto. Nessun heartbeat delegato.
- Guardia modalità: riepilogo derivato atomico, pubblicato sotto il lock di
  ModeManager, chiuso durante transizioni incomplete. Stato autorevole e getter
  generici restano protetti. Stop, aggiornamento e barriera righe restano verificati.

DeviceRegistry, IO, Meter, Generator, RowManager, debug e commit dei programmi
restano nei loro percorsi correnti: NON sono già trasferiti al worker. Le
migrazioni successive richiedono attribuzione e risultati; non spostare interi
round o aggiungere puntatori VM nei descrittori.

## Compilazione

`SBB_EXPERIMENT_RUNTIME_R2=ON` richiede deadline timer, atomic stop e row admission
snapshot ON; rifiuta Burst ON. `SBB_RUNTIME_SERVICE_CORE=0|1` sceglie solo il
worker, non modifica la mappatura dei gruppi esistenti.
`SBB_RUNTIME_FRAGMENT_INSTRUCTIONS=16` è il primo prototipo;8 resta il confronto
successivo previsto dal piano. L’opzione urgenti Burst non seleziona R2.

I backend SIM deterministico e pthread implementano i contratti, non provano
latenza MCU. Il backend pthread attiva il motore delle scadenze anche senza
un timer periodico estraneo. I fixture deterministici devono far avanzare il
nuovo contesto di servizio: non disabilitare la sua supervisione per adattare
un fixture che pianificava soltanto i cinque contesti precedenti.

## Verifiche e stato attuali

Ultimo sorgente:4gruppi ASan/UBSan,2pthread ASan/UBSan e2gruppiOFF pertinenti
superati. Il test deterministico dell’ordine stamp/orologio fallisce sulla
versione precedente e passa su quella corretta, mantenendo confine e wrap.
Sono regressioni host; i tempi vengono esclusivamente dalle prove MCU.

Corretto4KiB: avvio/SDK,60s core1 ecore0,32contesti,Pause/Resume/Stop/Delete,
INFO/righeisolate/archivio e margine stack verificati. Entrambe le varianti
falliscono ancora almeno un caso concorrente oltre+1ms; nessun anticipo o
variante adottata. Memoria osservata aggiuntiva5928B task/code/timer contro12KiB;
non è attribuzione esclusiva di allocazioni concorrenti o worstcase.

[Rapporto completo](../../tools/evidence/2026-12-21-runtime-r2-worker4k/README.md).
Riferimento esatto25d53 confermatoSDK boot270,60s+funzionali e USBchiusa.
[Prossima sonda syscall](PROPOSED_R2_SYSCALL_CONTEXT_TRACE_2026-12-21.md) da
approvare prima del codice. Non ripetere approvazioni R2/4KiB/uscitaSafe già date.
La variantealways-poll non dimostrata è stata ritirata e non è stata caricata.

## Cronologia del precedente tentativo8KiB

Due immagini MCU hanno fallito l’avvio e sono state respinte dal rollbackSDK.
Il secondo log0x0D03 identifica l’allocazione worker8192B; il suo archivio ha
`isolation_confirmed=false`, quindi non prova cleanupR2 riuscito. Le prove e i
preflight13ASan/UBSan,2pthread/6OFF di quel checkpoint sono conservati nel
[rapporto storico](../../tools/evidence/2026-12-21-runtime-r2-startup/README.md).
Non attribuire dati o assenza di timing di quel tentativo ai successivi4KiB.
Tutti gli stack già esistenti sono rimasti invariati.
