# DEC-R2-DEADLINE-FIRST-STEP-20261222

Stato: piano approvato esplicitamente dall’utente («si procedi») dopo la proposta
1+15; esperimento default OFF, nessuna adozione o precisione garantita.
Registrato prima del codice il 22 dicembre 2026.

## Problema e riferimenti

SCH-01/02/04, VM-03/07, D10/D11/D12/D85; manuale scheduler modello,
giro e attese, contratto Runtime executor/worker R2. Nel wait335 della cattura
row-owner: PT0 Ready a26754331, PT1 inizia un frammento a26754369 e occupa609µs;
PT0 riparte a26755128. Sono tempi di parete, non CPU esclusiva, e una sola
finestra osservata. L’indice delle sottoscrizioni provato successivamente non
ha eliminato il raro extra oltre1ms: nessuna adozione del suo flag.

## Cambiamento

Solo scheduler_executor_checkpoint, sotto SBB_EXPERIMENT_R2_DEADLINE_FIRST_STEP.
Richiede R2/Q16 e non si combina con continuation/safepoints. Nel gruppo urgente
limitato a32contesti, prima esegue una istruzione per ogni contesto scaduto,
in ordine di deadline con la stessa rotazione dei pari. Poi riprende, nello
stesso checkpoint e nello stesso ordine, fino alle altre15istruzioni soltanto
per i contesti ancora Ready con turno logico aperto e senza pausa debug.
Una bitmap locale distingue le continuazioni: nessuno stato VM duplicato.
Il frammento ordinario esistente resta dopo il gruppo: non si eliminano servizi.

Prima di ciascun frammento conservare drain comandi, epoch e tutte le ammissioni.
Wait/Yield/errore/debug/D10 chiudono normalmente il turno e non ricevono credito
residuo; Stop/pausa/configurazione/programma cambiato impediscono continuazioni
obsolete. D10 resta1000, budget urgente massimo16istruzioni per contesto visitato,
32contesti e un frammento ordinario; nessun loop di attesa o retry illimitato.

## Compatibilità, limiti e risorse

Nessuna nuova API, ISA, syscall, pacchetto, persistenza, task, coda o ISR. VM e
contesti restano di Runtime/core1; worker telemetria core0 invariato. Safety,
heartbeat, watchdog, righe e permessi invariati. Zero RAM statica/heap/IRAM nuova;
bitmap locale4B, crescita frame scheduler e catena attesa<=32B, testo<=4KiB
contro la variante fairness1faafe, da misurare prima del caricamento.
La prima istruzione può essa stessa essere costosa: non si interrompono syscall,
non si promettono10/100µs e non si garantiscono scadenze arbitrariamente ravvicinate.
Cambia l’interleaving già cooperativo, non l’ordine interno di ciascun programma.
Alternativa scartata: safepoints per istruzione, già regressivi fisicamente.
Offload asincrono delle syscall richiederebbe un contratto più ampio e non è incluso.

## Verifiche e ripristino

Host soltanto regressioni: caso che osserva tutti i primi passi prima della prima
pubblicazione, Stop/pausa/swap tra i due passaggi, Yield/Wait/debug e D10 senza
credito rinnovato,32contesti, progresso ordinario, servizi e lifecycle. SDK ON/OFF,
risorse/frame/IRAM/configurazione invariata. Poi scheda B solaUSB, controlli seriali
True/True e connessione mantenuta: un upload del candidato,60s (30singolo+30concorrenti)
con stessi asset del controllo1faafe boot318; indice bus OFF, finalizer1 ON e
osservatori/gate come il controllo. Conservare errori e peggioramenti.
Se beneficio: VM07 originale600pubblicazioni/60s e capacità32; risorse MCU senza
lunghe sospensioni. Nessuna promozione da un solo massimo favorevole o campione
insufficiente. Ripristino del riferimento esatto25d53 e confermaSDK/integrità prima
della fine; nessun main/tag o chiusura dei criteri originali senza collaudi.

## Esito fisico

Provato e scartato: singolo max648→1099µs,concorrente1ms1059→1292µs e1→2/1000 oltre+1ms;compute−3,39%. Flag rimaneOFF. [Prove](../../tools/evidence/2026-12-22-r2-first-step/README.md).
