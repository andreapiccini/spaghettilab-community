# Manutenzione della finalizzazione OTA

DEC-OTA-FINALIZE-20261216 approvata dall’utente il16 dicembre2026 («si procedi» alla richiesta esplicita sul piano pubblicato). Implementazione candidata, ancora da validare integralmente e sulla scheda. [Decisione e piano](../docs/architecture/PROPOSED_OTA_FINALIZATION.md). Ticket FW-01/02/04, HAL-10, HLT-01; D51 integrità, D79 rollback e D83 contesti.

## Proprietà e confini

Comm conserva barriera di aggiornamento, FirmwareWriter e piano. firmware_proof_encode controlla candidato verificato, slot inattivo e assenza di trial, poi codifica lo stesso record FWC1 di48B. Il HAL copia il record prima di ammettere il lavoro: nessun puntatore a stack o immagine trasferito. Il worker persiste quel record e seleziona il trial con esp_ota_set_boot_partition, conservando tutti i controlli SDK.

platform/storage_core/finalize.inc è il motore privato di proprietà incluso dai backend; non contiene SDK né callback applicative. ESP usa hal_boot_finalize_esp32s3.c: un worker persistente e pigro,4096B/priorità3/core0, budget totale aggiuntivo5KiB. SIM usa lo stesso motore e completa al poll con ritardo controllabile: modella proprietà/esiti, non timing FreeRTOS. La selezione sincrona HAL è serializzata con il lavoro asincrono.

Stati interni: IDLE → RESERVED → RUNNING → EXECUTING → DONE → POLL → IDLE. SYNC riserva la selezione sincrona. Le pubblicazioni atomiche trasferiscono proprietà; nessuna attesa SDK sotto lock. Un solo token corrente; un risultato consumabile una volta; token obsoleti non consumano il risultato; nessun nuovo job prima del consumo. Lo stato EXECUTING impedisce esecuzioni doppie. Il worker non viene cancellato o ricreato fra aggiornamenti.

## Cancellazione e tempi

Prima dell’ammissione il vecchio percorso annulla per disconnessione o nuovo Hello. Dopo l’ammissione FW_FINALIZE mantiene la barriera fino all’esito o al riavvio controllato; non chiamare firmware_writer_cancel né liberare il descrittore mentre SDK può ancora scrivere. committed diventa vero soltanto dopo esito positivo SDK. Risposta inviata solo all’epoch originale ancora corrente; sessioni nuove leggono la versione dopo il riavvio. Il riavvio conserva il ritardo di almeno100ms e lo svuotamento dell’uscita applicabile.

La finalizzazione locale ha30s da FirmwareEnd, comprendendo readback e selezione; il ricevitore CAN avvia gli stessi30s al completamento del file. Il trasferimento remoto del master conserva la scadenza15min già esistente: non è parte del lavoro locale di finalizzazione. Se il piano include peer remoti, dopo la verifica locale quella scadenza continua nel master; quando il master autorizza infine il proprio slot inizia la sua finestra locale30s. Non applicare30s all’intero aggiornamento di una rete.

Prima dell’ammissione una scadenza annulla senza selezionare. Dopo l’ammissione una scadenza o un fault impongono il percorso esistente di riavvio con inibizione delle uscite; non inviare un falso fallimento che garantisca assenza di selezione. Esito host indeterminato: riconnettere esplicitamente e verificare versione/avviso di boot. Nessun feed artificiale, watchdog allargato o retry nascosto.

## Regole per modifiche future

Preservare record48B/NVS0x0053, rollback SDK, verifiche SHA trasporto/readback/SDK, fallback e protezioni. Non trasferire al HAL responsabilità del middleware. Qualunque nuova coda, worker, stack, timeout o confine di annullamento richiede un altro piano approvato. Errori di creazione precedono effetti NVS; errore NVS impedisce la selezione. SDK può fallire dopo aver persistito FWC1: la prova richiede comunque slot in esecuzione, avvio sano e SHA riletta; il solo record non certifica un aggiornamento.

Test: storage_finalize include il vero worker target con RTOS/SDK modellati; firmware_usb usa framing, dispatch, barriera, contesti e heartbeat reali nel simulatore. Conservare casi lenti oltre2s, epoch/disconnessione, creazione fallita e deadline con safety reset. Eseguire anche proof/target/master/network, tutte le suite e sanitizzatori, profili board/bench/demo/usb_echo, audit IRAM/immagine, CI e banco. Verificare RAM effettiva e margine stack del worker durante SDK, senza considerare la diagnostica sotto debugger una prova di latenza.

La nuova versione deve avviarsi e confermarsi realmente prima di provare l’immagine bloccata. Non chiudere FW-01/02/04 con soli test host o con un trasferimento ricevuto interamente. Conservare fallimenti e snapshot storici, slot/backup coerenti e registri; nessun erase generale o eFuse.
