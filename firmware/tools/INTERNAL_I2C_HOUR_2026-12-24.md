# Qualifica oraria I2C priorità6 — 24 dicembre2026

**NON SUPERATA / INCOMPLETA, nessuna adozione della priorità6.** [Screening e approvazione](INTERNAL_I2C_PRIORITY_2026-12-24.md). Una schedaUID30962499065124,solaUSB,senza sorgenti/carichi esterni. Sorgente1cc1668, candidataf3c74dbe35fd883987a5c939ddca338164bfef59b45bbb784d6b8bba656029ee. Nessuna soglia/clock/stack/capacità/altro task modificati. Non qualifica tutti i106ticket/256criteri o ilworstcase.

## Prova e risultato

DueVM conwait10/20ms econfigurazioneriga2INPUT; Wi-Fi station eBluetoothREADY;un soloFlowUSB. AlternanzaADC1000campioni/10kHz/100ms e digitale15000campioni/1MHz/15ms, una richiesta circa ogni5s. No debugger nella finestra. Powerpublish1Hz delimita timestamp pubblicazioni, non la freschezza fisica. ContatoriVM letti conpausaDebug soltanto altermine.

- Durata **456.411s** su3600s richiesti.
- **92 catture complete**, ADC46, digitali46, bytecampioni1472000.
- MassimoTOPIC_MEMORY_USED **93.9562%**, massimo fra heapinterno/PSRAM, non byte liberi o minimo blocco contiguo. Nessuna nuovaCPU per core.
- Completamento/cleanup della prova: **False/False**. Errori/trip/interruzioni nelJSON originale, mai convertiti inPASS.

## MetadatiPower dopoStop

Record cumulativo dall'avvio: **[51, 50, 1393200633, 0, 134916, 3191, 143567, 1]**; ordinefailure,retry,last_failure_low32,high32,phase_status,pair_span_us,reading_age_us,previous_failures. Ultima failure **1393200633us**. PubblicazioniPower osservate durante ora: **933017888..1395587156us**. Non sottrarre automaticamente i totali dello screening: includono avvio,proveRF epossibili effetti deldebug prima/dopo le finestre. Lettura metadati dopoStop conguard150ms e ripresa controllata; nessun dato/key/stackpayload letto. Il minuto aveva11timeout singoli recuperati: non si è affermato che tutti i timeout3ms fossero eliminati.

## Ripristino e stato osservato

Rollback necessario **True**, eseguito/decisione completa **True**. Se fallisce l'ora, il piano usa normaleSAF-04 eOTA568cf/priorità4; nessuno sblocco forzato o aumento soglie. Se ilrecupero/OTA non è ammesso, ilJSON registra ilblocco e non attesta ripristino riuscito.

Ultima immagine selezionata **568cf4f08e0b86a371bf10f624f1ef33b4d2548e732542bd96c63c7af9dfff05**; guardiafinale **True**, boot **450**, crash **0**. Soltanto se guardiafinale è vera risultano osservatiVMIdle,16righe isolate,radioOFF earchivio conservato, prima della chiusuraUSB. Owner105chiuso15,nessunbanco attivo. Nessun main/tag/release/eFuse/provisioning.

Restano segnali noti/trigger/ordinecampioni/precisione,WCETSafety e stackglobali,recorderprolungato/rollover,casi perdita alimentazione/dati,periferiche/carichi eCANmultischeda/matrice; codiceerroreOTA invalidaFW-NEG-01 separato. Gli esitiTCP/GATT brevi non equivalgono a un'ora di traffico radio simultaneo. L'ora non sostituisce le prove elettriche.

[Manifest e risultati](evidence/2026-12-24-internal-i2c-hour/manifest.json). Binari completi,credenziali,rawdump e screenshotMac esclusi. Rootlocale work/v1-internal-i2c-priority-2026-12-24.
