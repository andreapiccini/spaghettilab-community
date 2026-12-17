# DEC-FW-READBACK-MMAP-20261217 — revisione approvata

**Stato: approvata il17 dicembre2026; implementazione e verifiche in corso.** Dopo il piano pubblicato e la spiegazione breve l’utente conferma «procedi». Il consenso riguarda esattamente questa strategia e i suoi gate; nessuna altra modifica architetturale. Le sezioni seguenti conservano il piano presentato. [Rapporto delle prove](../../tools/OTA_FINALIZATION_2026-12-17.md).

## Problema dimostrato e obiettivo

Il candidato riceve tutti2812 blocchi dell’immagine sana1439648B. Anche senza debugger il client termina l’attesa normale30s e la successiva sola osservazione riceve il Result HAL_TIMEOUT0x0F04. Una raccolta diagnostica separata al punto di annullamento trova FW_VERIFY, writer VERIFYING,1245184B riletti su1439648B (circa86.5%), worker non creato e nessun job ammesso. La scadenza precede quindi la selezione SDK in questo caso. Non è una misura del costo esclusivo di ogni funzione; non conclude che il worker abbia superato il proprio collaudo.

La verifica corrente rilegge al massimo4096B per giro con scratch256B, effettuando fino a16 chiamate HAL/SDK di lettura per giro. Lo scopo è rendere efficiente quella rilettura mantenendo il limite30s e le verifiche di integrità, prima di qualificare realmente il worker e il rollback. Nessuna promessa di successo prima del banco.

Ticket: FW-01, FW-03/04 per il writer condiviso, HAL-10, HLT-01/02; decisioni D51 integrità, D59 risorse e D79 rollback. Fonti storiche: `reference/09_meccanismi/firmware_1_slot.md`, `firmware_2_passi.md`, `reference/11_implementazione/contesti_esecuzione.md` e backlog E11/E1. Le fonti storiche restano intatte; la revisione approvata va registrata nelle pagine correnti.

## Modifica precisa proposta

Solo il percorso di verifica di `middleware/firmware_update/firmware_writer.c`: ottenere la vista in sola lettura della partizione inattiva attraverso **hal_storage_map già esistente**, verificare puntatore e dimensione restituiti e leggere da quella vista i dati da sottoporre a SHA-256.

Conservare scratch256B, budget massimo4096B per chiamata e hash separati dei byte ricevuti e dei byte memorizzati. Per ogni blocco copiare nella stessa scratch256B dalla vista flash e aggiornare lo stesso SHA. Nessuna copia dell’intera immagine in RAM; nessuna modifica a dimensioni massime o a buffer/catture/programmi.

Usare una vista locale al singolo giro, **senza aggiungere un puntatore persistente a FirmwareWriter o copiarlo nel master**. Richiedere la mappatura nel giro di verifica; il backend già sostituisce la precedente mappatura della stessa partizione. Dopo scrittura si usa sempre una mappatura fresca, come richiede il contratto HAL. La vista non esce dal giro; nessun altro contesto deve usarla o conservarla. Fallimento mappa, puntatore nullo, dimensione insufficiente o incongruenza degli offset fanno fallire la verifica prima dell’ammissione del job e della selezione dello slot.

Conservare cancellazione per epoch/disconnessione prima dell’ammissione, barriera Runtime/Hi-Z, protezione del fallback, formato FWC1 e ordine record→selezione SDK. Il worker già approvato riceve soltanto il record opaco dopo la verifica completata; nessun SDK sopra HAL o callback verso il middleware. Conferma e rollback restano quelli SDK, con verifica SDK completa.

## Risorse e compatibilità

Nessun nuovo task, coda o API HAL, nessuna variazione a priorità, affinità e stack. Le cinque applicazioni, System/LED3, Safety5, I2C4 e Runtime/core1 restano nel perimetro approvato. Campionamento1ms, freschezza3ms, watchdog1s, heartbeat Comm2s, timeout Flow3s e finestra finale30s conservati. I trasferimenti CAN mantengono i budget esistenti; il writer comune cambia soltanto la modalità di rilettura.

Impatto da qualificare: uso della mappatura cache/MMU per la partizione firmware inattiva, fino a1536KiB virtuali; sul profilo64KiB/page sono24 pagine. Questo non è un buffer RAM di1536KiB. Il backend conserva già una sola mappatura per partizione e sostituisce quella precedente. Vanno misurati handle/metadati e disponibilità MMU insieme alle risorse del worker. **Budget totale aggiuntivo interno massimo5KiB conservato**, includendo eventuale metadata aggiuntivo di questa strategia; nessuna riduzione di altre risorse per farlo rientrare. Se non basta o serve un’altra API/lifetime, fermarsi per un nuovo piano.

Nessuna migrazione di programmi, NVS, protocolli o partizioni. Rischi concreti: vista obsoleta dopo scrittura, offset/puntatori fuori intervallo, indisponibilità MMU/heap e interferenza con altre mappature o con la verifica SDK. Validare il contratto effettivo del backend e le relative durate; non aggirare gli errori o sostituire la rilettura con il buffer ricevuto.

## Alternative e criterio di arresto

- Mantenere le letture SDK piccole conserva il guasto appena riprodotto sul profilo attuale.
- Aumentare il budget temporale del prodotto richiederebbe un altro contratto; non è questa proposta.
- Scratch più grande o nuovo worker per la SHA introdurrebbero altri buffer/stack/contesti; non inclusi.
- Cambiare priorità o giri di Comm amplierebbe l’impatto su tutti i servizi; non incluso.

La proposta usa una funzione HAL presente per ridurre le letture ripetute, preservando lavoro incrementale e sicurezza. Se non risolve il vincolo misurato, non aggiungere altre ottimizzazioni o soglie autonomamente.

## Verifiche prima della promozione

Test sul writer reale per corruzione dei dati memorizzati, hash di trasporto e readback indipendenti, bounds, mapping rifiutato, puntatore/dimensioni invalidi, rimappatura dopo scrittura o candidato precedente, cancellazione e successivi tentativi. Conservare tutti i casi USB, CAN/master/target/proof e di fallback; verificare che la vista non venga usata dopo il giro o prima della completa ricezione.

SIM e sanitizzatori completi, tutte le suite concorrenti normali/sanitizzate, quattro profili SDK5.5.4, configurazioni confrontate, audit IRAM/immagini e trasferimento degli artefatti, CI del candidato. Non riclassificare come verdi i fallimenti precedenti. Il banco PC usa la scala temporale esistente descritta nella sua guida, senza cambiare tempi firmware.

Poi MCU:600s senza debugger, immagini complete con hash, misura separata di MMU/allocazioni e stack del worker, OTA sana intera senza debugger entro il contratto esistente, nuova versione realmente avviata/confermata e persistente al riavvio. Solo dopo, avvio deliberatamente bloccato, rollback automatico e FW_BOOT_FAILED. Ripristino del profilo completo e60s finali senza debugger con righe libere, programma fermo e registri coerenti. I dati grezzi privati non vanno pubblicati.

Nessuna riga fisica o ticket chiuso prima delle rispettive prove. CPU sotto5%, CAN fisico, misure elettriche, radio e matrice restano fuori da questa singola correzione.

## Recupero

Preservare backup e calibrazioni/NVS/archivi. Il candidato completo6c43bd9c è installato nello slot0; verificarne comunque journal e identità prima di ogni scrittura. La vecchia immagine e il backup privato aggiornato sono conservati. Usare OTA soltanto con stato sano e confermato; se necessario ROM/JTAG con immagine nota e selezione coerente, senza cancellazione generale né eFuse. Rimuovere i breakpoint e ripristinare il normale avvio SDK prima delle prove di qualificazione.

**Conferma richiesta:** autorizzare questa sola strategia di rilettura tramite HAL map, i suoi limiti/durate e le verifiche sopra. Fino alla conferma non cambiare il codice.
