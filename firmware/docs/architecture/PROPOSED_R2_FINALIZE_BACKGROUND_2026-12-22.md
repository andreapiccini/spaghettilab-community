# DEC-R2-FINALIZE-BACKGROUND-20261222 — correzione sperimentale autorizzata

Delega timing/architettura21dicembre ancora valida;documento prima del codice.
Prerequisito di recupero e proveR2,non nuovo rilassamento dei watchdog.

## Problema effettivamente osservato

R2core0workerpriorità2,finalizzatoreSDKhal_fw priorità3. Due tentativi di ripristino
25d53dal candidato412213terminanoFirmwareEnd timeout;identità resta412213.
Archivio22/boot311:SYS_WATCHDOG Runtime arg1=1 a173115ms,poi tripRuntime a173129ms.
Il primo record è emesso soltanto quando health_supervisor rileva service_late:
è il workerR2,non una generica supposizione sul timerVM. Archivio21/boot309 con
stessa causa giàpresente. Nessun programma/carico,16righe isolate prima dell'OTA.
Il jobSDK a priorità3 può impedire il battito del worker2 per500ms;serve rendere
schedulabile il worker,non disabilitare/allargare il controllo.

## Modifica

Flag SBB_EXPERIMENT_R2_FINALIZE_BACKGROUND defaultOFF,richiedeR2.
Solo il taskHALhal_fw passa da priorità3 a1 sul medesimoCore0. WorkerR2 resta2,
Safety5/I2C4/CommCANSystem3 invariati. Nessun cambio del codiceSDK,del suo lavoro,
validazioneimmagini,proprietà del job,lease,annullamento,poll o commit/rollback.
Priorità più bassa non significa saltare la validazione:il task completa lo stesso
lavoro quando i servizi prioritari sono in attesa. TimeoutFW30s e heartbeat500ms
invariati;se l'esperimento fallisce,scartarlo. Nessuna chiamataapplicativa daISR.

0Bstatici/heap/stack aggiuntivi,stesso tasklazy4096B/stessoCore0;sola costante di
priorità,nessun nuovo task,coda,lock,API,persistenza,pinout o formato.
File:CMake eHALhal_boot_finalize_esp32s3.c,doc/audit e collaudi esistenti.
Rischio:finalizzazione più lenta/starvation sotto carico alto;misurare durata e
risposta degli altri servizi,non aumentare30s. Il bancoUSBsingolo non qualifica
il clusterCAN o il worstcase futuro. Nessuna adozione automatica.

## Prove e recupero

Suitehostfirmwareupdate/owner/cancel eR2heartbeat invariati,SDKON/OFF e audit
config/IRAM/frame/heap. Dimostrare nel codice compilato che la sola costante
xTaskCreatePinnedToCore cambia;SDKintegro. Host non possono provare la fairnessMCU.
Dopo recupero del25d53esatto,installareR2+background conindexOFF/safepointsOFF.
Provare60s riferimentoRuntime e un aggiornamento uscente vero,confirmSDK,
nessun nuovo archivio/battito perso eEndentro30s. Poi eventualmente indicebus
come esperimento separato,stesso profilo di fairness nel confronto60s.
Infine25d53esatto+identità/60s/funzionali;preservare tutti i fallimenti e non
chiamare riuscite le precedenti OTA interrotte. Nessun main/tag o criteriooriginale.

Non correggere il firmware in esecuzione tramite scrittureTCB o chiamateGDB.
Per il vecchio codice incapace di completare l'OTA,prima preparazioneSDKROM
soltanto letture;eventuale ritorno allo slot di riferimento giàVALID e conhash
esatto medianteSDKufficiale,senza bypass di protezioni o NVS/chiavi/eraseglobali.
