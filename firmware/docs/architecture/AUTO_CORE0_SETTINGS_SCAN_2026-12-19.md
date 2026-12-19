# DEC-CORE0-SETTINGS-SCAN-20261219 — piano della sessione autonoma

Delega temporaneaCPU/RAM confermata dall’utente anche dopo la domanda sui core; nessuna interruzione esplicita. Applicare solo dopo selezione/ripristino della varianteTOPOLOGY-IDLE. SET-01/CTX-01: manutenzione Comm delle notifiche settings_changed. Fonti: interno_15_avvio_impostazioni, dati_4_salvataggio, dati_9_tabelle_sistema, contesti_esecuzione, header/implementazione Settings, chiamanti Comm e test/settings.

## Stato e modifica

settings_comm_round controlla una per una le19chiavi generate, ciascuna con cache_lock/unlock, anche senza dirty. CapacitàMAX_SETTINGS32. In settings.c soltanto, acquisire cache_lock una volta prima del ciclo. Per ogni dirty: azzerare il flag come prima, rilasciare il mutex, codificare/pubblicare sul Bus, riacquisire. Su errore ripristinare dirty, rilasciare e ritornare lo stesso errore. A fine ciclo rilasciare. Nessun callback, Bus, NVS o diagnostica sotto il mutex. Non creare snapshot differiti dei flag: rivalutare ogni elemento nello stesso ordine; callback possono leggere/scrivere la stessa chiave, una successiva o una già visitata.

A vuoto19coppie diventano1; a32chiavi massimo32controlli di byte nella singola sezione. Con tutte le19dirty20coppie invece19: costo dichiarato da qualificare. Nessuna nuova cache/membership, nessuna nuova RAMstatica/heap/coda/task/API/formato o soglia. SDK/WDT immutati; frame al massimo+32B, stack allocati invariati. Notifiche coalescenti, persistenza prima del dirty, retry/errori, proprietari autorizzati e cadenzaComm10ms invariati.

## Rischi e verifica

Rischi: callback sotto lock/deadlock, dirty sovrascritto dopo scrittura rientrante, perdita di retry. Leggere bus_publish e SystemAction/WakeHook; pubblicazione sempre fuori mutex e ripristino errore sempre sotto. Test reentrante: notification della prima chiave scrive se stessa e una successiva; successiva notificata nello stesso giro, prima nuovamente al giro dopo, letture coerenti. Conservare casi factory/calibrazione/permessi e test concorrenti pertinenti.

StessaB/USB sola240MHz/EMPTY/nopeer/CPUON/CANOFF eSDKconfig byteidentico. Un candidato, auditprimaOTA e60s fisici con riscaldamento dichiarato; riferimento più recente mantenuto riusato. FiltroCore0 oltre1punto, Core1 non peggiora oltre1punto, RAMstatica non cresce e nessuna nuova anomalia. Se non passa: ripristinare riferimento già disponibile, conservare esito e rimuovere il solo candidato dal sorgente. Dopo beneficio: testsettings/flow/Bus normali e sanitizzati e caso rientrante significativo; controlli host di correttezza, non misureCPUsimulate. Nessuna prova fisica di nuove impostazioni che alterano hardware/alimentazione; eventuale cambiamento benignoFlow solo con lettura/restore del valore originale e piano separato prima dell’esecuzione. Rete/soak/carico pieno, readbackSDK e diagnosticaOFF al consolidamento, nessun ticket chiuso.

DMA non può sostituire i mutex di una cache software; prima si riduce il lavoro amministrativo ripetuto senza ridurre funzioni o frequenze. Nessuna promessa del costoCPU della funzione prima del confronto fisico.

## Prova fisica funzionale circoscritta dopo beneficio

Dopo il minutoCPU, mantenere la stessaUSB e verificare UID/EMPTY/16righe isolate. Leggere e conservare byte esatti del BOARD_NAME0x0001; sottoscrivere eventoSETTINGS_CHANGED0x000D e scrivere temporaneamente il nomeASCII CPU-bench. Verificare rispostaOK, ReadSetting byte-identico e notifica evento con idchiave1, poi nel finally ripristinare il nome originale e verificarne lettura/notifica. Zero cambi a LED, calibrazione, alimentazione, limiti, radio, programmi o rete. Se interruzione, conservare il valore originale nel manifest e segnare ripristino aperto, senza dichiarare successo. Nessun reset richiesto per questo controllo; non è prova di persistenza attraverso riavvio. La mutazione benigna è parte del perimetro di questa sessione autorizzata, non delle misureCPU che precedono. Il codice non aggiunge una funzione al prodotto o una diagnostica permanente.
