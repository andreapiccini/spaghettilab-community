# DEC-R2-REGISTRY-WORKER-20261222 — piano prima del codice

L’utente approva22dicembre la separazioneesecutore/servizi e il primo gruppo
reale sulCore0. La campagna causale è conclusa:stessaimmagine A/B/A237,153 /
212,585 /236,340µs extra;A pesata236,746,differenzanetta24,161µs.0invalidi/
phaseMismatch,3IRQnoncorrelatiB esclusi soltanto dai trattiIRQ,non dal totale.
Questo isola un contributoRegistry,non localizza tutti i130µs né autorizza una
sua rimozione definitiva. Il cambio seguente ripristina tutte le funzioni.
VM-03/05/07,SCH-03,DEV-01..04,PRG-03..05,TOP-02,FW-01,D10/28/35/36/83/85.

## Perimetro del primo gruppo

FlagdefaultOFF SBB_EXPERIMENT_R2_REGISTRY_WORKER,richiedeR2first-resume e worker
Core0;A/Bhint,vecchievarianti eablation esclusi dal confronto. Stesso240MHz,
prioritàRuntime1/Core1,Service2/Core0,stackRuntime16KiB eService4096,invariati.
RegistryRound completo eseguito dal worker esistente:reachability,health,remote,
retry,timeout e consegna32risultati. Nessun dispositivo/funzione/frequenza/capacità
rimosso. VM,PC/stack,istruzioni driver,Debug,IO,Meter,Generator,Rows eProgramManager
rimangono Runtime per questo primo gruppo. Non dichiarare la separazione totale
conclusa:gli altri gruppi richiedono gli specifici contratti di ownership.

Nuova dipendenza middleware runtime_services→device_registry solo conflag;
nessun ciclo indiretto:Registry→CAN/Bus/Diagnostics/HAL,nessunInterpreter oScheduler.
Nessun nuovo callback applicativo per il worker. Il resolver già registrato
remote_peer è querytopologica protetta da discovery.lock,già usata da contesti
publisher/CAN;Bus observer/notifiche continuano a essere crosscontext-safe.
Nessuna nuova chiamataVM dal worker o dall’ISR.

## Lease del giro intero,non soltanto dei suoi mutex

Riutilizzare la coda privata32Descriptor16B e il workertelemetria. Nuovo kind2,
un solo jobRegistry pending/running. Runtime è unico produttore;CallbackCAN e
driver restano agli ingressi originali,sottoRegistrylock,e notificano Runtime.
Request riserva atomicamenteJOB,assegna ticket32nonzero e accoda il descrittore
copiato;nessun puntatoreVM/package/callback nel descrittore. Coda piena rilascia
soltanto la prenotazione fallita e conserva lavoro negli ingressi Registry,
ritentato nei due punti originali del giro. JOB mantenuto fino al ritorno
COMPLETO diRegistryRound,inclusi publish/resolver fuori dal mutex;ticketverificato.

CLOSED impedisce altri job ma lascia finire quello già accodato/in esecuzione.
Close ritornaHAL_BUSY finchéJOB esiste;acquire/release garantiscono visibilità
prima di liberare la lease. Open non può riaprire conJOB ancora attivo.
Init/standalone non inizializzato non possiedono job:barrieraOK,requestNOT_SUPPORTED.
Generazioni della telemetria restano indipendenti dai ticketRegistry;Pause/Stop
non riutilizzano buffer o invalidano falsamente una lease giàinflight.

Completamento vuoto NON invia un nuovo wake:evitare pingpong infinito idle.
Solo seCLOSED e il Runtime attende la barriera,invioWake esistente (coda piena
è già pronta). Risultati/comandi/stateevents mantengono le notifiche originali.
Il worker non si auto-riaccoda;le due richieste del Runtime restano i punti di
avanzamento,senza un nuovo periodo o polling hardware ridotto.

## Vita del programma e cancellazioni

1.ProgramManager chiude prima della cancellazione che precede Delete/Stop/swap/
restore e reconfiguration/update. PMpending e configquiet attendonoJOB0 oltre
alle verifiche fisiche/risorse originali. Stop diretto preserva cancellazione,
epoch e protezioni originali;nessuna liberazione di package in quel percorso.
2.program_runtime_detach all’inizioClose:seBusy ritorna SENZA mutareBus/VM/epoch.
Solo dopoJOB0 esegue il detach originale. Riapre alla fine della funzione:
è sicuro perché SOLO lo stessoRuntime producejob e non può intercalare una
request nel tratto sincrono detach→install→prepare. CAN può notificareRuntime,
mai accodare direttamente unjob alworker. Nessunworkerautonomo senza descrittore.
3.Prepare iniziale prima dei task è invariato. PMStop/errori senza detach riaprono
al termine del confineRuntime. Reconfiguration mantiene la barriera durante
l’attesa;Prepared riapre quando dati sono stabili. DECIDED richiude e ritenta
seBusy PRIMA di rollback/detach o di rilasciare la configurazione. Timeout/errori
non autorizzano unload con una lease ancora viva;watchdog e500ms originali non
allargati. NessunackDelete/Stop/configDone anticipato alla barriera.
4.Comandi/risposte successivi usano gli epoch/token e i controlli esistenti.
La barriera non è un permesso e non sostituisce isolamento/rows/io/quiescence.

Worker_idle include tutti ijob. Un gettertelemetry_idle distinto conserva il
criterio di idlecache:Registryruntime_idle verifica il lavoro logico;una scansione
vuota asincrona non deve costringere il Runtime a svegliarsi inutilmente.

## Risorse e verifiche

Nessun task/coda/heap/buffer nuovo;stessi2statusslot e32descrittori percanale.
JOBRegistry<=1 +status<=2:capacitàlogiche utente invariate. Max128Bstatici,
12KiBtesto,0IRAM nuovi,frame+128B;stesso worker4096 da verificare su catenaRegistry
reale e margine fisico,non attribuire il vecchio margine telemetria alnuovocodice.
Contatore pubblico aggregato dei giri per attestare esecuzione effettiva;nessunrawdump.

Testhost mirati:leasequeued e running,CLOSED impedisceproducer,workerfinisce
prima diOpen,nessunemptywake,buffertelemetria/epoch/32contesti,mutazioniStop/
Delete/swap/rollback/configurate non liberano memoria prima della lease.
Negativo privato senza barriera deve fallire i nuovi casi,mai firmware.
Driverfunzionali/native con veroServiceStep/task e scenariCAN/cancellazioni;
non introdurre finte risposte o modificare soglie per passare. Adeguare soltanto
il driver dei test che ometteva la schedulazione del nuovo proprietario.
SDKconfig identica,esatto profilo/funzioni/catene/stack/IRAM controllati.

Banco60s con stessoasset b2e427... senzaosservatore/ablation e tutte le funzioni
attive,controe10 173,2196µs. Se beneficio:replica,1/10/100ms+compute,VM07originale,
32contesti,Stop/Delete/debug e metadata/stack registrati sul dispositivo;reset
normale dopo eventualedebug. Segnalare CPU0 e activeI/O non ancoraqualificati,
nessuna promessa di worstcase/rateattivi senza strumenti e carichi.
Se regressione o dati invalidi,ripristino esattoe10SDKconfermato e salute.
Nessunmain/tag/release/CI/criteriooriginale chiuso.

## Separazione del pericoloso comando diagnostico

Prima di pubblicare i nuovi sorgenti,isolare il selettore di esclusioneRegistry
in un ulteriore SBB_DIAG_R2_CAUSAL_REGISTRY_ABLATION defaultOFF:il solo osservatore
causale deve rimanere read-only anche impostando tutti i log aDEBUG. Richiede
l’osservatore e non può coesistere con RegistryWorker. IlR2misurato è congelato
in source-overlay con tutti gli hash originali;non trasferire i suoi test alla
nuova guardia senza verificarla. Questa guardia non verrà abilitata sulcandidato
funzionaleWorker.
