# Sonda diagnostica del detentore del mutex bus

Sola diagnosi reale autorizzata dall'utente, non modifica architetturale funzionale: riusa l'osservatore di un solo mutex già esistente, con lo stesso schema/dati/budget/strumentazione atomica e hook HAL. Selettore privato di banco BUS_LOCK_WITNESS, OFF di default, subordinato alla sondaROW_LOCK esistente. All'avvio registra esclusivamente il mutexbus anziché quellorighe. Nessuna nuova API, nuovo task, buffer/coda o lock; nessuna modifica alle acquisizioni o rilascio del mutex e nessuna esclusione di servizi. Restano proprietà/durata dati e stati normali. L'originale osservatore righe è immutato con selettoreOFF.

Scopo: correlare sulla stessa scadenza attesa inpublish_at e detentore/releasePC/core/contesto, anziché dedurre il detentore da max indipendenti. La precedente guardiaqualità ha peggiorato la media(50,819 vs40,530µs) ed è ripristinata: non tenerla come correzione.

Prova60s, due radioREADY ebytecode originale. Dump delle sole sonde dopoStop/Delete/radioOFF. JTAGsolo dopo misura; successivaOTA normale/avvio pulito obbligatori per ripristinarewatchdog. Non chiamare questa prova prestazioneproduttiva: tutte le sonde alterano il carico. Artefatti congelati e sorgenti prima/dopo separati. Nessun erase/eFuse/tag/push.

Dopo il congelamento diagnostico ripristinare i tre file originali; questo selettore non è una modifica da promuovere. Una correzione che cambia contratti o sincronizzazione richiederà piano concreto e conferma prima del codice.
