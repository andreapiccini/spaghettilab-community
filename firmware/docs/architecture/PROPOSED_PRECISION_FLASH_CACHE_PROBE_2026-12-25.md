# DEC-PRECISION-FLASH-CACHE-PROBE

MAPRELEASEnonmigliora: normale35204/7,872032µs/104max;flash35040/9,242295µs/1812max/50oltre100/21oltre1ms. Nessunanticipo/crash,8casiprogrammaPASS. Nonadottata. Prima dialtracodificafunzionale misuraredirettamente SDK spi_flash_check_and_flush_cache.

## Sonda temporanea, nessuna modifica SDK

Flag defaultOFF SBB_DIAG_FLASH_CACHE_PROBE, soloBoard/R2/INACTIVE_MAP_RELEASE,MINI/FASTOFF. Linkerwrap della funzioneexportSDK,chiamaoriginale UNAvolta conargomenti/ritornoidentici. Timestampstart/end conesp_timer_get_timeIRAM,numerochiamate,quante ritornanotrue(realeinvalidation),maxduratatrue/false,indirizzo/dimensione e timestampdelmax.2banchi48B eepoch4B(totale≤128B),wrapperIRAM≤409Bdiriservarestante;includerlointero neicap8192 conletterali/padding. Zero log/task/coda/lock,stackaggiuntivo≤64B. SDKcacheflush esegueentro lo stessomutexSPI1primaosend(esp_flash_api:flash_end_flush_cache e spi1_end): aggiornamentiserializzati. NessunaltrohostFlash sulbanco.

Reset SOLOal Loadriuscito primaStart: azzerabancoinattivo e pubblica epochnuova. Wrappercatturaepochprimaoriginale eaggiornasoloseidenticaedabilitata doporitornoreale. Freeze all’Unloadprima dellaeraseDelete,non cancelladati: esclude lacancellazionepostprova. Le fasi quiescentiLoad/Unloadsono giàserializzateProgramManager; nessun resetSDK/Flashdalprobe. Leggereepoch/banchi dopoStop/Delete/radioOFF; verificaremaxstart nellafinestra ecountscoerenti,scartareattribuzioni seprovagenerazionenoncoerente. Timestampssonodiagnosticiconperturbazione,nonqualifica.

Stessa immaginefunzionaleMAPrelease conunicasonda,SDKidenticoB,tutteprotezioni/soglie/capacitàinvariate.8casiprimingslot,60sfixture/3uploadinattivi,Stop/Delete/radioOFF,singola letturaJTAGhashapp+100Bdati,core ripresi entro50ms. NormaleOTA Bgiàpreparata eSDKconfermataobbligatoriadopoJTAGprimadiqualsiasialtramisura/fine. Ripristino3ca pronto. Piano registrato prima codice nella delegatiming;nessun eFuse/key/bootloader/full-erase. Nonpromuoveresonda oMAPrelease dai risultatidiagnostici.
