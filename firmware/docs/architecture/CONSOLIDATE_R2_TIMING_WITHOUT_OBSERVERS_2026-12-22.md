# DEC-R2-TIMING-NO-OBSERVERS-20261222

Piano prima della configurazione,22dicembre. Coperto dalla delega timing in corso.
È qualifica del candidato R2,non promozione dei default/main/tag o dei ticket.

## Stato e scelta

First-resumea1ebab ha superato due gruppi concorrenti1/10/100ms,VM07originale e32,
ma un singolo assoluto a+1093µs restaaperto. Clock-bracket78e4eb ha corretto il bias:
nel witness diagnostico osservato IRQ+15µs,prima un campioneIRQ−5µs; non è una
statistica di tutti gliIRQ. Screen60s2250campioni senzaoltre+1ms,VM07600/600,max890µs,
32/32avanzano;ritardo tipico non migliorato e il picco raro non dichiarato risolto.

Gli osservatori di banco sono compilati ma gatedOFF nei confronti; alcuni
produttori diagnostici comunque eseguono aggiornamenti atomici e chiamate.
Nella catturaON di a1ebab,stessa deadline wait65:timestamp ingressoVM+589µs,
letturaora utente+770µs. Quei181µs includono bookkeeping osservatore,VM/servizi e
possibile preemption: non attribuirli tutti alla strumentazione né sottrarli dai
risultatiOFF. Per il comportamento del firmware senza sonde occorre provarne
un nuovo binario reale. Non trasferire prestazioni o watermark del precedente.

## Configurazione e invarianti

Stesso codice,SDK5.5.4/configurazione protetta,PerformanceO2progetto,240MHz,
R2/Q16/core0worker4096B,reentry/post-wake/first-resume/clock-bracket/finalizer1ON.
Indicebus e vecchi first-step/continuation/safepointsOFF. Disattivare soltanto
SBB_DIAG_DEADLINE_TRACE,SBB_DIAG_R2_SYSCALL_CONTEXT_TRACE,
SBB_DIAG_R2_CRITICAL_WINDOW_TRACE,SBB_DIAG_R2_ROW_LOCK_TRACE;tutti gli altri
SBB_DIAG_* restanoOFF. Verificare le vere compile_commands,non solo il cache.

Restano logging normale,blackbox,debugVM/Flow,recorder e tutte le funzioni
utente: queste macro sono osservatori temporanei di banco. Nessun servizio,
frequenza,buffer,stack,task,priorità,ISA,protocollo o protezione cambia. Nessun
nuovo contratto funzionale o fallback più permissivo. Nessuna tolleranza allargata.

## Risorse e prove

BuildSDKcon nuovi hash,auditcompiler/IRQ/config;deltaRAMstatica/IRAM/testo non
positivi contro78e4eb. Confrontare i frame reali di tutte le funzioni comuni e
catene principali,niente nuova profondità;ogni crescita inattesa>32B da indagare.
Heap/margini MCU della nuova immagine vanno letti come nuova prova distinta;
contatorifreeheap di startup non sono disponibilità live o qualifica di tutte
le periferiche sotto carico. BudgetR2originali restano limiti,non risultati trasferiti.

Un upload e60s stessiasset/USBTrueTrue;qualifica su dispositivo con4500campioni
se necessario dopo reset per il raro errore. Se positivo,VM07originale600/60s,
32contesti,risorseSDK/MCU e normale reset dopo debugger prima di nuovi tempi.
RegressioniSDKfake/Scheduler/entry/servizi e native pertinenti restano funzionali,
non misureCPUdel micro. Consolidamentohost più ampio dopo beneficio effettivo.

Nessun default viene promosso da un solo massimo favorevole o test incompleto.
Se peggiora,ripristinare riferimento dichiarato;se è utile,può diventare il
riferimento sperimentale per le prove successive,con nuovo stato esplicito.
Il riferimento prodotto storico25d53 resta separato;main/tag e49righe fisiche,
PRG-01,CANmultischeda/UART non vengono chiusi da questo piano.
