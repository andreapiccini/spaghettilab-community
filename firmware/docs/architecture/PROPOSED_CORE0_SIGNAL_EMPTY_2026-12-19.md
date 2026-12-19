# DEC-CORE0-SIGNAL-EMPTY-20261219 — proposta da approvare

Stato: **APPROVATA; implementata, screening rapido favorevole**. Il19 dicembre2026 l’utente conferma «si» alla richiesta esplicita di approvare questo piano. «Proosegui» autorizza l’analisi, non la nuova variazione della sincronizzazione/ammissione della coda. La conferma autorizza soltanto il perimetro descritto sotto. Il firmware attuale resta diagnosticoON9db31c9a, sourcef7a2bab, ultima misura boot_count66 e nessun nuovo processoUSB avviato.

## Problema e requisito

CAN-02/CTX-01, con invariante di campioni immutabili generation-tagged,32posti nella coda e massimo8ammissioni per giro. Nel riferimento fisico più recente Core0 62,1897%, Core1 38,0724%, CANapp37,7379% della capacità di un core. Il costo interno dei singoli blocchi non è misurato: non assegnare una percentuale a questa funzione prima del confronto.

`can_signals_round` elabora sempre prima la generazione del mapping, poi interroga il clock e l’ora comune, tenta una selezione fra32posti e controlla i drop. A coda vuota e senza drop questo percorso non invia nulla e non modifica il clock. Può quindi evitare parte del lavoro ripetuto a ogni giro1ms, senza disattivare il servizioCAN o rallentarlo.

## Modifica minima proposta

Solo `middleware/can_bridge/signals.c`. Dopo il blocco originale che rileva cambioepoch/mapping e purga i trasferimentiCanard obsoleti, acquisire `signals.lock`, verificare se esiste almeno un `queue[i].used` o se `signals.dropped!=0`, rilasciare il lock. Se nessuno dei due è presente, ritornare. Negli altri casi eseguire il percorso originale integro. Usare una variabile locale, non un contatore persistente o una nuova cache.

- Nessun ritorno prima dei controlli di configurazione: la revoca dei vecchi trasferimenti è conservata.
- Drop presenti: percorso originale anche con coda vuota, preservando segnalazioni e limitazione1s, senza cancellarle o anticiparle.
- Messaggi presenti: clock/ora comune verificati come prima, prima di chiamaretake; non consumare un campione mentre il clock non è pronto. Conservare rate limit, priorità, eviction, timestamp originario, generation,32slot, budget8, scadenze e serializzazioni.
- Publisher in altri contesti: snapshot soltanto sotto il mutex esistente, nessuna lettura libera o lock annidato. Un enqueue successivo al punto di osservazione vuoto verrà servito nel giro successivo; anche il percorso attuale può ricevere un enqueue dopo take. Non introdurre nuovi timer, eventi o cambiamenti al giroCAN1ms. Verificare che i limitiD34 e gli altri deadline restino quelli esistenti, senza promuovere la sola prova vuota a qualifica del carico pieno.

`can_clock_network_ready` e `can_bridge_common_time` leggono stato/tempo; la conversione core usa `const CanClock*`. I loro controlli non vengono rimossi quando c’è lavoro. Nessuna variazione al protocollo di sincronizzazione o ai metadati dei messaggi. Se l’implementazione rivela un effetto collaterale necessario anche in assenza di lavoro, fermare questa variante e rivedere il piano.

Risorse: zero nuova RAMstatica/heap/coda, massimo+32byte perframe compilato interessato e stack allocati invariati. Nessun cambioSDK, API pubblica, task/core/priorità, pinout, persistenza, formato, watchdog, Safety o velocitàCAN. Fonte e pagine da preservare: `interno_4_ponte_can`, `dati_3_protocollo_can`, `contesti_esecuzione`, headercan_private e i testCAN-02 del manuale/repository.

## Alternative e compromesso

Spostare iltake prima del controllo clock potrebbe consumare campioni che devono restare in attesa: escluso. SpegnereCAN o rallentare tutto il contesto è escluso. Un contatore persistente di elementi introdurrebbe nuove risorse e coerenza su enqueue/eviction/take: non proposto. DMA non decide se una coda applicativa richiede queste verifiche del protocollo.

A coda attiva si aggiunge una breve acquisizione del mutex e una ricerca che si ferma al primo elemento o drop. È un costo aggiuntivo limitato, non un miglioramento garantito a pieno traffico; deve restare esplicito e andrà verificato al consolidamento sotto carico. Nessuna funzione rimossa. Rischi principali: errore nel predicato vuoto/drop, verifica anticipata rispetto a un enqueue concorrente, revoca saltata o perdita silenziosa della segnalazione. Preservare ordine, protezione del predicato e fallback originale.

## Prova rapida e scelta

1. Riferimento riusato dal precedente screening60s, ON9db31c9a, stessaB/240MHz/SDKconfig/osservatore/nopeer/EMPTY e righe isolate. Se il banco cambia, nuovo riferimento60s.
2. Build singolo candidato CPUON/CANOFF, audit immagine/IRAM, zero delta statico e stack entro32B; identificare sorgente e hash. Verificare identità/stato prima di una solaOTA con le protezioni esistenti. Nessun nuovo backup/readback completo di routine.
3. Medesima connessioneUSB, riscaldamento dichiarato separatamente,60s di misura includendo stabilità. Raccogliere entrambi i core, task, RAM, boot/errori e perdita log. Nessun minuto di controllo duplicato e nessuna suite completa prima del beneficio.
4. Filtro di screening: Core0 migliora oltre1punto, Core1 non aumenta oltre1punto, nessuna nuova anomalia/RAMstatica. Se non passa, non promuovere; ripristino disponibileON9db31c9a sulla stessa connessione se necessario, senza ritentare flash dopo un timeout alla cieca.
5. Dopo beneficio, controlli breviCAN-02 normali e sanitizzati: clock non pronto/campione trattenuto, mapping/program change e dati vecchi, priorità/eviction/full queue, drop/report e publisher concorrente. Campagne complete e carico fisico multi-scheda rimandati al consolidamento. L’osservatore restaON durante la sessione e vaOFF alla fine; readback al checkpoint finale.

L’approvazione richiesta riguarda solo questo predicato locale e il suo confronto rapido, non nuovi periodi, nuovi contesti o un ridimensionamento delle funzioni.


## Esito dello screening

Source72c0e9b, Core0 62,19→58,84% eCore1 38,07→37,30% nel confronto60s. RAMstatica0B nuova e stack invariato.73casi normali e73sanitizzati, inclusa nuova regressione del report differito a coda vuota, più can_threads sanitizzato superati. OsservatoreON conservato nella sessione; readback e qualifica rete al consolidamento. [Rapporto e stato attuale](../../tools/CORE0_SIGNAL_BOARD_2026-12-19.md).
