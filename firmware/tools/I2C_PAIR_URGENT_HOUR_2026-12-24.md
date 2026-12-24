# Qualifica della coppiaPower con precedenza circoscritta — 24dicembre2026

**SUPERATA per questo carico.** [Diagnosi e confronti brevi](I2C_STAGE_DIAGNOSIS_2026-12-24.md), [piano e limiti](../docs/architecture/I2C_PAIR_URGENT_LEASE_2026-12-24.md). Una Backbone30962499065124,solaUSB,senza sorgenti o carichi esterni. Sorgente8c8a362 e overlay congelato; immagined2419a1002bbbb8fb447f9d68351572c85aa51a752497683fe3b7cc94305ba93. SDK5.5.4/config682e,clock240MHz. Non è qualifica universale o chiusuraV1.

## Prova fisica

DueVM wait10/20ms e riga2INPUT; Wi-Fi station eBluetoothREADY; un solo controlloreFlowUSB. AlternanzaADC1000campioni/10kHz/100ms e digitale15000campioni/1MHz/15ms,circa ogni5s. Nessun debugger nella finestra. Non è trafficoTCP/GATT simultaneo né accuratezza su sorgente nota.

- Durata **3604.637s** su3600 richiesti.
- **719 catture complete**:ADC359,digitali360,bytecampioni11518000.
- EventiSafety osservati:[]. Completamento/cleanup:True/True. Errori/interruzioni conservati neiJSON,non trasformati inPASS.
- MassimoTOPIC_MEMORY_USED:93.9543%,massimo fra heapinterno/PSRAM; non misura byte liberi,blocchi contigui,leak nullo o stackglobali. Nessuna nuovaCPU percore.

## Power e controllo finale

Record cumulativo dall’avvio **[0, 0, 0, 0, 0, 0, 0, 0]**:failure,retry,last_failure_low32,high32,phase_status,pair_span_us,reading_age_us,previous_failures. Zero totale,quando osservato,vale anche oltre la finestra; non convertire un totale nonzero in tasso del solo test. Metadati letti soltanto dopoStop/Delete,radioOFF e modiFREE,conguard150ms e ripresa controllata; nessun payload/stack/key letto o firmwarecall eseguito. Getterguard:selftest1,expiryreali0,owner0,prioritàiniziale4.

Il worker mantiene base4,solo la coppia interna ha precedenza24 e torna a4; durante attesa hardware lascia laCPU. Il guard restituisce4 nei cicli di recuperoSDK osservati,scaduto lease1000us. Il lease non è un timerIRQ o garanziaWCETgenerale. Restano invariati cap3000us integrale,150ms,10Hz,20msretry,duefailure,refresh10ms,timeoutSDK50ms,watchdog,clock,stack,buffer,auth e altre priorità. Non si falsificano timestamp o errori. Selftestprivato1500us una volta all’avvio prova il getter/deboost,senzabusIO; non qualifica guasti elettrici.

Rollback necessario:False;decisione/recupero completato:True. In caso fallimento è predisposto normaleSAF04 eOTA568cf,nessuno sblocco forzato. Guardia finale:True,immagine:d2419a1002bbbb8fb447f9d68351572c85aa51a752497683fe3b7cc94305ba93,boot:457,crash:0. Solo con guardiaTrue sono osservatiVMIdle,16righe isolate,radioOFF e archivio conservato. Owner106:porta chiusaTrue,sequenza completataTrue,ultimo comando41. Non dedurre lo stato fisico se la guardia non è completata.

## Compatibilità e copertura ancora aperta

Prima dell’ora:screening radio+ADC/digitale senza erroriPower;timer33791attese/41,495usmedio/max582/zeroearly eoltre+1ms;TCP+BLE_READY+3ADC15000PASS. GATTdati sulla nuova variante resta da riprovare:setupfallito prima auth,Macbloccato eUIabbinamento non accessibile; nessuna modifica delle protezioniMac. Non dichiarare PASS o regressioneBLE da quel solo setup.

URGENT eSELFTEST sono flagdi banco; STAGES/EVENT_YIELD e priorità6OFF. Sorgente/default sperimentali,nessunmain/tag/release/eFuse/erase. SDKupgrade richiede revisione dei cicliNACK/busbusy/clearbus e del collegamento delgetter,oltre che nuova prova delguard. Restano guastoI2C fisico/WCETSafety/stackglobali,segnali noti/trigger/ordinecampioni/precisione,recorderprolungato/rollover,perdita dati/alimentazione,periferiche/carichi,CANmultischeda/matrice e altri criteri aperti. Il codiceerroreOTA invalidaFW-NEG-01 è separato. Non tutti i106ticket/256criteri chiusi; nessuna nuovaCI dedotta dal push del ramo.

[Manifest e risultati](evidence/2026-12-24-i2c-pair-urgent-hour/manifest.json). Rootlocale work/v1-i2c-pair-urgent-lean-2026-12-24. Credenziali,binari firmware completi,rawdump e screenshotMac esclusi.
