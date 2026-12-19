# DEC-CORE0-RX-NODE-MASK-20261219

Sessione CPU/RAM automaticamente autorizzata fino a interruzione esplicita. CAN-03/CTX-01. Riferimento: sondaR3 qualificata attiva, source53273cf/ON3f7d46f9, Core0 55,8984%/Core1 38,1264%, stessaB/USB sola/240MHz/EMPTY/nopeer e logoriginaliINFO. La ricezione impiega96,60µs trascorsi medi nei giri campionati: include attese/IRQ e non è una percentualeCPU. Dopo quattro candidati funzionali scartati, questa prova usa il percorso individuato dai dati; nessun beneficio garantito prima della misura.

## Stato e invariante proposto

Solo receive.c. Aggiungere una maschera32bit nella coda/padding di ReceiverState, che rispecchia **sources[i].node!=0**, non semplicemente bound. Aggiornarla nello stesso lock e nello stesso punto della sola assegnazione del nodo, nel primo tratto di bind_source. Initmemset la azzera. Non cambiarla nel commitbound successivo ai callback: una bind/unbind rientrante può aver già sostituito il nodo e la sua maschera. Provarne la coerenza con generazioni/annullamento.

Questa distinzione è necessaria: durante l’invalidazioneBus un sorgente può avere node!=0, bound==0 e clock_proven==1. Una maschera dei soli bound salterebbe manutenzione di una prova in transizione. Maschera nonzero conserva interamente il percorso originale, anche per LOST, proofexpired o bindinprogress. Node0 è prodotto soltanto da unbind conproven0 e la sostituzione azzera clock_expired/bound/proof; can_receive_clock_domain opera solo su sorgenti bound con nodo corrispondente. Tutti gli assegnamenti sources/node devono rispettare questa invariante sotto receiver.lock.

## Percorso a nessun nodo configurato

Nel primo lock di can_receive_round, se la maschera èzero, evitare clock_sweep e scansione32expired (nessun nodo/prova/expired possibile), ma aggiornare clock_checked al timestamp monotono come prima. Se nonzero, stesso clock_sweep e raccoltaexpired originali. Iterare la mascheraexpired fuori lock soltanto quando nonzero; generationcheck e bindforce restano originali.

Non ritornare qui: eseguire sempre lettura delle generazioniBus, revoca delle vecchie epoche e aggiornamento del mapping. Nel lock della copia dei descrittori, se source_mask==0, mappingnoncambiato e dropped==0, rilasciare e ritornare prima della copia512B, preparazione32last_seen e controlli lease senza sorgenti. In ogni altro caso percorso originale. Inizializzare new_loss solo dopo questo predicato, così il girovuoto non azzera inutilmente l’array. Una bind successiva al punto di osservazione vuoto è gestita dal giro1ms successivo come una bind successiva alla vecchia copia; nessun evento, capacità, periodo o protezione si disabilita.

Un mapping_changed o drop pendente forza il percorso completo: revoche, segnalazioni e ratelimit1s restano. Tutte le32sorgenti, proof/lease3s, wrap16bit e fencingBus mantengono le stesse scadenze. Nessuna nuova API, heap, task, coda, clock, formato, pin o SDK/WDT/assertion. DMA non sostituisce una verifica di stato vuoto: si evita lavoro amministrativo e traffico di copie senza ridurre funzioni.

## Risorse e rischi

La nuova maschera deve occupare padding già presente: prima del flash compilare probe di sizeofReceiverState e CanSource con stesseflags per sorgente riferimento e candidato e richiedere uguaglianza esatta, oltre a staticaDRAM invariata. Zero crescita del bloccoPSRAM, dei16descrittori o stackallocati; frame esistenti massimo+32B e nuovi helper massimo32B. Se il layout non torna, arrestare prima dell’OTA e aggiornare il piano, non nascondere la crescita.

Rischi: cachemembership fuori sincronia, cancellare il nuovo nodo rientrante, saltare una prova durante l’intervallo unbound, una revocaepoch o un reportdrop. Aggiornamento atomico solo con l’assegnazione node, predicato conservativo node!=0, sempre revoche prima del return. Nessun callback nuovo o log sotto lock.

## Collaudo e selezione

Un buildincrementale/audit, unaOTA protetta, stessa sondaR3 attiva/INFO originale e60s fisici con riscaldamento dichiarato. Confrontare CPU percore e tempoRX col riferimentoR3 attivo; il tempo è solo un indizio, selezione sulla CPU reale. FiltroCore0 oltre1punto migliore, Core1 non peggiora oltre1punto, RAM invariata e nessun errore/reset/perdita. Negativo: ripristinareR3ON3f7d46f9 e revert del solo receive.c, conservando dati. Nessun nuovo flash dopo timeout senza ispezione.

Dopo beneficio: can_bridge/can_clock_network normali e ASan/UBSan, can_threads; nuovo caso di unbind con callbackqualità che ribinda un altro nodo, verifica che il vincitore non venga dimenticato e che la sua prova/lease scada normalmente senza nuovo campione. Conservare casi proofexpired, nuovo proof durante maintenance, rebind/forget/mapping/epoch e reportloss. Sono regressioni, non simulazioniCPU. La rete fisica/pieno carico, tutte le funzioni, nuovaCI/readbackSDK e verifica finaledefaultOFF restano al consolidamento; nessun ticket chiuso.
