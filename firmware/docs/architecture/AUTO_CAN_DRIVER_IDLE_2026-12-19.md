# DEC-CAN-DRIVER-IDLE-20261219 — passo2 del giroCPU richiesto

Comm superata e regressioniFW/Tunnel/Flow+threadssanitizzati passate, candidata provvisoriaON28008221/sourceedd37be conCore0 45,9287388%,Core1 36,1972549%,CANHAL2,7465%. Tutti gli osservatori CPU/RX_COMPARE/COMM_PROFILE ON/CAN_PROFILE OFF e livelli32INFO. StessaB/USB/nopeer/EMPTY/240MHz/configSDK. Nessuna nuova conferma richiesta nella delegaCPU/RAM attiva. Prodotto precedenteOFF37bc rimane recupero di ultimaistanza; questa iterazione riusa comefallback ilCommON280 giàmisurato e testato, senza ripristinare pererrore una variante che lo perde.

## Modifica minima e corse

Solo hal_can_esp32s3.c. can_pump restituisce un byte locale keep_polling, computato sotto il guard giàpresente dopo la scelta delcandidatoTX: stateBUS_OFF oppureactive>=0 oppurerecovering. Una coda nonvuota conTXnon scadute implica, a quelpunto, active>=0 oBUS_OFF: mantenere lo stesso ciclo17slot, senza un’altra scansione/cache. Se unaSDKadmissionfallisce o unaTX termina subito, ilbyte può causare unrisveglio1ms supplementare, conservativo.

Nuovo helperprivato can_worker_round chiama can_pump e ulTaskNotifyTake(pdTRUE, keep_polling?timeoutoriginale1tick:portMAX_DELAY). Worker/tid/priorità/stack4096/registrazioneprofilo inalterati. Nessun nuovo task/heap/coda/campo/conteggio persistente. TXattiva, queued, abort, busoff/recovery mantengono il polling1ms esatto e proprietàbufferfinoIRQ, incluseTXsenza token. SLOTDONE giàcompletato e aspettante ilconsumatore non richiede manutenzioneworker.

Nuovoenqueue notifica dopo rilascio delguard; TXdone e state_changed notificano daISR. Evento dopo fotografia-vuoto prima della wait resta latched nella notificaFreeRTOS: non azzerare/drainare una notifica prima diattendere. RXhardware/ISR/receiver rimangono sempre abilitati e consegnano direttamente alla codaapp, indipendentemente dalworkerTX. Se stateChanged/busoff arriva dopo la fotografia, notifica giàesistente lo risveglia. Recovered è gestito al primogiro comeprima. Nessun SDKdriver/bitrate/retry/timeout/APIpubblica/protezione/WDT o servizio viene disabilitato.

Zero nuove allocazioni eDRAM/PSRAM, frameesistenti<=+32B, nuovohelper<=48B/extraannidato<=96B, stackallocato invariato. Audit SDKconfig240/immagine/IRAM/static/frameprimaOTA. Beneficio condizionale al tempo realmente senza lavoro: con una scheda eassenzaACK ilramovuoto può essere raro; la quota2,75% non è unguadagno promesso e nessun traffico viene tolto perfarlo passare.

## Scelta e regressioni

UnaOTA e60s fisici con identici flag/sonde/carico rispettoComm280. Criterio: Core0 oltre1punto migliore, media dei duecore>=0,5punti migliore, Core1<=50%, memoria invariata e nessun nuovo reset/errorePower/perdita/archivio. Negativo: ripristinareCommON280 con confermaavvio, revert solo hal_can_esp32s3.c e conservareesito; non fareflashcieco dopo timeout. Se commesso unproblema hardware/USB, fermare propagazione e recuperare con prova read-only/utente come giàdocumentato.

Dopo beneficio: can_driver reale controconfineSDK normale/ASanUBSan; nuovi casi enqueue fra controllo-vuoto ewait, RX mentreworkerTXattende,TXattiva/abortmantiene1ms, busoff/recovery dopoattesavuota, ownership16+1 e16risultatitracciati; can_completion/can_bridge/clock/Tunnel ecan_threads/flow_threads pertinenti. Questi sono controlli di correttezza, non simulazioniCPU o prove di arbitraggio/IRQhardware. CandidatoON favorevole+regressioni resta provvisorio fino al controlloOFF dell’insieme. Poi terzopassoCANapp, riepilogoCore0 eCore1 comeordinato. Nessun criteriooriginale/CPU<5%/retefisica/tuttefunzioni chiuso.
