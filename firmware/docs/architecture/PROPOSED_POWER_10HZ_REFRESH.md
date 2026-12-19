# DEC-POWER-10HZ-REFRESH-20261219 — eccezione approvata

Il19 dicembre2026 l'utente conferma «Approvo l’eccezione» alla domanda concreta:
una misura aggiuntiva quando cambia la tensione, acquisita dopo il cambio,
verifica entro10ms e spegnimento in caso di errore; due funzioni interne tra
Power e gestore righe, nessun task/coda nuovo, al massimo32B statici aggiuntivi.
A regime restano10 letture/s. Questa approvazione integra
[DEC-POWER-10HZ](PROPOSED_POWER_10HZ.md); non approva la diagnostica CPU R2.

## Problema e requisiti

ROW-04 usa5ms spento,5ms dopo selezione,poi10ms per verificare la tensione.
La sola acquisizione100ms lasciava lo snapshot precedente al cambio: prove
ROW-04 fallite nel candidato08b8933, mai installato. Allargare il vecchio
snapshot a150ms non costituisce una verifica della nuova tensione.

## Contratto, proprietà e file

`power_request_refresh(not_before_us)` ammette una richiesta monouso e
coalescente; rifiuta un riferimento futuro. Non effettua I2C dal chiamante.
Il contesto Safety è l'unico che avvia la coppia, dopo il terminale di ogni
trasferimento già ammesso: nessun riuso anticipato di buffer/token. La richiesta
può anticipare il prossimo periodo solo una volta; errore di ammissione/lettura
mantiene il retry ordinario100ms, nessuna raffica di tentativi. Avviso sulla
coda Safety esistente; se piena, resta il timer10ms come recupero e la verifica
può fallire chiusa entro la sua scadenza, mai essere promossa per questo.

`power_last_reading_after(not_before_us, out)` richiede sia la normale validità
150ms sia l'inizio dell'acquisizione della tensione al/dopo riferimento. Il
solo timestamp del completamento non basta: una coppia già in corso al cambio
non deve certificare la nuova tensione. Inizio della coppia pubblicata e singola
richiesta restano privati Power, protetti dal lock esistente. `PowerReading`,
protocolli, topic e dati persistenti non cambiano layout.

Il gestore delle righe, dopo abilitazione VPORT, richiede il refresh usando
`enabled_at` e alla scadenza10ms richiede lo snapshot successivo. Restano le
soglie95–105%, abilitazione reale verificata e spegnimento su errore.
File: `middleware/power/power.c`, header `power.h`,
`middleware/row_manager/row_manager.c`, test Power/ROW-04/Safety/chiamanti.
Nessun accesso al bus fuori da Safety, nuovo SDK, task, heap, coda o capacità.
Budget statico aggiuntivo massimo32B rispetto al candidato10Hz08b8933;
misurare il layout compilato. Stack richiesti e watchdog invariati.

La gestione su evento delle impostazioni di corrente e del rollback usa
anch'essa l'avviso sulla coda già esistente, nel servizio delle richieste
previsto dal piano10Hz: non cambia persistenza/soglie o i limiti dei collaudi.

## Alternative e rischi

Esclusi: promuovere una vecchia lettura, aumentare la scadenza10ms per ottenere
un passaggio, mantenere il polling veloce sempre, leggere l'I2C da Runtime,
cancellare un job ancora posseduto dalla HAL. Una richiesta aggiuntiva è
ammessa solo per il cambio tensione; non diventa un comando Flow generico.
Con bus occupato/guasto il cambio può fallire: conservare il fail-closed.
Non attribuire alle protezioni fisiche esiti dei soli test SIM.

## Verifiche e ripristino

Provare ritardo/coppia iniziata prima del cambio, errore sensore, richieste
ripetute coalescenti, coda avvisi piena, nessuna raffica, validità150ms e coppia
3ms. ROW-04 deve conservare le prove5+5+10ms, tensione sbagliata, errore di
commit e cancellazione. Ripetere suite completa normale/sanitizzata e nativa,
profili SDK interessati, layout e IRAM, poi confronto fisico600s+60s con
contatori diagnostici OFF. Conservare fallimenti e sorgente/hash immagine.
Baseline343 resta installata fino al superamento delle verifiche. Ripristino
previsto dal piano principale; nessuna modifica alle protezioni OTA.


## Ordine delle prove aggiornato dall'utente il19 dicembre2026

L'utente richiede esplicitamente, per valutare un miglioramento, di modificare, compilare, caricare sulla scheda e misurare prima, rimandando le simulazioni e l'integrazione definitiva a quando l'utilità è dimostrata. Questo aggiornamento supera l'ordine originario delle verifiche sopra, senza cambiare contratti, soglie, SDK, watchdog, limiti OTA o regole di approvazione architetturale. La prova fisica è un esperimento a programma vuoto/righe isolate, non accettazione definitiva. Suite normale156/156 già passata; sanitizzata interrotta su richiesta, native non iniziate. Preservare questi stati senza promuovere i controlli incompleti.
