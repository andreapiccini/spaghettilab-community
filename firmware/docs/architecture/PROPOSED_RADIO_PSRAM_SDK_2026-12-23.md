# Radio: prova SDK di allocazione PSRAM compatibile —23dicembre2026

Perimetro: esperimento reversibile di RAM nel collaudo radio richiesto, con funzioni/capacità/protezioni invariati. Nessun cambiamento a protocolli, key/eFuse, ownership applicativa, task/priorità, stack, numero/dimensione buffer, clock o limitiD#. La radiceKEY3è stata configurata con consenso esplicito; non viene più scritta. La richiesta di continuare i collaudi e la delega RAM richiedono dati fisici prima diqualunqueadozione.

Base protetta7adc conhardwareHMAC, boot409:STATUSradioerrore0; WiFiAP STARTING→ERROR4, stop normale, nessunreset/crashaggiuntivo. Heapordinario27815Bprima,14271Bdopoinit/stop,PSRAM162748→155916B. Il log separato1.0.100 dell'utente riportavaESP_ERR_NO_MEM: causa coerente, non dichiarata come nuovo codiceSDK osservato su7adc.

Unica leva: `CONFIG_SPIRAM_TRY_ALLOCATE_WIFI_LWIP=y`. È l'opzione ESP-IDF5.5.4 documentata inesp_psram/Kconfig.spiram.common; esp32s3/esp_adapter.c usaheap_caps_malloc_prefer conSPIRAMDEFAULTprima eINTERNALDEFAULTcomefallback. Non sposta buffer che richiedono esplicitamenteDMA/internal. Nessuna modifica SDKsorgente o bypassdi autentica/cifratura.

Il95%PSRAMD59rimanevincolante; il95%CPUoquant'altro nonviene introdotto. Fermare esperimento e ripristinare base seavvio, stabilità, memoria/protezioni o tempi peggiorano oltrecontratti. LaPSRAMlibera èlimitata: avere allocazioni riuscite non basta seD59nonrispettato.

Prima delcaricamento: snapshotimmutabilebin/ELF/config/compilecommands/sourcehash; confrontareconfig con7adc e rifiutare qualsiasi variazione di capacità, stack, watchdog, clock, protezioni e crittografia. Verificare assenza percorsoDEV_STORAGE e hardwareHMACcollegato. Preservare22funzioniIRAM/lead32 eRMTpool/retry/idlewait.

Prova: unico caricamento delcandidato; ID/SDKconfirm/righeisolate; radioSTATUS protetta0. WiFiAP eBLE, un avvio ciascuno,60s sestatoLISTENING raggiunto, stop e riuso. Leggere heap/PSRAM/minimi, archive/boot e originalilivellilog; diagnostica fuori dalle finestre. RF/interoperabilità, ADCconcorrente e timer restanodaqualificare separatamente seavvio riesce. Non dichiarare successi anticipati.

Ripristino: binario7adccongelato attraverso OTAstandard; nessunrollback di chiavi o flashNVS e nessunabbassamento delleprotezione. L'esperimento non autorizza tag/main/release.

## R2 — controllo SDK ha rifiutato il primo candidato prima del flash

SPIRAM_TRY_ALLOCATE_WIFI_LWIP forza il modelloTX da dinamico32 a statico16+cache32 e cambia simboli derivati. Primo candidato NON caricato:JSONbuild fallito conservato. Non è lecito descriverlo come sola collocazionememoria.

R2 parte di nuovo da7adc esatto e cambia SOLTANTO `CONFIG_SPIRAM_MALLOC_ALWAYSINTERNAL=16384→0`, mantenendoSPIRAM_TRY_ALLOCATE_WIFI_LWIP=n, TXdinamico32/RX10+32/stack/task/capacità inalterati. È la policy standard ESP-IDF già abilitata daSPIRAM_USE_MALLOC: DEFAULT preferiscePSRAM, INTERNAL/DMAespliciti non cambiano. Impatto potenziale: latenzacachedi SDK/genericmalloc e maggiore pressionePSRAM; nessuna nuova capacità o protezione. Non confermare indipendenza totale deitempi dal posizionamento senza prova.

Per questo esperimentoRAM nel perimetro delcollaudo/progetto già autorizzato: selezione è reversibile, non adozione. Validare configdiff esattamenteuna voce, source/flags protetti identici a7adc e22simboliIRAM. Prima/metà/fine60sRF leggereD59/pressione eUSB, stop su esaurimento/errori, preservare95% e tutteprotezioni, rollback7adc. Non attivare altreleve/spegnerebuffer o fare nuoveeFuse.

## R3 — causa misurata e prova di collocazione codice SDK

Osservatore64a suRFprotetta: step8esp_wifi_init, SDK257ESP_ERR_NO_MEM,HAL3848HAL_IO, callbackregistrato0,1fallimento1604Bcap2060=0x80C (INTERNAL|DMA|8BIT). DMA35543Bprima/bloccomax27648B,min1663Bduranteavvio;capturing0dopo. Snapshot68B, nessunacredenziale otraceISRletto. R2defaultmalloc0recuperaRAM ma non basta alla classeDMA.

R3 sperimentale: stessoR2 e osservatore, `CONFIG_ESP_WIFI_IRAM_OPT=n` e `CONFIG_ESP_WIFI_RX_IRAM_OPT=n` con relativialiasSDK. StandardSDK5.5.4sposta codiceWiFiinflash liberandooltre10KiB+17KiBsecondoKconfig; **throughputWiFi può diminuire**. Non riduce funzionalità/capacità/buffer/stack o sicurezza. Progetto22funzioniIRAM/lead32 e callbackdiagnostico rimangono inIRAM; rootKEY3immutata. Nonèadozione di un peggioramento: prova startup/memoria, poivalutazioneRFthroughput e tempi/CPU prima diconsolidare.

ValidareSOLE3opzioni semantiche diSDK(allocDEFAULT0 e2placementWiFiOFF) e alias, intattibufferRX10/dinamiciRX32/TX32,240MHz,stack/WDT/assersioni/protezioni; projectIRAM<=8KiBcomecontratto. Prevedereguadagno dallamappa ma riportareheapfisicoall'avvio. SeD59>95oSDKerrori/boot/crashnuovi,stop e ripristino7adcof55. NessunanuovaeFuse oNVS erase.

## R4 — NimBLE host in PSRAM, prova reversibile

BLE a freddo, immagine ff606, boot413: step8 xTaskCreatePinnedToCore fallisce (-1), HAL SYS_OUT_OF_MEMORY3331. Prima DMA53687B, blocco31744B, minimo storico19B; nessun sync/reset BLE, stop pulito e archivio/crash invariati. Il minimo è storico e non viene presentato come misura istantanea del fallimento.

Provare la scelta standard SDK CONFIG_BT_NIMBLE_MEM_ALLOC_MODE_EXTERNAL al posto di INTERNAL, inclusi alias generati. Nessun cambiamento a stack4096, priorità3/core0, MSYS12x256 e24x320, controller, pairing, sicurezza, limiti o protocollo. PSRAM ospita le allocazioni host ammesse dal relativo allocator SDK; controller e task restano con i propri vincoli. Rischi: pressione PSRAM e accessi cache più lenti. Guard config deve consentire soltanto questo cambio rispetto a R3, lasciando identici gli altri parametri. Stop se PSRAM supera95%, errori/riavvii/USB instabile; non adottare senza prove GATT/tempi/carico successive. Prima prova BLE a freddo60s, poi WiFi/riuso. Osservatori solo diagnostici e disattivati per default. Nessuna eFuse/NVS erase.
