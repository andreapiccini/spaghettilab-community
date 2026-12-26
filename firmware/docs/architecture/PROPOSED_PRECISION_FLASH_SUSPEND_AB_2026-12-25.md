# DEC-PRECISION-FLASH-SUSPEND-AB

Autorizzazione: nuova richiesta esplicita dell’utente dopo il checkpoint4f426c8: proseguire sui picchi flash con prove fisiche60s, mantenendo i progressi normali e le altre funzioni. Criteri e soglie non cambiano.

## Riferimento e ipotesi

Il riferimento reale è3ca, PMruntime inIRAM e margine64µs: due finestre normali72769attese,7,660µs medi/96max/0oltre100. La precedente auto-suspend era stata scartata suE8, dove il PM era ancora in flash: non trasferire automaticamente quell’esito al profilo nuovo. La diagnosi mostrava IRQ puntuale ma diversi millisecondi di lavoro PM rallentato durante erase. Ora il corpo PM è in RAM; verificare se lo standardSDK auto-suspend può servire l’IRQ senza quel costo.

Prima misurare il3ca IDENTICO sotto gli stessi3upload parziali di slot inattivo,15/30/45s dopo StartACK(tempoMCU circa20/35/50s). Preservare slot/digest/stato e programma attivo; Hello interrompe solo la ricezione parziale. Finestra60s originale, nessun filtro dei primi5s o dei picchi. SolaUSB,Wi-Fi eBLE READY; non chiamarlo trafficoGATT/TCP oADC simultaneo.

## Un cambiamento per confronto

VarianteA: stessa preset timer-precision-candidate, tutti i flag e SDK originali, salvo CONFIG_SPI_FLASH_AUTO_SUSPEND. Nessun nuovo codiceSDK o applicativo. Il Kconfig progetto già presente preserva le proprietà LED RMT_TX_ISR_CACHE_SAFE e ESP_HW_SUPPORT_FUNC_IN_IRAM che l’SDK nasconde con suspend. Nessuna force-enable per chip non supportati, nessun eFuse/chiave/bootloader/partizione/capacità/stack modificato.

Prerequisiti già letti sul medesimo dispositivo: chipID0x464016 e drivergeneric con supportoSUSPEND inSDK5.5.4, bootloaderAPI v5.5.4. Il datasheet pubblico di famiglia0x20 non certifica ogni package0x46; questa è una prova sul dispositivo identificato, non promozione generale di tutti i lotti. Nessuna forzatura del driver. SDKtSUS50µs invariato, AUTO_CHECK_SUSPEND_STATUS inizialmenteOFF. Solo in un secondo confronto motivato valutare la verifica di statoSDK; non sommare modifiche prima della misura.

Build congelata con hash e deltaSDK; solo differenzeAUTO_SUSPEND e opzioni nascosteOFF consentite, le proprietàON esistenti non vengono disabilitate. Codice/letterali/allineamento del percorso≤8192B invariati; deltaRAM quantificato. AuditLED, normaleOTAapp con confermaSDK. Poi un minuto normale e un minuto di identico stressflash. Se peggiora o emerge regressione, ripristinare esattamente3ca. Niente JTAG prima delle misure normali; se serve diagnosi invasiva, normaleOTAconfermata dopo per ripristinare watchdog.

Conservare il riferimento3ca e le evidenze anche se appare una variante più rapida. Non allargare criteri100µs o protezioni. L’obiettivo aspirazionale è picchi vicini10µs, ma il limite della flash condivisa va misurato e dichiarato: nessuna garanzia anticipata. Nessun main/tag/release durante questi confronti.

## Esito normaleA e ulteriore controllo della causa

Controllo3ca sottoflash:36216attese/10,890960µs medi/18942max/66oltre100/53oltre1000/1already-due-before-wait,zeroanticipi/crash. A7c0c normale:35427attese/8,459903µs medi/127max/12oltre100,zeroanticipi/crash. Quindi A non è candidata ad adozione senza recuperare la prestazione normale. Prova flash solo diagnostica di efficacia, non promozione.

SDK flash_mmap.c invalida le pagine di flash ancora mappate dopo write/erase. La HAL conserva una mapping perpartizione anche dopo la cessazione del programma; non è ancora provato quanto impatti il caso. Il controllo3ca proveniva da una sessione con entrambi gli slot già mappati, A parte da boot nuovo. Per non attribuire effetti di questa differenza alsoloSDK: misurareA dopo il test normale(slot attivo mappato), poi eseguire gli8casi program-session giànoti(anche trial/rollback nell’altro slot) e ripetere identico minuto flash con entrambi gli slot precedentemente utilizzati. Non cambiare codice, soglie, frequenze o dati della fixture fra questi due minuti. Registrare lo stato di preparazione, non usare questo confronto come prova isolata del soloAUTO_SUSPEND. Un’eventuale API perrilasciaremappingrichiede piano separatoprimacodice.

Rollback esatto3ca congelato e installer dedicato pronti nelroot timer-precision-flash-rollback-2026-12-25; nessuna modifica della baseline e nessun cambio bootloader/eFuse.

## VarianteB prevista dopo il controllo delle mapping

A sottoflash:35119attese/10,468778µs medio/3135max/74oltre100/28oltre1000,zeroanticipi/crash/already-due. Riduce il blocco lungo del controllo3ca18942µs ma non chiude il requisito; normaleAresta peggiore del riferimento. Dopo la preparazione mapping, provareB con SOLAopzioneSDK CONFIG_SPI_FLASH_AUTO_CHECK_SUSPEND_STATUS=y rispettoA. Il controller verifica la fine della sospensione tramite lo stato della flash invece della sola attesa fissa prevista dal driver. tSUS50µs,comandiSDK,clock,watchdog,assertion,buffer eguardie non cambiano. Chip ebootloader sono quelli giàverificati;nessuna forzatura/patchSDK. Prima build congelata/deltaesattodiunaconfigurazione,controlliRAM/LED/capIRAM8192B;normaleOTAconfermata poi60snormale e60sstress conlo stesso stato di preparazione. Nessuna adozione senza recuperare anche il normale. Rollback3ca semprepronto.
