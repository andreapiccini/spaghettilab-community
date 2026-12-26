# DEC-FLASH-AUTO-SUSPEND — esperimento fisico isolato

Approvazione: delega temporanea timing rinnovata dall’utente nella sessione corrente; nessuna adozione automatica senza beneficio misurato.

Requisito TIMER_100US_FOLLOWUP: eliminare ritardi flash/cache senza ridurre funzioni o allargare soglie. Diagnostica a310 ha osservato21703µs extra, di cui21612µs primaIRQ, intorno alla persistenza trial a5s; taskIPC1. Non è attribuito a publish e non va escluso dalla finestra.

Proposta: su E8 funzionalmente identico attivare soltanto CONFIG_SPI_FLASH_AUTO_SUSPEND, standard SDK5.5.4. Nessuna modifica SDK, bootloader, eFuse, chiave, protocollo, partizione, ISA, priorità, stack, buffer o soglia. Restano IRAM flash functions, tSUS50µs, assertion, wrapper e watchdog. Nessuna force-enable per chip non supportati.

Prerequisiti verificati sul dispositivo: chipID0x464016, drivergeneric; spi_flash_chip_generic_get_caps SDK riconosce0x46 come XMC-D con SUSPEND. Bootloader letto tramite API ufficiale esp_ota_get_bootloader_description: v5.5.4 (successo,40B diagnostici, letturaJTAGlimitata seguita da OTA normale). Il datasheet pubblico XM25QH32D V1.3 riporta75h/7Ah e tSUS22µs/tERSmin50µs ma usa IDmanufacturer20h: riferimento di famiglia, non prova del preciso package0x46. Per promozione generale serve distinta hardware e verifica della variante di flash; questo test resta qualificazione del dispositivo identificato e guardia SDK standard.

Rischi: sospensioni frequenti possono allungare cancellazioni e affamare il writer; radioIRQ e carichi richiedono prova. Config scelta solo se build/boot/OTA, timer60s e prove mirate mantengono gli altri servizi. Delta SDK consentito soloAUTO_SUSPEND e dipendenze documentate; memoria confrontata primaOTA, budget R2≤8192B invariato. Se deltaRAM eccessivo o regressione ripristino esattoE8. Nessuna attestazione di tutti i chip o eliminazione completa dei picchi da un minuto.

Verifica: build immagine con hash e SDKdelta, LEDcache, R2cap; OTA app ordinaria e SDKconfirmation,60s identico histogram+due radioREADY compresi primi5s. Poi prova separata di scrittura slot inattivo mentre programma continua, se candidata utile; mantenere ordine/consegna/rollback, nessun Start implicito. JTAG mai prima delle prove normali senza ritornoSDK. Soglie0anticipi,100µs non allargate. Rollback E8 già congelato.

Fonti: https://docs.espressif.com/projects/esp-idf/en/v5.5.4/esp32s3/api-reference/peripherals/spi_flash/spi_flash_concurrency.html ; SDK components/spi_flash/Kconfig e spi_flash_chip_generic.c; https://www.xmcwh.com/uploads/920/XM25QH32D_Ver1.3.pdf .

## Revisione prima della prova hardware

La prima configure è stata respinta dalla guardia LED: SDK nasconde RMT_TX_ISR_CACHE_SAFE con AUTO_SUSPEND e ne elimina il valore; nasconde anche ESP_HW_SUPPORT_FUNC_IN_IRAM (defaultn). Nessun caricamento effettuato. Per non indebolire le proprietà IRAM già verificate, un simbolo progetto nascosto, attivo solo conAUTO_SUSPEND, seleziona esplicitamente RMT_TX_ISR_CACHE_SAFE ed ESP_HW_SUPPORT_FUNC_IN_IRAM. SDK non modificato. Gli altri cache-safe precedentementeOFF possono sparire dal file generato restando false; nessun controllo precedentementeON diventaOFF. File Kconfig.projbuild incluso nel manifest sorgente. Qualunque altro delta blocca primaOTA.

## Esiti e controlloA/B previsto

4dd normale:34349attese/18,483245µs medio/143max/33oltre100. Flashstress separato:34085attese/20,796245µs medio/4197max/108oltre100/32oltre1000;3uploadinattivi accettati senza cambio programma,0anticipi/crash. Timing FALLITO, non adozione come soluzione completa. Occorre identico stress suBIN congelatoE8senzaauto-suspend per attribuire il beneficio specifico senza basarsi sul solo caso21ms diagnostico. Root controllo timer-flash-stress-control-2026-12-25. Stessa sicurezza/radiosREADY/fixture/3upload e nessuna modifica codice o SDK; normaleOTAprotetta prima prova,nessunJTAG.

## Scelta provvisoria: NON adottare

ControlloE8stress35222attese/19,181989µs medio/1833max/85oltre100/43oltre1000 rispetto4dd34085/20,796245/4197/108/32. Auto-suspend peggiora media/max/progresso,quindi restaOFF. Entrambi zeroanticipi/crash e3uploadinattivipreservanoattivo. Non risolve target100µs; casoNVS21ms restaaperto. Successiva provaPMIRAMparte daE8SDKsenzaauto-suspend,noncombinarevarianti senza confronto.
