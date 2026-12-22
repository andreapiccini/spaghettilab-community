# R2: finalizzazione aggiornamenti senza affamare il worker

Esperimento defaultOFF, piano DEC-R2-FINALIZE-BACKGROUND. Durante la verifica SDK
il task hal_fw di priorità3 impediva al worker Runtime2 di rispettare il suo
heartbeat500ms; i due restore dalla variante safepoints hanno fallito FirmwareEnd.
Archivio22/boot311 registra service_late e poi SYS_WATCHDOG/PART_RUNTIME.
Non attribuire questo problema al timer hardware né aumentare il watchdog.

La variante1faafe porta soltanto hal_fw a priorità1. Stessi stack4096B,
core0, lease, annullamento, verificaSDK e limite30s. Delta0RAM/IRAM,4Btesto,
frame invariati. Outgoing OTA ordinaria verso riferimento25d53 completata:
FirmwareEnd5,952429s,91,20s trasferimento complessivo,SDK confermata boot317;
archivio22 preservato. I precedenti timeout restano fallimenti, non restore.
Il recupero manuale precedente tramite otatool non vale come prova OTA ordinaria.

Separatamente tre aperture USB native standard DTR=True/RTS=True hanno mantenuto
boot317 e archivio22 invariati. Le precedenti aperture False/False avevano prodotto
reset USB_UART_CHIP_RESET; questa verifica vale per questo banco/driver, non per
ogni piattaforma. Selezionare solo303a:1001/seriale1C:29:04:C2:15:24 e verificare
UID30962499065124; l’altro adattatore è la camera diClaude e resta escluso.

Il controllo timer dello stesso profilo con True/True è1faafe/boot318, riportato
nelle prove first-step. La successiva variante indicebus non ha eliminato il
ritardo raro, quindi il confronto first-step usa indiceOFF. Nessuna promozione
R2/prodotto/main/tag o chiusura del collaudo OTA completo.
Solo JSON strutturati: nessun dump privato di memoria/flash/USB o binario incluso.
