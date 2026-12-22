# Checkpoint dopo wake_waits: singolo intervento non adottato

Candidatof09903/ELF84cc6a/SDKboot324 contro72f007/boot322,stessa B solaUSB,
True/True,connessione mantenuta,R2/Q16/reentry/finalizer1ON,altri esperimentiOFF,
osservatori compilati/gateOFF e identici programmi30s singolo+30s concorrente.

| Ritardo aggiuntivo | Reentrycontrollo | Post-wake |
|---|---:|---:|
| Singolo1ms mediana/p99/max µs |245/507/577|251/566/927|
| Singolooltre+1ms/1000 |0|0|
| Concorrente1ms mediana/p99/max µs |277/725/927|279/817/1291|
| Concorrente1msoltre+1ms/1000 |0|2|
| Concorrente10ms max µs/oltre+1ms su200 |1071/1|1085/2|
| Concorrente100ms max µs/oltre+1ms su50 |580/0|1183/1|
| Compute iterazioni/s |27150,84|27027,56|

Peggiora: nessuna adozione come intervento isolato. Nessun anticipo/drop/reset;
Stop/Delete,pausa/debug,INFO/16righe isolate e archivio22 preservati. VM07/32
non ripetuti su variante già negativa; i positivi72f007 restano di quella immagine.

Nove gruppi ASanUBSanON e2OFF,SDKON e oggettoSchedulerOFF passati;
zeroRAM/IRAM/frame aggiuntivi,+24Btesto. Il test nuovo fallisce ricompilando SOLO
Scheduler con la vecchia politica e mantenendo gli altri oggetti identici: una
nuova urgenza viene instradata nel percorso normale. La correzione funzionale
del percorso non basta a migliorare i tempi osservati,quindi non la si promuove.

Entry_health inizialmente falliva due casi anche nel controlloOFF: fixture con
soli5contesti originali ometteva il vero workerR2. Ora esegueCONTEXT_SERVICE sottoR2;
nessuna soglia/heartbeat fittizio o protezione cambiata. Fallimenti conservati.

Piano successivo separato: dispatchfirst-resume completo,con nuovi risvegli tra
le continuazioni1+15 e budgetcomplessivo immutato. Usa post-wake come percorso
necessario ma deve battere ANCHE il migliore precedente72f007; non sommare risparmi
presunti. Nessun main/tag,nuovaCI o criteriooriginale chiuso.
