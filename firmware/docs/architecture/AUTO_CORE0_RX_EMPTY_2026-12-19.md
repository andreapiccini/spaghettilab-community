# DEC-CORE0-RX-EMPTY-20261219 — piano della sessione autonoma

Autorizzato dalla delega temporanea CPU/RAM del19 dicembre2026, finché l’utente non interviene. Applicare solo dopo completamento positivo del tentativoPENDING-LOCK. CAN-03/CTX-01; nessuna modifica a periodi, sorgenti ammesse, qualità o protocolli. Una variante per volta e60s fisici; mantenere soltanto miglioramenti misurati.

## Comportamento e proposta

can_receive_round esegue sempre clock_sweep, gestione delle prove scadute e revoca delle vecchie epoche; poi copia32descrittori sorgente(512B), prepara32last_seen e controlla lease anche se non esiste alcuna sorgente associata. Quando nessuna sorgente èbound, mapping non cambiato e nessun drop èpendente, quel percorso non produce transizioni o segnalazioni.

Solo receive.c: nel punto della copia esistente e sotto receiver.lock, verificare mapping_changed, receiver.dropped e almeno un sources[i].bound. Se tutti indicano nessun lavoro, rilasciare il mutex e ritornare prima della copia, dei controlli lease senza sorgenti e delle ulteriori acquisizioni. Altrimenti memcpy e percorso originale intatti. Non aggiungere un contatore persistente o usare un vecchio snapshot della membership. Il predicato legge gli stessi sorgenti nello stesso punto della vecchia copia.

Non spostare il ritorno prima di clock_sweep, raccolta/gestione expired o revoca epoch. Un mapping_changed forza sempre il percorso originale, anche con tutte le sorgentiunbound; un drop pendente fa lo stesso, così la segnalazione1s non sparisce. Considerarebound anche una sorgenteLOST: la sua manutenzione resta attiva. Le verifiche di clock/tempo e generation sulla ricezione e sul commitBus non cambiano.

## Coerenza, rischi, risorse

Una nuova bind successiva al rilascio del predicato non sarebbe stata inclusa neanche nella vecchia copia se avvenuta dopo quel medesimo punto; sarà vista al giro successivo. Un drop concorrente successivo può essere riportato al prossimo giro invece che nella coda finale di quello attuale: il contatore non viene cancellato e la cadenzaCAN1ms e rate limit1s restano invariati. Nessun callback sotto lock o nuovo lock annidato. A sorgenti attive si aggiunge una ricerca limitata nel lock della copia già presente, senza nuova acquisizione; costo a traffico pieno da qualificare.

Rischi: saltare una revoca o una prova scaduta, perdere un report, usare un predicato non protetto. Conservare posizione e fallback indicati. Nessun nuovo heap/task/coda/API/formato/pinout/SDK/watchdog o capacità;32sorgenti e tutte le scadenze restano. RAMstatica nuova0B e stackperframe massimo+32B, senza aumento degli stack allocati; arresto prima del flash se l’audit non torna. Nessuna migrazione.

## Verifica e scelta

Riferimento è il candidatoPENDING-LOCK mantenuto dopo il suo screening e test, stessaB/240MHz/SDKconfig/CPUON/CANOFF/EMPTY/nopeer. Se quel tentativo non passa, non impilare: ripristinare il riferimento prima di rivalutare. Build/audit del solo candidato, unaOTA protetta, stessa connessione e60s con riscaldamento dichiarato. FiltroCore0>1punto di guadagno, Core1 non peggiora oltre1punto, RAMstatica senza crescita e nessuna nuova anomalia. Negativo: ripristino del riferimento, dato conservato; positivo: test brevi normali/sanitizzati di perdita3s, clock proof/expiry e scopeBus, rebind/unbind e cambio programma/mapping, publisher/ricevitore concorrente. Non attribuire un costoCPU alla sola funzione prima del confronto. SDKreadback e consolidamento/rete restano al checkpoint; diagnosticaON nella sessione eOFF alla fine.

Fonti: interno_4_ponte_can, dati_3_protocollo_can, contesti_esecuzione, can_private/can_bridge e testcan_bridge/can_clock_network. Non scegliere il semplice nopeer come motivo per spegnere la ricezione: il servizio e la capacità restano attivi per i messaggi successivi. DMA non sostituisce queste verifiche di stato del protocollo.
