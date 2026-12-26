# DEC-RUNTIME-SERVICE-BOUNDARIES-20261225

Perimetro autorizzato: diagnosi picchi oltre100us e prove fisiche60s, senza soglie allargate o funzioni perse.
La traccia del worker mostra Registry e Debug fra le fasi prevalenti degli sforamenti; il massimo296us include IPC1 SDK, quindi non attribuirlo interamente al servizio applicativo né al precedente299us non tracciato.

Prova isolata sul riferimento provvisorio b066 (cache status VM): aggiungere il checkpoint R2 già esistente DOPO il primo giro Registry e DOPO Debug, quando nessun lock del servizio è trattenuto. Nessuna chiamata rimossa, nessuna frequenza ridotta; stessi controlli admission/safety/epoch e frammenti limitati D10. Nuovo flag defaultOFF richiede R2+deadline. Nessun task/coda/heap/stato aggiuntivo; delta statico atteso0, IRAM fino256B entro tetto8192. Non esegue dentro singoli servizi o ISR, non risolve direttamente IPC né un singolo servizio lungo. Cambia solo i confini cooperativi già presenti altrove.

Rischio: overhead di due controlli e diversa intercalazione dei PT. Misurare stesso fixture60s, media/max/oltre100/anticipi e progresso peer; integrare solo beneficio reale, poi regressioni mirate. Se non migliora, flagOFF e ritorno riferimento protetto28669. Worker publish e tutti gli altri esperimenti OFF, SDK originale. Nessuna adozione dalla sola prova breve.


## Esito e diagnosi successiva
4059b0 normale:35242campioni,media18,741388,max239,47oltre100,0anticipi/oltre500/crash. Progresso peer2418562. Migliora media e frequenza rispetto b066, non risolve massimo.
Traccia successiva identica funzionalmente con sole tre sonde esistenti: light/census/deadlinetrace.60s stesso fixture; lettura limitata dei quattro struct e handle SDK dopoStop/Delete/radioOFF. Dati diagnostici separati, non qualifica. TettoIRAM8192 e LED cache-safe verificati primaOTA; dopo JTAG normaleOTA di ritorno4059b0 per riabilitare watchdogSDK, nessuna misura ordinaria prima. Non cambiare frequenze/protezioni/capacità.
