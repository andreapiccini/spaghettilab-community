# DEC-CORE0-TOPOLOGY-IDLE-20261219 — piano della sessione autonoma

Autorizzazione temporanea CPU/RAM del19 dicembre2026. Un solo esperimento alla volta; eseguire dopo selezione/ripristino della variante RX. TOP-02/CTX-01: manutenzione delle associazioni remote della topologia.

## Proposta e motivazione

In topology_apply_can_round, con topology.lock già esistente, leggere prima active/shared_count e revision. Se non esiste un piano attivo o shared_count è zero, terminare senza leggere le generazioni Bus/discovery, il timer e la cache periodica: il ciclo originale uscirebbe al primo elemento senza eseguire resolve. Per piani con condivisioni conservare tutte le verifiche di generazioni e il retry100ms, riusando revision letto nel lock iniziale. Nessun puntatore al piano sfugge dal lock; niente cache persistente o nuovo contatore. File: middleware/topology_discovery/apply.c soltanto.

Il controllo non spegne CAN, discovery, heartbeat o Power. Nuovi piani e rollback sono già installati sotto lo stesso lock e incrementano revision; sono visibili al giro successivo1ms. Nessuna rimozione di servizi o nuova capacità. Le cancellazioni delle vecchie associazioni restano responsabilità di install_plan e topics_ready; non vengono trasferite qui. Non aggiornare can_epoch/can_next nel ritorno anticipato: il prossimo piano con sharing deve avere una prima verifica immediata attraverso revision cambiata. L’ordine delle letture di generazione cambia, ma erano già snapshot separati; resolve rilegge revision prima di modificare i binding. Confrontare con install/rollback/epoch change nei test.

## Rischi, risorse, verifica

Rischi: saltare una pulizia necessaria in assenza di shared, dereferenziare un piano riciclato o ritardare un nuovo piano. Verificare chiamanti di install_plan, topics_ready e test lifecycle; ritorno soltanto sotto predicato protetto, nessun accesso al piano dopo rilascio. Nessun nuovo heap/task/API/schema/SDK/WDT o timeout. Statica0B, frame massimo+32B, stack allocati invariati. DMA non sostituisce le verifiche software del protocollo.

Riferimento è l’ultima variante mantenuta con diagnosticaCPU ON, B singola240MHz/EMPTY/nopeer e stessa SDKconfig. Build/audit prima diOTA; un caricamento e60s fisici con riscaldamento dichiarato. Se Core0 non migliora oltre1punto o Core1 peggiora oltre1punto, RAM cresce o compare un’anomalia, ripristinare il riferimento sulla stessa connessione e conservare il fallimento. Dopo beneficio misurato: test topology/apply/discovery/clock normali e sanitizzati, rollback e concorrenza pertinenti. Nessuna qualifica di rete sotto carico o dichiarazione ticket chiuso; consolidamento, diagnosticaOFF e readback finale separati.
