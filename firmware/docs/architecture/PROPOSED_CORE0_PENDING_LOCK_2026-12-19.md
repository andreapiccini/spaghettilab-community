# DEC-CORE0-PENDING-LOCK-20261219 — proposta da approvare

Stato: **APPROVATA; implementata, screening favorevole**. Il19 dicembre2026 l’utente conferma «approvo» e autorizza i successivi tentativiCPU/RAM fino al suo intervento, mantenendo soltanto miglioramenti misurati. L’utente chiede di continuare l’ottimizzazione. La nuova variazione della durata di possesso del mutex richiede conferma esplicita secondo AGENTS.md; il generico invito a continuare non modifica quel vincolo. Firmware attuale diagnosticoON3f28a774, runtime72c0e9b, ultimo controllo boot_count68; nessun nuovo processoUSB o flash avviato.

## Problema e obiettivo

CAN-01/CAN-04/CTX-01, con8richieste pendenti e scadenze assolute. Il riferimento fisico più recente è Core0 58,8423%, Core1 37,2966%, CANapp33,9983% di un core. Il calo osservato anche suCore1 potrebbe dipendere da risorse condivise, ma la causa non è stata isolata: non attribuire questa variazione a una specifica contesa senza misura.

`can_bridge_round` scorre8slot prendendo/rilasciando bridge.lock per ciascuno, anche se vuoto. Il contesto si risveglia su frame o attesa massima1ms. Ridurre il numero di acquisizioni può risparmiare lavoro senza rallentare la scansione, modificare callback o disabilitare servizi. Il costo di questa funzione non è misurato separatamente, quindi nessuna previsione numerica di guadagno.

## Modifica minima proposta

Solo `middleware/can_bridge/can_bridge.c`, limitatamente al loop delle scadenze in can_bridge_round. Acquisire il mutex una volta prima del loop; visitare gli8slot nello stesso ordine. Per ciascuno rivalutare direttamente lo stato e, se usato, l’ora corrente rispetto al suo deadline. Se scaduto, copiare il solo descrittore corrente e liberare lo slot sotto lock; poi rilasciare il lock, chiamare il callback originale, riacquisire il lock e continuare dal successivo indice. Rilasciare il mutex a fine scansione. Se nessuno scade, una sola coppia lock/unlock invece di8.

Non raccogliere un batch di callback da chiamare dopo la scansione: un callback può cancellare, riusare o modificare altri slot, e il controllo successivo deve vedere tali cambiamenti. Non usare una maschera in cache e non mantenere puntatori ai descrittori condivisi fuori lock. Non fissare un unico now per tutto il loop: dopo un callback le scadenze devono essere rivalutate come nel codice originale. Il solo descrittore copiato viene passato al callback fuori lock, con gli stessi argomenti e una sola volta.

Il successivo bloccoTX/libcanard mantiene la sua acquisizione separata e il proprio budget32; non allargare la sezione critica per includerlo. Invariati service/TID, cancellazione e quarantena, tentativi/retry,8slot, limitiD34/D36 (comando remoto100ms), periodoCAN1ms, proprietà del contesto, protocollo e formati. Nessun callback, log, attesa di trasporto o accesso a periferiche introdotto sotto il nuovo intervallo di lock.

Nessuna nuova API, heap, coda o stato persistente/statico; un descrittore locale alla volta come prima. RAMstatica nuova0B e incremento massimo32B perframe compilato interessato, senza aumentare gli stack allocati. SDK, watchdog, Safety, priorità, core e pinout invariati. Compatibilità completa, nessuna migrazione.

## Rischi e compromessi

La singola sezione critica può coprire fino a8controlli consecutivi, invece di uno. Publisher, comandi o altri contesti che usano il mutex potrebbero aspettare più a lungo per quella acquisizione; in cambio ci sono meno acquisizioni complessive. Non dichiarare un limite fisico di latenza dalla sola misuraCPU; verificare i casi concorrenti e mantenere il carico multi-scheda come qualifica aperta.

Se tutte le8richieste scadono nello stesso giro, il modello semplice esegue9coppie anziché8 perché rilascia/riacquisisce intorno a ciascun callback. È un piccolo sovraccosto su quel percorso raro, da mantenere esplicito; non aggirarlo chiamando callback sotto lock. Nei giri senza scadenze resta una sola coppia anche con richieste vive.

Rischi principali: deadlock da callback rientrante, callback duplicato dopo cancellazione/riuso, visibilità del nuovo slot o scadenza alterata. Conservare rivalidazione perindice e lock rilasciato intorno ai callback; testare cancellazione e riuso di uno slot successivo durante un callback. L’ammissione concorrente avviene al rilascio del mutex: nessuna garanzia di ordinamento non specificata viene aggiunta.

Alternative: una maschera aggiornata persistentemente richiederebbe stato e coerenza aggiuntivi; una fotografia di tutti i descrittori rischierebbe callback obsoleti; rallentare la scansione cambierebbe i tempi. Nessuna di queste alternative è inclusa. DMA non elimina acquisizioni di mutex fra strutture software.

## Prova rapida e scelta

1. Riferimento riusato dall’ultimo screeningON3f28a774, stessaB/config/osservatore/240MHz/nopeer/EMPTY e righe isolate. Se il banco cambia, nuovo riferimento60s.
2. Build singolo candidato CPUON/CANOFF e stessoSDKconfig, audit immagine/IRAM, RAMstatica0B e stack entro32B. Verificare identità/stato prima di un solo caricamentoFlow con le protezioni esistenti. Nessun backup/readback completo ripetuto di routine.
3. Medesima connessioneUSB, riscaldamento dichiarato separatamente,60s di misura includendo stabilità. Raccogliere core, task, RAM, boot/errori e perdita dati. Nessun minuto duplicato o suite completa prima del beneficio.
4. Filtro: miglioramentoCore0 oltre1punto, Core1 non aumenta oltre1punto, nessuna anomalia/RAMstatica. Se non passa, non promuovere; ripristino disponibileON3f28a774 sulla stessa connessione se necessario, senza ripetere flash dopo timeout senza controllare lo stato.
5. Dopo beneficio, casi brevi normali/sanitizzati di timeout e callback rientrante,8slot pieni, cancellazione/riuso durante timeout, risposte tardive e RPC concorrente. Campagne complete e latenza/rete fisica al consolidamento. DiagnosticaON nella sessione eOFF alla fine; readback al checkpoint finale.

Fonti da preservare: `reference/08_interno/interno_4_ponte_can.md`, `reference/07_dati/dati_3_protocollo_can.md`, `reference/11_implementazione/contesti_esecuzione.md`, header can_bridge/can_private e testcan_bridge. L’approvazione riguarda solo il raggruppamento di queste acquisizioni e lo screening, non altri mutex, nuove politiche o periodi.


Esito: Core0 58,8423→56,9042%, Core1 37,2966→37,6691%, statica0B e stack96B invariato. Test di riuso/cancellazione e concorrenti passati. [Rapporto](../../tools/CORE0_PENDING_BOARD_2026-12-19.md).
