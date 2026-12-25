# DEC-OTA-INVALID-ERROR-20261225 — piano prima del codice

Ticket FW-NEG-01: nel rifiuto fisico del24dicembre l'immagine invalida veniva
respinta ma risultava HAL_IO, non FW_INVALID_IMAGE. Il sorgenteSDK5.5.4
esp_ota_ops.c::esp_ota_set_boot_partition restituisce ESP_ERR_OTA_VALIDATE_FAILED
quando image_validate fallisce, prima di selezionare la partizione.

Tradurre **soltanto** quel risultato in FW_INVALID_IMAGE nel backendstorage
esistente. Successo invariato; ogni altro errore rimaneHAL_IO. Nessun controllo
SDK saltato, nessun formato/ID/chiave/eFuse/timeout/partizione cambiato. Contratto
pubblico precisato: immagine rifiutata dalla verificaSDK è immagine invalida,
non errore generico di I/O. RAM statica/heap0, stack marginale un codiceSDK.
Autorizzazione: delega esplicita corrente a risolvere i collaudi singola scheda,
con modifiche ragionate/documentate senza perdita di funzioni o protezioni.

Verifica: buildSDK, regressioniwriter/firmware pertinenti e prova fisica512B
non immagine con SHA/CRC trasporto corretti: FW_INVALID_IMAGE, nessunboot/crash,
lease rilasciato, righe isolate, archivio conservato. Subito dopo normaleOTA
valida, verifica e confermaSDK; lo slot inattivo temporaneamente invalido non
va selezionato né corretto con scrittureflash dirette. Ripristino del solo mapping
se fallisce; conservare l'esito originale24dicembre come FALLITO storico.
