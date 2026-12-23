# Radio: osservatore temporaneo del fallimento SDK —23dicembre2026

Motivo: il riferimento protetto7adc e R2f55raggiungonoWiFiERROR4; il solo stato non identifica il puntoSDK. Non fare ulteriori modifiche di memoria alla cieca. La configurazioneeFuse/Rootè già completa e non viene toccata.

Diagnostica defaultOFF `SBB_DIAG_RADIO_START_REASON`, solo backendESP32S3. Registra passi/ultimocodiceSDK/finaleHAL e prime4allocazionifallite nella finestra start, primaRAMDMA/bloccomax e minimo dopoSDK. Callbackstandardheap solo storeatomici/dati, nienteallocazioni/log/lock e nessuna password,SSID,PSK okey material. LetturaJTAGsolometadati dopo la finestra, nonSDKfunctioncalls.

Budget massimo80Bstatici e256BIRAMdiagnostica; stackprivatowrapperalpiù64B. Non è nuovostato di scheduling nécontrattopubblico, nienteRPC/task/queue/nuoviIDwire;codici di ritorno e tutti i percorsiSDKvannorestituitiinvariati. ConOFFnessunalavorodiagnostico. NonmodificaSDK, protezioni, stack/buffer/capacità,freshness oclock.

Buildprotetta conR2malloc0esatto, sourcehash/cfg/flags e rootHMACverificati. Unavviosulla scheda; se fallisce leggere causaa caldo, fermare radio, acquisiremetadati. Non dichiararedebugtiming come prestazioni produzione, nonadottare osservatoreon di default. Ripristinoimmaginef55o7adccongelate in baseagli esiti; nessunaeFuse oNVS erase.

## Estensione BLE dopo provaR3

WiFiR3avvioLISTENING60,13sPASS,PSRAMmax93,805%,stopsenzareset/nuovicrash. BLESTARTING→ERROR4,stopnormale,nessunreset. L'osservatoreWiFi nonmisuravaBLE: aggiungeresolo privati40B inradio_ble.cconpassi/returnSDK/finaleHAL e DMAprima/minimo, eventoasyncreset/sync. Nessun callbackheapaggiuntivo olog/queue/task/protocollo, nientePIN oPSK. Budgetpertotaleosservatori<=160Bstatici, callbackWiFiIRAMinvariato; flagdefaultOFFcomune. ConfigSDKidenticaaR3 eprotezioniintatte. Una provaBLE prima dirivederequalsiasialtroparametro.
