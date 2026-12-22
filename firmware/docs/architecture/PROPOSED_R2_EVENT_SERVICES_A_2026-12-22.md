# DEC-R2-EVENT-SERVICES-A-20261222 — piano prima del codice

L'utente approva il22dicembre la trasformazione dei servizi descritti nell'audit
in lavoro attivo su richiesta/evento e dispone di confrontare soprattutto il
ritardo MEDIO, riportando separatamente picchi/distribuzione. La delega timing
resta valida. Questo è il primo gruppo verificabile della separazione, non
l'attestazione che tutti i servizi e le acquisizioni siano già migrati suCore0.
VM-03,DEV-02/04,DBG-04/05,IO-01/02; audit Runtime e manuali7–8.

## Perimetro A

Flag sperimentale unico defaultOFF SBB_EXPERIMENT_R2_EVENT_SERVICES_A, richiede
R2 first-resume. Riferimento e10,SDKconfig identica,clock240MHz,altri esperimenti
scartatiOFF. Tre riduzioni del lavoro a vuoto,nessun cambio di frequenze/timeout,
priorità,task,ISA,Flow,capacità o protezioni:

1. **Transazioni remote dispositivi:** sotto il mutex esistente si fotografa
   quali degli8ingressi e8uscite sono attivi, una volta per chiamata. Si visita
   solo il lavoro attivo, sempre con le verifiche originali di lock/generazione/
   peer/timeout. Niente nuova cache persistente: maschere locali. Conservare
   ordine ascendente, retry/risposte/replay e lavoro queued. Un ingresso nuovo
   dopo la fotografia conserva il wake esistente e viene visto al giro seguente,
   come già possibile se l'inserimento avveniva dopo il passaggio sul suo posto.
2. **Debug/watchpoint inattivi:** maschera atomica a8bit dei watchpoint richiesti.
   Add/Remove/Clear restano Runtime-owned sotto il mutex. Il producer può saltare
   il callback vuoto; Runtime salta la scansione vuota. Pubblicare il bit di
   attivazione PRIMA di prendere il cursor del Bus, mantenendo Watch.lock: un
   evento con publication>cut non può attraversare un vecchio zero e perdersi.
   Se cursor/program validation fallisce, ripristinare la maschera precedente.
   Rimuovere il bit dopo disabled sotto lock; ultimo Remove drena i vecchi Hit
   invalidati, mentre nessun watch è abilitato. Serial/token/scope restano
   autorevoli. Debug-control può ritornare presto solo se il predicato esistente
   assicura nessun comando, trigger, snapshot, breakpoint, risposta, notifica,
   cambio sessione/programma o watchpoint: richieste nuove mantengono claim+wake.
   Le acquisizioni con watchpoint sono debug attivo, nessuna nuova modalità wire.
3. **Risorse I/O:** indice privato dei pending (bitmap227bit+indice dei word non
   vuoti), Runtime-only. Notify immediata invariata; se coda piena il bit rimane
   fino al vero invio. Release/cancel/reacquire/Load aggiornano l'indice insieme
   al pending; retry in ordine ascendente come prima. Nessuna risorsa o waiter
   rimossa, nessun job DMA liberato prima della cancellazione/completamento.

## Risorse e compatibilità

Nessun nuovo task/heap/coda. Massimo64B statici conpadding,frame+32B per funzione,
testo+4KiB,0IRAM nuovi; budget globali R2 restano4KiBstatici/4KiBIRAM/64KiBtesto,
12KiBheap. Debug usa atomiche32bit allineate,nessun helper/lock nuovo inISR.
SDKconfig eISA/pacchetti/driver persistenti invariati. Non spostare ancora su
un altro core funzioni che possono mutare i contestiVM. Acquisizioni attive,
righe e gestione programmi sono gruppi successivi con ownership da definire.

## Verifiche e misura

Prima del target: test funzionali ASan/UBSan di attivazione/rimozione/overflow/
riconnessione debug, consegna precisa dei watchpoint, recupero della codaIOpiena,
cancellazioni/Load e transazioni remote con timeout/replay/cambiopeer. Nativi
per pubblicazioni concorrenti e registry. DefaultOFF verificato. SDK/audit di
flag reali,config completa,memoria/frame,IRQ e watchdog. Analisi esplicita di
ordinamento mask/cut; non chiamare un testSIM prova della latenza fisica.

Poi stessa scheda B/soloUSB,stesso asset sostenuto60s con attese1ms e compute,
nessuna sonda/recorder durante la raccolta: media, conteggio, massimo e conteggi
oltre10/100/1000µs già nel medesimo programma. Confrontare con e10 media+173,24/
173,20µs (53150attese), non con mediane di un altro asset. Mantenere anche lo
screening1/10/100ms per distribuzioni, senza usarne le mediane come media.
Ripetere il confronto utile e controlli VM07/32/risorse dopo beneficio concreto.
Picchi nuovi non provocano bocciatura automatica dal solo limite2ms; registrare
comunque il criterio storico come fallito se oltre±1ms, senza riscriverlo.
Nessun requisito originale,main/tag/release o nuovaCI chiuso automaticamente.
Se non utile o funzioni regrediscono,ripristino esattoe10 con confermaSDK/salute.

## Esito dello screening fisico

A:28012attese,media+200,778µs,max864,zeroanticipi/oltre+1ms.
Rispetto a173,2196µs di e10nessun beneficio medio:non selezionato.
DefaultOFF,nessuna adozione implicita né chiusura di criteri.
[Prove portabili](../../tools/evidence/2026-12-22-r2-event-services-a/README.md).
