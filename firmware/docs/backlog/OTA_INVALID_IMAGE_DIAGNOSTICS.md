> **Checkpoint 25 dicembre:** [stato e ripresa](../../tools/RESUME_2026-12-25.md), [prove](../../tools/DIGITAL_CAPTURE_2026-12-25.md). Profilo `v1-candidate`, Wi-Fi priorità 3, PSRAM 80 MHz e hint Runtime righe. Prevale sui NEXT storici; leggere i criteri temporali e di riconnessione ancora aperti. Nessun tag/release e nessuna chiusura indistinta dei criteri originali.

## Esito 25 dicembre — contratto FW-NEG-01 verificato

Il singolo chiarimento è implementato e verificato sul R19: solo `ESP_ERR_OTA_VALIDATE_FAILED` diventa `FW_INVALID_IMAGE` (0x0e01); altri errori restano HAL_IO. Due negativi fisici (contenuto invalido con trasporto valido e hardware errato) e successiva OTA ordinaria/conferma SDK superati. Il vecchio fallimento rimane sotto come evidenza originale. Non chiude tutti i criteri FW-01/FW-02: errore fisico di scrittura e perdita di alimentazione non iniettati. [Prove](../../tools/DIGITAL_CAPTURE_2026-12-25.md).

# FW-NEG-01 — Diagnostica del rifiuto di un'immagine OTA non valida

Stato: **APERTO, chiarimento del contratto**, collegato a FW-01/FW-02; non sostituisce i criteri originali. Osservazione fisica24dicembre2026, immagine4b09220c e sorgente6fcab42.

Il test invia normalmente512B (sequenza00..ff ripetuta) con SHA/CRC di trasporto corretti: il contenuto non è un'immagineESP valida. Il dispositivo risponde a FirmwareEnd con **HAL_IO0x0f08**, mentre lo script preparato attendevaFW_INVALID_IMAGE0x0e01. Lo script quindi fallisce; non convertirne retroattivamente l'esito inPASS. Hardware errato è invece rifiutato conFW_HARDWARE_MISMATCH0x0e04.

La verifica successiva di sola lettura trova VMferma,16righe isolate, radioOFF, boot446/crash0 e archivio27/427 conservati. La modalitàUPDATING osservata subito dopo la risposta termina normalmente; non risulta un blocco persistente o l'avvio del contenuto invalido.

`platform/esp32s3/hal_storage_esp32s3.c::storage_boot_select_private` traduce ogni errore di `esp_ota_set_boot_partition` inHAL_IO. Questa mappatura spiega perché un rifiuto SDK può apparire come errore generico; non dimostra quale codiceSDK sia stato restituito nel tentativo, non registrato separatamente. Nessuna verificaSDK è stata saltata e nessuna modifica applicata.

Da concordare prima dell'implementazione: mantenere l'erroreHALgenerico documentato oppure distinguere immagine non valida dagli errori reali di memorizzazione/selezione. Il cambiamento della semantica pubblica degli errori richiede piano e approvazione secondoAGENTS.md. Non estendere il caso a prove di chiavi/eFuse.

Accettazione: rifiuto prima della selezione di boot, firmware precedente operativo, rilascio del lease di aggiornamento, righe isolate, nessun riavvio/crash, archivio conservato, errore coerente con il contratto deciso. Successivo aggiornamento valido attraverso i normali controlli e confermaSDK. Conservare il tentativo originale e la prova di recupero; ripristinare il contenuto valido dello slot inattivo con normaleOTA, senza scritture dirette o cambi di boot forzati.

Evidenze: [campagna singola scheda](../../tools/SINGLE_BOARD_FOLLOWUP_2026-12-24.md).
