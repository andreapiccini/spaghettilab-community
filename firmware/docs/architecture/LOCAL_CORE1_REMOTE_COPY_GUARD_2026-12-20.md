# Core 1: non copiare il contenuto degli slot remoti vuoti

## Ipotesi e classificazione prima della modifica

Richiesta utente: secondo giro di ottimizzazione del lavoro inutile, preservando funzioni e architettura. DEV-04/CTX-01, contratti D35/D36 e registro_3_richieste. Nuovo riferimento sulla B sola USB, senza applicativo, 60 s e sonde già approvate: Core 0 45,1153%, Core 1 29,3420%; registro prima/dopo 163,04+102,64 us elapsed per giro, non CPU esclusiva. R2 attiva, 334,15 giri/s, nessun errore Power. Immagine 42e83ccb/source prodotto db0e287, build da 78792db.

Correzione locale compatibile in middleware/device_registry/remote.c: incoming_round e registry_remote_round prendono già il lock per ciascuno degli otto slot, copiano tutta la struttura e solo dopo verificano state/used. Controllare state/used sotto quel medesimo lock prima della copia; se vuoto, sbloccare e proseguire. Per uno slot presente il codice di copia, resolver fuori lock e rivalidazioni rimane invariato.

Non cambia alcun contratto: nessuna nuova API, stato persistente, maschera, cache, proprietario, allocazione, coda o durata dei dati. Stesso ordine degli slot e stessi confini/numero di acquisizioni dei lock: il contenuto di uno slot vuoto non serve a nessun percorso operativo. Nessuna chiamata spostata sotto lock. Tutti i cicli e moduli continuano a essere eseguiti. Questa classificazione riguarda soltanto la rimozione della copia inutilizzata; raggruppare lock, saltare scansioni tramite nuovo stato o cambiare scheduling richiederebbe un altro piano e conferma esplicita.

I precedenti tentativi con lock raggruppati o maschere sono scartati e non sono riapplicati. Il candidato non ne cambia l’esito storico.

## Misura e scelta

Una modifica alla volta, firmware reale sulla B, stessa configurazione 240 MHz e sonde/livelli del riferimento fresco. Prima del flash verificare SDK/config identici, checksum/IRAM, RAM statica invariata, frame esistenti non oltre +32 byte, nessun nuovo helper. Manifest con commit base e hash/diff del sorgente modificato, senza attribuire la prova a un commit non costruito.

60 s: richiedere Core 1 oltre 1 punto migliore, media dei due core almeno 0,5 punti migliore, Core 0 non peggiore di oltre 1 punto; dati integri e nessuna nuova anomalia. Riferimento riusato. Rilevare giri/s e lavoro per giro: non modificare l’attesa R2 o la cadenza per far passare il candidato. Se negativo, conservare dati e ripristinare il solo sorgente sperimentale e l’immagine strumentata di riferimento 42e83ccb con conferma; al checkpoint ripristino ordinario ebd7a15b se nessun nuovo candidato qualificato.

Solo dopo beneficio fisico: test registro/remoto/entry normali e ASan/UBSan, concorrenti pertinenti e casi di slot vuoto che si riattiva, resolver rientrante, generazioni vecchie e coda piena. Poi prova fisica con programma utente e controllo ordinario sonde OFF prima della selezione definitiva. Nessuna prova simulata attesta CPU. Nessun criterio originale o tag dichiarato chiuso; rete e carichi fisici restano aperti.
