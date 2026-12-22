# DEC-R2-ORDINARY-IRQ-PREEMPT-20261222

Piano prima del codice. Coperto dalla delega sul timing ribadita dall'utente.
Esperimento OFF di default. Attendere la ripetizione del candidato Vport prima
di scegliere il riferimento: e10 soltanto se qualificato, altrimenti cc2f.
Annotare la scelta prima della configurazione, senza combinare varianti nuove.

## Problema concreto nel percorso esistente

Il timer hardware può segnalare la scadenza mentre un altro programma esegue
istruzioni. Nel percorso ordinario R2 la VM controlla pending soltanto ogni
16 istruzioni; una singola syscall può già essere lenta, e possono seguirne
altre prima di quel controllo. Il frammento ordinario aggiunto dal checkpoint,
inoltre, oggi ha preempt=0 e può iniziare senza avere armato la prossima scadenza.
Il vecchio esperimento safepoints mescolava più interventi e osservatori ed è
stato escluso: non riabilitarlo o trasferirne risultati a questo profilo.

## Modifica limitata e contratto

Nuovo flag compatibile solo con R2/Q16/first-resume e senza vecchie varianti.
1. Nel solo loop VM già interrompibile, controllare pending fra ogni istruzione
   completata, anziché solo sui multipli di16. Almeno una istruzione per ingresso,
   anche quando pending è già vero, per evitare mancato avanzamento.
2. Prima del frammento ordinario del checkpoint, armare la prossima scadenza
   tramite scheduler_deadline_refresh esistente e passare il suo stato active
   al r2_run ordinario. Nessun callback di servizio aggiunto, nessuna ricorsione
   o nuovo checkpoint dentro syscall, nessun cambio dei frammenti urgenti.

L'ISR continua soltanto a segnalare; non esegue VM o funzioni utente. Non si
interrompe a metà di una istruzione/syscall, mutex o aggiornamento. Stato,
stack e budget logico D10 rimangono nel singolo proprietario Runtime; la
continuazione conserva PC e conteggio, senza duplicare o saltare istruzioni.
Limiti massimi e controlli di pausa/Stop/epoch/configurazione/isolamento restano.
Il frammento ordinario mantiene fino a16 istruzioni nel checkpoint e almeno1
quando un'altra scadenza richiede precedenza; quello ordinario generale conserva
D10 come limite e reagisce al pending al confine di istruzione. Tutti i servizi
e gli eventi restano serviti, senza riduzione di frequenze/capacità o busywait.
Debug/step, errori e limiti di turno invariati. Nessun protocollo o formato cambia.

Una syscall lenta già iniziata e le finestre critiche RTOS restano possibili:
non promettere <100µs o un worst case da questa sola modifica. Il punto è evitare
l'aggiunta di ULTERIORI istruzioni dopo che la notifica è già disponibile.
Se resta necessario spezzare servizi lenti, servirà un piano separato con
ownership, completamenti, budget e compatibilità espliciti.

## Costi e compatibilità

Nessun nuovo dato persistente o heap, nessun task/core/priorità/timer/IRQ nuovo.
Un contatore locale iniziale per garantire avanzamento, massimo32B aggiuntivi
per frame e nessun nuovo livello di chiamate. Testo massimo2KiB aggiuntivi,
zero IRAM; budget globali R2 invariati. Costo potenziale: un controllo HAL
pending per istruzione quando il frammento è interrompibile. Misurare compute
e distribuzioni temporali; non nascondere eventuale perdita di lavoro utile.
Nessun include SDK negli strati superiori, nessuna protezione SDK cambiata.

## Prove, scelta e ripristino

Prima dei tempi: regressioni ASan/UBSan Scheduler/Interpreter/debug/D10/32/
Stop/Pause/epoch/servizi e defaultOFF. Nuovo fixture minimo con due publish:
il primo fa scadere il timer durante il lavoro ordinario, il secondo verifica
che il programma scaduto abbia avuto precedenza. Altro caso: la scadenza nuova
creata dal gruppo urgente è armata prima del suo frammento ordinario. Conservare
controllo negativo con vecchia politica che fallisce; non simulare performance.
SDK ON, mapping/flag/config/IRQ/risorse/frame e defaultOFF verificati.

Una OTA e60s stessiasset/USB/INFO:30s assoluto1ms+30s concorrenti1/10/100ms
con compute. Confrontare mediane,p99,picchi,anticipi,oltre+1ms,throughput e
integrità. Nuovi sforamenti o mancato progresso escludono l'adozione. Se utile:
VM07originale600/60s,32contesti,risorse MCU,reset dopo debugger e ripetizione.
Un vantaggio temporale con meno lavoro utile NON va descritto come CPU libera
in più; mantenere sperimentale e documentare il compromesso prima di promozioni.
Non allargare tolleranze per promuoverlo. Se non utile o regressivo,ripristino
ordinario esatto del riferimento scelto, SDK confirmation e salute verificati.
Tutte le prove negative conservate; nessun main/tag/release o criterio originale
chiuso, nessuna nuova CI implicita. Nessuna prova fisica Vport senza chiarire
polarità/pin e strumenti già indicati nel piano di collaudo.

## Riferimento scelto prima del codice

La ripetizione Vport è positiva: e10acd/ELFe3564f selezionato,4500campioni entro+1ms,VM07originale600/600,32/32,risorse e reset337 salutari. Il nuovo confronto aggiungerà SOLO il flag ordinary IRQ preempt; hintON,indice/IRAM/osservatoriOFF. Nessuna implementazione di questa proposta al checkpoint di scelta.

## Esito fisico

15b6c5/SDKboot338,60s:singolo max527µs,ma concorrenti1msmax3708(1oltre) e10msmax8105(6oltre). Scartato,nessuna adozione;VM07/32non ripetuti. Ripristino e10richiesto. Non attribuire la causa dei picchi senza nuova prova. Dati in tools/evidence/2026-12-22-r2-ordinary-irq-preempt/.
