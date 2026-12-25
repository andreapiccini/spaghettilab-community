# R19: riprova algoritmo qualità esistente, senza stato nuovo

Classificazione: algoritmo locale equivalente già presente sotto SBB_EXPERIMENT_BUS_QUALITY_SCAN_INDEX, nessun nuovo contratto o stato; non attivare BUS_SUBSCRIPTION_INDEX(+1024B). Userautorizza provebrevi ecorrezioni compatibili. Il nuovo retryVM/HAL richiede invece approvazione delpiano specifico, non implementato.

La sondaRuntime-only split ora identifica albegindell'attesa il detentoreSystem/Core0, internal_bus_check_quality. Per la stessa scadenza24636662µs: Take0fallisce in2µs, fallback1816µs, VMready+2071µs/resume+2094µs. Detentore osservato albegin, release non correlata(flags11): non attribuire tuttoiltempoalpossesso o aCPUesclusiva. Sonda invasiva, niente performance normaleattestate.

Riprova l'algoritmoR18R2 esistente sulprofiloR19 normale: tuttiitopicinuso visitati tramiteindex_local/topic_count protetti dallo stesso mutex, stesso now/D28, poi ritorno0del notificatore sechanged[]vuoto. Con cambiamenti, IDENTICA scansione originale256iscrizioni/filtri. Stessi100ms,API/ownership/orderobserver/timestamp/FIFO/limiti/guasti/persistenza. RAMstatica0,nessunbuffer/task/heap/locknuovi; stackdelta≤32B,IRAMdelta≤128B. Non è la guardiaany_changed provata/scartata: quella continuava a scorrere256topic e dipendeva dalocaletransizione; questa usa l'indice giàesistente senza nuove cache.

StoricoR18R2 41,909µsvs40,228 emax1063: scartatoallora,noncancellarequelrisultato. Qui nuovaipotesicausale ebaselineR19 attuale41,397µs/max813(0oltre1ms) e40,938/max1331 con3scritture. Primaun60s originale/due radioREADY senzaobserver. Se beneficio nonchiaro o peggioramenti,nonadottare. Dopo beneficio,3scritture e qualità/filtri/eventi reali,poi eventuali regressioni pertinenti. Nessuna fontefrequenza o sogliaallargata.

Ripristino:R19 e76c50f7 normale,flagOFF. Tuttiisorgenti sonoidentici: si cambiasolo la selezionediunalgoritmoprivato giàsviluppato. CacheSDKmutable puòconservaredebug: configurare esplicitamente profilo normale, rimuovere BUS_LOCK_WITNESS prima dibuild. Nessunflashdalla cachecieca.
