# DEC-CORE0-PHASE-TIMING-R3-20261219

Sessione CPU/RAM ancora autorizzata automaticamente fino a interruzione esplicita. R2: Core0 56,8272→54,7417%, Core1 37,6685→39,0258%; dati integri ma costoCore1 oltre il criterio1punto. R2 rimane non qualificata e0aa è ripristinato; nessun filtro precedente viene riscritto per farla passare. Il diverso comportamento dei due core non prova una specifica causa di cache/concorrenza.

## Nuovo disegno del confronto

Per distinguere l’attivazione della sonda da ciò che differisce fra due binari, caricare una sola immagineR3 e misurare60s con la sonda ferma e60s con la sonda attiva, nella stessa accensione, stessoUID e stessi observerCPU/RAM. Struttura/stack/posizioni del codice sono comuni alle due fasi. Questo misura il costo incrementale di campionare ed emettere i record; controllo di abilitazione, memoria e layout comuni sono esclusi da quella differenza. Riportare separatamente lo scarto complessivo rispetto al riferimento0aa, senza chiamarlo risparmio di prodotto o dimostrazione di una causa hardware.

Solo la sonda viene comandata dal livello dei logCAN: INFO/DEBUG la abilita, WARNING la ferma. Salvare prima i32byte originali di LOG_LEVELS0x0030 in un manifest. Tramite l’esistenteSetLogLevels cambiare soltanto LOG_SOURCE_CAN_BRIDGE12 aWARNING1 per la prima fase; conservare ERROR/WARNING e gli altri31livelli. Ripristinare la tabella originale prima della faseattiva e verificarla nuovamente nel finally su ogni esito. Se l’originaleCAN non èINFO/DEBUG fermarsi prima di scrivere. Nessuna modifica elettrica, CAN, frequenza, capacità, firmwareutente o schemaFlow; l’eventuale soppressione di altri logINFO/DEBUG dello stesso sorgente è temporanea, esplicita e va contata come limite del confronto.

A ciascun confine usare identici Hello/subscriptions/riscaldamento, escludendo scritturaNVS e transizioni dal minuto attivo. Un solohandleUSB; entrambi i minuti devono avere boot_count invariato, stessa immagine e statoEMPTY/Idle/16righe isolate. Fonte4/5/16 degli observerCPU resta almenoINFO. Se USB si interrompe, conservare byteoriginali e segnare ripristino aperto: non dichiarare successo né ripetereflash alla cieca.

## Modifiche minime

Nel solo flagCPUdiagnostic: aggiungere a diagnostics una lettura del livello con lock esistente, diagnostics_profile_level(source,LogLevel*out). API temporanea dichiarata/definita soltanto con quel flag; source mapping come setter, output scritto solo suOK, NULL→SYS_INVALID_VALUE, logger non inizializzato→HAL_INVALID_PARAM. È un accesso in lettura alla tabella corrente, senzaNVS/allocazioni e senza dipendenze nuove: can_bridge dipende già da diagnostics. Con OFF getter e chiamanti non esistono.

Il bridge legge il livello soltanto al confine di campionamento1/128, fuoriBridgeLock. Un byteenabled usa il padding della struttura48B; sul cambioenabled azzera solo i contatori diagnostici, conserva sequenza e riallinea l’inizio della finestra. Quando disabilitato tutte le funzioniCAN continuano nel percorso originale; niente misurewall o report. Al riavvio del campionamento la finestra parte da quel momento e non include il minuto fermo. Restano sommeuint32 saturanti, timestampuint64 e recordRATE128 esplicito, solo gruppo1. Nessun nuovo heap/task/coda/timer/stato persistente oltre alla tabellalog temporaneamente salvata/ripristinata dal banco.

File: can_bridge.c, diagnostics.c/include/diagnostics.h, controller/decoder di banco. Nessun cambiamento aSDK/WDT/assertion o API operative. StaticaON48–64B rispetto0aa,0B aggiuntiviOFF; frameesistenti massimo+32B, nuovi helper massimo96B e incremento annidato massimo160B, stackallocati invariati. Prima del flash verificare questo audit, configurazioneSDK identica, immagine/ISR, snapshot immutabile e contratto del getter.

## Criterio dichiarato prima della prova

Per R3 la qualificazione **intrinseca** richiede: aumentoattiva−ferma non oltre1punto per ciascun core, datiCPU completi in entrambe, gruppophase1/stride128 completo nella faseattiva e nessuna nuova finestra iniziata durante la faseferma, nessun errore/reset/perdita e tabellalogoriginale ripristinata. Confronto complessivo del binarioR3 contro0aa riportato separatamente, anche se peggiore; non usarlo come attestazione di miglioramento funzionale. Dati/limiti del controllo comune e lognonphase vanno conservati.

Se criterio/ripristino fallisce: riportare lo stato reale, ripristinare0aa soltanto con percorso sicuro e prova di stato, conservare il fallimento. Se passa: usareR3 soltanto nella sessione diagnostica per scegliere il prossimo percorso e confrontare candidati con la stessa strumentazione attiva. **Nessuna ottimizzazione funzionale entra senza riduzioneCPU misurata e verifiche pertinenti**; al consolidamento verificare anche la variante definitivaOFF contro un riferimentoOFF. SondaOFF al termine della sessione, senza trasformarla in un servizio permanente.

La rete fisica, pieno carico, tutte le funzioni, nuovaCI e riletturaSDK/journal restano aperti. I tempi campionati includono attese/IRQ/preemption e non sono CPU pura. Questo nuovo esperimento controllato non qualifica retroattivamenteR1 oR2.
