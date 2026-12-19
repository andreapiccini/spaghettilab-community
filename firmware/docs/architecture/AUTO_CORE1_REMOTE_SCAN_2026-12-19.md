# DEC-CORE1-REMOTE-SCAN-20261219

Piano registrato prima di implementare, nella delega temporanea CPU/RAM attiva. Dopo decisione del terzo giro CANapp e riepilogo Core0, primo intervento Core1. Requisito DEV-04, D35/D36, interno_8_registro_dispositivi e registro_3_richieste: Runtime resta unico proprietario di ammissioni/completamenti; identità, epoch/generazione, replay, timeout100ms e tentativi invariati.

## Intervento e impatto

Runtime chiama device_registry_round due volte per giro. remote.c controlla8 inbox e8 outgoing, prendendo/rilasciando registry.lock anche per ciascuno slot vuoto e copiandolo prima di verificarlo. Proposta: acquisire una volta prima di ciascuno dei due cicli; saltare slot vuoti sotto lo stesso lock prima della copia. Per ogni slot attivo copiare, rilasciare per il resolver e riacquisire per le rivalidazioni originali, poi mantenere il lock attraverso i successivi slot vuoti. Rilasciare una volta alla fine del ciclo. Nessun resolver/callback trasferito sotto lock; chiamate originariamente protette restano protette. Nessuna snapshot persistente o maschera: ogni slot viene letto al suo turno.

Cambia la durata del lock solo attraverso al massimo8 verifiche vuote consecutive, senza I/O o attese aggiunte; impatto architetturale circoscritto alla scansione privata. Nessuna nuova API, heap/statica, task, coda, capacità, periodo o formato. Nessuna modifica al terzo ciclo32device, refresh_nodes, azioni remote, dedup/cache o Safety. sizeof strutture invariato, frame entro+32B, stack allocati invariati. Alternativa maschera esclusa per evitare stato ridondante e corse aggiuntive; nessuna riduzione della frequenza Runtime.

## Misura, verifiche e recupero

Riferimento: ultimo candidato Core0 ON mantenuto con regressioni; prima del flash registrare hash/config/flag e dati baseline esatti. B USB singola/nopeer/EMPTY/240MHz, CPU/RX_COMPARE/COMM_PROFILE ON e CAN_PROFILE OFF, livelli32INFO. Una OTA con conferma e60s fisici; richiedere Core1 oltre1punto migliore, media>=0,5punti migliore, Core0 non peggiore di oltre1punto e nessuna nuova anomalia. Audit MCU prima di flash. Se non supera, ripristino OTA confermato del riferimento e revert solo remote.c, conservando fallimento. Nessun flash cieco dopo timeout.

Dopo beneficio: remote_commands/device_registry normali e ASan/UBSan, remote/registry/health concorrenti sanitizzati e CAN pertinente. Aggiungere caso resolver rientrante che annulla/reimpiega generazione: nessun comando o completamento vecchio deve sopravvivere; il resolver deve poter usare API registry senza deadlock. Sono regressioni di correttezza, non misure CPU simulate. Prova fisica single-board non qualifica rete attiva o worstcase. DefaultOFF dell’insieme da verificare prima di selezione definitiva; CPU<5%,106ticket e prove fisiche aperte invariati.
